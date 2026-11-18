#!/usr/bin/env python3
"""合账桌面客户端入口。

用法：
    python main.py [--host 127.0.0.1] [--port 8765]
"""
from __future__ import annotations

import argparse
import ctypes
import os
import sys

try:
    ctypes.windll.shcore.SetProcessDpiAwareness(2)
except Exception:  # noqa: BLE001
    pass

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "ledger_ui"))

from app import App  # noqa: E402


def main() -> None:
    parser = argparse.ArgumentParser(description="合账多人共享记账客户端")
    parser.add_argument("--host", default=os.environ.get("LEDGER_HOST", "127.0.0.1"))
    parser.add_argument("--port", type=int, default=int(os.environ.get("LEDGER_PORT", "8765")))
    args = parser.parse_args()
    App(args.host, args.port).mainloop()


if __name__ == "__main__":
    main()
