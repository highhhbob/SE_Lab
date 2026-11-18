#!/usr/bin/env python3
"""截取客户端真实运行界面，供实验报告使用。

前置条件：服务端已启动（默认 127.0.0.1:8765）且已 seed 演示数据。
"""
from __future__ import annotations

import ctypes
import os
import sys
import time
from pathlib import Path

try:
    ctypes.windll.shcore.SetProcessDpiAwareness(2)
except Exception:  # noqa: BLE001
    pass

from PIL import ImageGrab

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "client" / "ledger_ui"))

import app as client_app  # noqa: E402
import pages  # noqa: E402

OUT = ROOT.parent / "screenshots"


def shot(window, name: str) -> None:
    window.update()
    time.sleep(0.6)
    window.update()
    x = window.winfo_rootx()
    y = window.winfo_rooty()
    w = window.winfo_width()
    h = window.winfo_height()
    image = ImageGrab.grab(bbox=(x, y, x + w, y + h))
    image.save(OUT / name)
    print(f"[shot] {name} {image.size}")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    application = client_app.App()
    application.geometry("1200x880+0+0")
    application.lift()
    application.attributes("-topmost", True)
    shot(application, "01_login.png")

    login = application.login_frame
    login.login_user.insert(0, "alice")
    login.login_password.insert(0, "Alice1234")
    login.do_login()
    for _ in range(20):
        application.update()
        time.sleep(0.05)
    shot(application, "02_dashboard.png")

    ledger_id = application.ledger["id"]
    settlements = application.call("settlement.list", {"ledger_id": ledger_id})
    if not (settlements and settlements.get("settlements")):
        application.call(
            "settlement.create",
            {"ledger_id": ledger_id, "period_start": f"{pages.DEFAULT_MONTH}-01",
             "period_end": f"{pages.DEFAULT_MONTH}-30"},
        )

    for name, filename in [
        ("records", "03_records.png"),
        ("stats", "04_stats.png"),
        ("settlement", "05_settlement.png"),
        ("members", "06_members.png"),
        ("logs", "07_logs.png"),
    ]:
        application.main_window.show_page(name)
        shot(application, filename)

    # 记一笔对话框
    dialog = pages.EntryDialog(application, application.main_window)
    dialog.geometry("+140+70")
    dialog.lift()
    dialog.attributes("-topmost", True)
    dialog.update()
    time.sleep(0.8)
    dialog.update()
    shot(dialog, "08_entry_dialog.png")
    dialog.destroy()

    application.attributes("-topmost", False)
    application.destroy()
    print("done")


if __name__ == "__main__":
    main()
