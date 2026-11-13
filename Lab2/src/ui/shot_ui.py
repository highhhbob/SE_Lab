#!/usr/bin/env python3
"""把 build_ui.py 生成的 HTML 用无头 Edge 截图为 1440×900@1.5x 的 PNG。"""
from __future__ import annotations

import subprocess
import time
from pathlib import Path

EDGE = Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
HERE = Path(__file__).resolve().parent
SRC = HERE / "out"
DST = HERE.parents[1] / "UI界面"
PROFILE = HERE / ".edge-profile"


def main() -> None:
    DST.mkdir(parents=True, exist_ok=True)
    pages = sorted(SRC.glob("*.html"))
    if not pages:
        raise SystemExit("没有找到 HTML，请先运行 build_ui.py")
    for page in pages:
        out = DST / f"界面{page.stem}.png"
        cmd = [
            str(EDGE), "--headless=new", "--disable-gpu", "--no-first-run",
            "--hide-scrollbars", "--force-device-scale-factor=1.5",
            "--window-size=1440,900", f"--user-data-dir={PROFILE}",
            f"--screenshot={out}", page.as_uri(),
        ]
        t0 = time.time()
        proc = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        if not out.exists():
            print(f"[FAIL] {page.name}\n{proc.stderr[-800:]}")
            continue
        print(f"[ OK ] {out.name:28s} {out.stat().st_size/1024:6.1f} KB  {time.time()-t0:.1f}s")


if __name__ == "__main__":
    main()
