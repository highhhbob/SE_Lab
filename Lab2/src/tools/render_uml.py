#!/usr/bin/env python3
"""把 Lab2/UML 下的 PlantUML 源文件渲染为同名 PNG。

优先使用 Kroki 的 PlantUML 服务（POST，源文件长度不受 URL 限制），
失败时回退到 PlantUML 官方服务器的压缩 GET 接口。

用法:
    python render_uml.py            # 渲染全部
    python render_uml.py 类图        # 只渲染文件名包含"类图"的源文件
"""
from __future__ import annotations

import sys
import time
import urllib.error
import urllib.request
import zlib
from pathlib import Path

UML_DIR = Path(__file__).resolve().parents[2] / "UML"
KROKI_URL = "https://kroki.io/plantuml/png"
PLANTUML_URL = "https://www.plantuml.com/plantuml/png/"
UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36"

PNG_MAGIC = b"\x89PNG\r\n\x1a\n"


def plantuml_encode(text: str) -> str:
    """PlantUML 官方的 deflate + 自定义 base64 编码。"""
    data = zlib.compress(text.encode("utf-8"), 9)[2:-4]  # 去掉 zlib 头与校验
    alphabet = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_"
    out: list[str] = []
    for i in range(0, len(data), 3):
        chunk = data[i : i + 3]
        chunk = chunk + b"\x00" * (3 - len(chunk))
        out.append(alphabet[chunk[0] >> 2])
        out.append(alphabet[((chunk[0] & 0x03) << 4) | (chunk[1] >> 4)])
        out.append(alphabet[((chunk[1] & 0x0F) << 2) | (chunk[2] >> 6)])
        out.append(alphabet[chunk[2] & 0x3F])
    return "".join(out)


def _get(url: str, timeout: int) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return resp.read()


def render_kroki(source: str, timeout: int = 120) -> bytes:
    req = urllib.request.Request(
        KROKI_URL,
        data=source.encode("utf-8"),
        headers={"Content-Type": "text/plain", "User-Agent": UA},
    )
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return resp.read()


def render_plantuml(source: str, timeout: int = 120) -> bytes:
    return _get(PLANTUML_URL + plantuml_encode(source), timeout)


def png_size(blob: bytes) -> tuple[int, int]:
    return int.from_bytes(blob[16:20], "big"), int.from_bytes(blob[20:24], "big")


def main(argv: list[str]) -> int:
    needle = argv[1] if len(argv) > 1 else ""
    files = sorted(p for p in UML_DIR.glob("*.puml") if needle in p.name)
    if not files:
        print(f"[render_uml] {UML_DIR} 下没有匹配的 .puml 文件")
        return 1

    failures = 0
    for src_path in files:
        source = src_path.read_text(encoding="utf-8")
        png_path = src_path.with_suffix(".png")
        blob = b""
        errors: list[str] = []
        for name, renderer in (("kroki", render_kroki), ("plantuml.com", render_plantuml)):
            for attempt in range(3):
                try:
                    blob = renderer(source)
                    if not blob.startswith(PNG_MAGIC):
                        raise ValueError(blob[:300].decode("utf-8", "replace"))
                    break
                except urllib.error.HTTPError as exc:
                    detail = exc.read()[:400].decode("utf-8", "replace").strip()
                    errors.append(f"{name} HTTP {exc.code}: {detail}")
                    if exc.code == 400:  # 语法错误，换渲染器也没用
                        break
                    time.sleep(1.5)
                except Exception as exc:  # noqa: BLE001
                    errors.append(f"{name}: {exc}")
                    time.sleep(1.5)
            if blob.startswith(PNG_MAGIC):
                break

        if not blob.startswith(PNG_MAGIC):
            failures += 1
            print(f"[FAIL] {src_path.name}")
            for err in errors[-3:]:
                print(f"       {err}")
            continue

        png_path.write_bytes(blob)
        w, h = png_size(blob)
        print(f"[ OK ] {src_path.name:34s} -> {png_path.name:34s} {w}x{h}  {len(blob)/1024:.0f} KB")

    print(f"[render_uml] 完成：{len(files) - failures}/{len(files)} 成功")
    return 0 if failures == 0 else 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
