#!/usr/bin/env python3
"""实验三集成/并发测试：启动真实 C++ 服务端，多个客户端并发访问。

覆盖：
- 会话鉴权、金额校验、自审核拒绝；
- 两名审核员并发审核同一记录（只允许一个成功）；
- 同一 request_key 的 20 个并发提交（幂等，只生成一条记录）；
- 一次性邀请码被两个用户并发使用（只允许一个成功）；
- 结算快照金额与成员净额。
"""
from __future__ import annotations

import calendar
import json
import os
import socket
import subprocess
import sys
import tempfile
import threading
import time
import uuid
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SERVER = ROOT / "build" / "ledger_server.exe"

failures: list[str] = []
checks = 0


def check(condition: bool, name: str) -> None:
    global checks
    checks += 1
    if not condition:
        failures.append(name)
        print(f"FAIL: {name}")


class Client:
    def __init__(self, port: int) -> None:
        self.socket = socket.create_connection(("127.0.0.1", port), timeout=10)
        self.socket.settimeout(10)
        self.file = self.socket.makefile("rwb")
        self.request_id = 0

    def call(self, action: str, data: dict | None = None, token: str = "") -> dict:
        self.request_id += 1
        payload = {"id": self.request_id, "action": action, "data": data or {}, "token": token}
        self.file.write((json.dumps(payload) + "\n").encode())
        self.file.flush()
        line = self.file.readline()
        if not line:
            raise RuntimeError("server closed")
        response = json.loads(line.decode())
        if not response.get("ok"):
            error = response.get("error", {})
            raise RuntimeError(f"{error.get('code')}: {error.get('message')}")
        return response.get("data", {})

    def close(self) -> None:
        try:
            self.file.close()
            self.socket.close()
        except OSError:
            pass


def login(port: int, username: str, password: str) -> tuple[Client, str, dict]:
    client = Client(port)
    data = client.call("auth.login", {"username": username, "password": password})
    return client, data["token"], data["user"]


def expect_error(action, expected_code: str, name: str) -> None:
    try:
        action()
    except RuntimeError as error:
        check(str(error).startswith(expected_code), f"{name} (got {error})")
    else:
        check(False, f"{name} (no error)")


def wait_for_port(port: int, timeout: float = 15.0) -> bool:
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.5):
                return True
        except OSError:
            time.sleep(0.15)
    return False


