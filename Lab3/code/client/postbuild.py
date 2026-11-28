"""PyInstaller 构建后的整理：生成中文目录与 README。"""
from __future__ import annotations

import shutil
from pathlib import Path

client = Path(__file__).resolve().parent
dist = client / "dist"
source = dist / "HeZhang"
target = dist / "合账"

if target.exists():
    shutil.rmtree(target)
source.rename(target)
(target / "HeZhang.exe").rename(target / "合账.exe")
shutil.copy2(client / "README.txt", target / "README.txt")
print(f"portable package: {target / '合账.exe'}")
