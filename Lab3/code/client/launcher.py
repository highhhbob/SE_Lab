#!/usr/bin/env python3
"""合账客户端启动器：双击 exe 即可运行。

若本机没有运行中的服务端，会自动在后台启动随包携带的 ledger_server.exe，
数据保存在 %APPDATA%\\HeZhang\\ledger.db；关闭窗口时自动结束本次启动的服务端。

用法：
    HeZhang.exe                       # 自动启动/复用本机服务端
    HeZhang.exe --connect HOST:PORT   # 连接已运行的服务端（多人共享时使用）
"""
from __future__ import annotations

import argparse
import json
import os
import socket
import subprocess
import sys
import time
import traceback
from pathlib import Path

APP_NAME = "HeZhang"
CREATE_NO_WINDOW = 0x08000000 if os.name == "nt" else 0


def base_dir() -> Path:
    """PyInstaller 打包后为 _internal 目录，开发时为脚本所在目录。"""
    if getattr(sys, "frozen", False):
        return Path(getattr(sys, "_MEIPASS", Path(sys.executable).resolve().parent))
    return Path(__file__).resolve().parent


def data_dir() -> Path:
    root = os.environ.get("HEZHANG_DATA_DIR")
    if not root:
        appdata = os.environ.get("APPDATA") or str(Path.home())
        root = str(Path(appdata) / APP_NAME)
    path = Path(root)
    path.mkdir(parents=True, exist_ok=True)
    return path


def server_executable() -> Path:
    candidates = [
        base_dir() / "ledger_server.exe",
        base_dir() / "_internal" / "ledger_server.exe",
        Path(__file__).resolve().parent / "ledger_server.exe",
        Path(__file__).resolve().parent.parent / "build" / "ledger_server.exe",
    ]
    for candidate in candidates:
        if candidate.exists():
            return candidate
    raise FileNotFoundError("ledger_server.exe not found; please rebuild the package")


def ping(host: str, port: int, timeout: float = 0.8) -> bool:
    try:
        with socket.create_connection((host, port), timeout=timeout) as sock:
            sock.settimeout(timeout)
            sock.sendall(b'{"id":1,"action":"ping","data":{},"token":""}\n')
            data = b""
            while b"\n" not in data:
                chunk = sock.recv(4096)
                if not chunk:
                    return False
                data += chunk
            return b'"pong"' in data
    except OSError:
        return False


def free_port(host: str = "127.0.0.1") -> int:
    with socket.socket() as sock:
        sock.bind((host, 0))
        return sock.getsockname()[1]


def port_available(host: str, port: int) -> bool:
    try:
        with socket.socket() as sock:
            sock.bind((host, port))
            return True
    except OSError:
        return False


def wait_ready(host: str, port: int, timeout: float = 15.0) -> bool:
    deadline = time.time() + timeout
    while time.time() < deadline:
        if ping(host, port):
            return True
        time.sleep(0.2)
    return False


def start_server(host: str, port: int, log_file) -> subprocess.Popen:
    executable = server_executable()
    db_path = data_dir() / "ledger.db"
    command = [str(executable), "--host", host, "--port", str(port), "--db", str(db_path)]
    return subprocess.Popen(
        command,
        stdout=log_file,
        stderr=log_file,
        stdin=subprocess.DEVNULL,
        creationflags=CREATE_NO_WINDOW,
        close_fds=True,
    )


def stop_server(process: subprocess.Popen) -> None:
    if process.poll() is not None:
        return
    process.terminate()
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()


def launch(host: str, port: int, connect_only: bool, smoke: bool) -> int:
    data = data_dir()
    log_path = data / "server.log"
    started = None
    log_file = None
    try:
        if connect_only:
            if not wait_ready(host, port, timeout=5.0):
                raise RuntimeError(f"无法连接服务端 {host}:{port}")
        else:
            if not ping(host, port):
                if not port_available(host, port):
                    port = free_port(host)
                log_file = open(log_path, "ab", buffering=0)
                started = start_server(host, port, log_file)
                if not wait_ready(host, port):
                    raise RuntimeError(f"服务端启动超时，请查看 {log_path}")

        if smoke:
            (data / "smoke-ok.txt").write_text(
                json.dumps({"host": host, "port": port, "pid": os.getpid()}), encoding="utf-8"
            )
            return 0

        sys.path.insert(0, str(Path(__file__).resolve().parent / "ledger_ui"))
        from app import App  # noqa: PLC0415

        application = App(host, port)
        application.mainloop()
        return 0
    finally:
        if started is not None:
            stop_server(started)
        if log_file is not None:
            log_file.close()


def main() -> int:
    parser = argparse.ArgumentParser(description="合账多人共享记账客户端")
    parser.add_argument("--connect", help="连接已运行的服务端，格式 host:port")
    parser.add_argument("--smoke", action="store_true", help="仅启动服务端并自检后退出")
    args = parser.parse_args()

    host, port = "127.0.0.1", 8765
    connect_only = False
    if args.connect:
        if ":" not in args.connect:
            parser.error("--connect expects host:port")
        host, port_text = args.connect.rsplit(":", 1)
        port = int(port_text)
        connect_only = True

    try:
        return launch(host, port, connect_only, args.smoke)
    except Exception as error:  # noqa: BLE001
        error_log = data_dir() / "launcher-error.log"
        error_log.write_text(traceback.format_exc(), encoding="utf-8")
        try:
            import tkinter.messagebox as messagebox
            import tkinter as tk

            root = tk.Tk()
            root.withdraw()
            messagebox.showerror("合账启动失败", f"{error}\n\n详细日志：{error_log}")
            root.destroy()
        except Exception:  # noqa: BLE001
            pass
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