def free_port() -> int:
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def main() -> int:
    if not SERVER.exists():
        print(f"server not built: {SERVER}")
        return 2
    month = date.today().strftime("%Y-%m")
    last_day = calendar.monthrange(int(month[:4]), int(month[5:7]))[1]
    period_start = f"{month}-01"
    period_end = f"{month}-{last_day:02d}"
    port = free_port()
    temp_dir = tempfile.mkdtemp(prefix="ledger_test_")
    db_path = str(Path(temp_dir) / "test.db")
    process = subprocess.Popen(
        [str(SERVER), "--port", str(port), "--db", db_path, "--seed"],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        if not wait_for_port(port):
            print("server did not start")
            return 2

        alice, alice_token, _ = login(port, "alice", "Alice1234")
        bob, bob_token, _ = login(port, "bob", "Bob12345")

        # 1) 鉴权与基础统计
        expect_error(lambda: Client(port).call("entry.list", {"ledger_id": 1}), "AUTH_REQUIRED", "login required")
        stats = alice.call("stats.summary", {"ledger_id": 1, "month": month}, alice_token)
        check(stats["income"] == "3000.00", "seed income 3000.00")
        check(stats["expense"] == "5000.00", "seed expense 5000.00")

        # 2) 金额校验
        categories = alice.call("ledger.categories", {"ledger_id": 1}, alice_token)["categories"]
        food = next(c for c in categories if c["name"] == "Food")
        members = alice.call("ledger.members", {"ledger_id": 1}, alice_token)["members"]
        membership = {m["username"]: m["id"] for m in members if m["status"] == "ACTIVE"}
        base_entry = {
            "ledger_id": 1,
            "type": "EXPENSE",
            "category_id": food["id"],
            "business_date": f"{month}-10",
            "payer_id": membership["alice"],
            "participant_ids": [membership["alice"], membership["bob"]],
            "split_mode": "AVERAGE",
            "note": "validation",
            "request_key": uuid.uuid4().hex,
        }
        expect_error(
            lambda: alice.call("entry.create", {**base_entry, "amount": "1.001"}, alice_token),
            "VALIDATION_ERROR",
            "reject 3 decimals",
        )
        expect_error(
            lambda: alice.call("entry.create", {**base_entry, "amount": "0"}, alice_token),
            "VALIDATION_ERROR",
            "reject zero amount",
        )

        # 8) 结算金额：5000 / 4 = 1250；净额 +2290 / +30 / -1070 / -1250
        settlement = alice.call(
            "settlement.create",
            {"ledger_id": 1, "period_start": period_start, "period_end": period_end},
            alice_token,
        )
        check(settlement["total_paid"] == "5000.00", "settlement total 5000.00")
        nets = {line["username"]: line["net"] for line in settlement["lines"] if line["kind"] == "NORMAL"}
        check(
            nets == {"alice": "2290.00", "bob": "30.00", "carol": "-1070.00", "dave": "-1250.00"},
            f"settlement nets: {nets}",
        )

        # 3) 自审核被拒绝（bob 审核自己提交的 pending 记录）
        pending = alice.call("entry.list", {"ledger_id": 1, "status": "PENDING"}, alice_token)["entries"]
        bob_pending = next(e for e in pending if e["submitter_name"] == "bob")
        expect_error(
            lambda: bob.call("review.approve", {"entry_id": bob_pending["id"]}, bob_token),
            "FORBIDDEN",
            "self review forbidden",
        )

        # 4) 待审核不能直接作废
        expect_error(
            lambda: alice.call("review.void", {"entry_id": bob_pending["id"], "reason": "x"}, alice_token),
            "STATE_CONFLICT",
            "pending can not be voided",
        )

        # 5) 并发审核：carol 的记录由 alice 与 bob 同时审核，仅一个成功
        carol_pending = next(e for e in pending if e["submitter_name"] == "carol")
        results: list[str] = []

        def approve(client: Client, token: str) -> None:
            try:
                client.call("review.approve", {"entry_id": carol_pending["id"]}, token)
                results.append("OK")
            except RuntimeError as error:
                results.append(str(error))

        threads = [
            threading.Thread(target=approve, args=(alice, alice_token)),
            threading.Thread(target=approve, args=(bob, bob_token)),
        ]
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
        check(sum(1 for item in results if item == "OK") == 1
              and all(item == "OK" or item.startswith("STATE_CONFLICT") for item in results),
              f"concurrent approve only one wins: {results}")

        # 6) 幂等：20 个并发请求只生成一条记录
        key = "idem-" + uuid.uuid4().hex
        payload = {**base_entry, "amount": "10.00", "request_key": key}
        created: list[int] = []
        errors: list[str] = []

        def submit() -> None:
            client = Client(port)
            try:
                data = client.call("entry.create", payload, alice_token)
                created.append(data["entry"]["id"])
            except RuntimeError as error:
                errors.append(str(error))
            finally:
                client.close()

        workers = [threading.Thread(target=submit) for _ in range(20)]
        for worker in workers:
            worker.start()
        for worker in workers:
            worker.join()
        check(not errors, f"idempotency no errors: {errors}")
        check(len(set(created)) == 1, f"idempotency one entry: {set(created)}")

        # 7) 邀请码并发使用：只允许一个成功
        invite = alice.call("ledger.invite.create", {"ledger_id": 1}, alice_token)
        join_results: list[str] = []

        def join_as(name: str) -> None:
            client = Client(port)
            register = client.call(
                "auth.register",
                {"username": name, "email": f"{name}@example.com", "password": "Pass1234"},
            )
            client.call("auth.verify", {"email": f"{name}@example.com", "code": register["dev_code"]})
            login_data = client.call("auth.login", {"username": name, "password": "Pass1234"})
            try:
                client.call("ledger.join", {"code": invite["code"]}, login_data["token"])
                join_results.append("OK")
            except RuntimeError as error:
                join_results.append(str(error))
            finally:
                client.close()

        joiner_a = threading.Thread(target=join_as, args=("erin" + uuid.uuid4().hex[:6],))
        joiner_b = threading.Thread(target=join_as, args=("frank" + uuid.uuid4().hex[:6],))
        joiner_a.start()
        joiner_b.start()
        joiner_a.join()
        joiner_b.join()
        check(sum(1 for item in join_results if item == "OK") == 1
              and all(item == "OK" or item.startswith("INVITE_INVALID") for item in join_results),
              f"invite single use: {join_results}")

        # 9) 越权撤销其他账本的邀请码必须被拒绝（回归：revoke 只按 invitation_id 更新）
        bob_ledger = bob.call("ledger.create", {"name": "Bob Second Ledger"}, bob_token)["ledger"]
        other_invite = bob.call("ledger.invite.create", {"ledger_id": bob_ledger["id"]}, bob_token)
        expect_error(
            lambda: alice.call(
                "ledger.invite.revoke",
                {"ledger_id": 1, "invitation_id": other_invite["invitation_id"]},
                alice_token,
            ),
            "STATE_CONFLICT",
            "cross-ledger invitation revoke rejected",
        )
        bob_invites = bob.call("ledger.invite.list", {"ledger_id": bob_ledger["id"]}, bob_token)
        still = next(i for i in bob_invites["invitations"] if i["id"] == other_invite["invitation_id"])
        check(still["status"] == "UNUSED", "other ledger invitation remains UNUSED")
        # 9b) 普通成员/审核员不能查看邀请码列表（仅管理员）
        expect_error(
            lambda: bob.call("ledger.invite.list", {"ledger_id": 1}, bob_token),
            "FORBIDDEN",
            "invite list admin only",
        )

        # 10) 并发编辑同一记录：同一 version 的两个请求只能成功一个
        edit_id = created[0]
        edit_entry = alice.call("entry.get", {"entry_id": edit_id}, alice_token)["entry"]
        edit_version = edit_entry["version"]
        edit_results: list[str] = []

        def submit_edit(amount_text: str) -> None:
            client = Client(port)
            try:
                client.call(
                    "entry.update",
                    {
                        **base_entry,
                        "entry_id": edit_id,
                        "version": edit_version,
                        "amount": amount_text,
                        "note": "concurrent edit",
                        "request_key": uuid.uuid4().hex,
                    },
                    alice_token,
                )
                edit_results.append("OK")
            except RuntimeError as error:
                edit_results.append(str(error))
            finally:
                client.close()

        edit_threads = [
            threading.Thread(target=submit_edit, args=("11.00",)),
            threading.Thread(target=submit_edit, args=("12.00",)),
        ]
        for thread in edit_threads:
            thread.start()
        for thread in edit_threads:
            thread.join()
        check(sum(1 for item in edit_results if item == "OK") == 1
              and all(item == "OK" or item.startswith("STATE_CONFLICT") for item in edit_results),
              f"concurrent edit only one wins: {edit_results}")

        alice.close()
        bob.close()
    finally:
        process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()

    print(f"checks: {checks}, failures: {len(failures)}")
    for failure in failures:
        print("  -", failure)
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
