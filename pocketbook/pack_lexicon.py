#!/usr/bin/env python3
"""Pack Beside Reader gloss JSON into a compact device lexicon."""

from __future__ import annotations

import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(__file__).resolve().parent / "data"


def write_str(buf: bytearray, text: str) -> None:
    raw = text.encode("utf-8")
    if len(raw) > 65535:
        raw = raw[:65535]
    buf.extend(struct.pack("<H", len(raw)))
    buf.extend(raw)


def pack(src: Path, dest: Path) -> None:
    data = json.loads(src.read_text(encoding="utf-8"))
    words = data.get("words") or {}
    forms = data.get("forms") or {}
    phrases = data.get("phrases") or {}
    buf = bytearray()
    buf.extend(b"BRLX")
    buf.extend(struct.pack("<IIII", 1, len(words), len(forms), len(phrases)))
    for key, entry in words.items():
        write_str(buf, key)
        write_str(buf, entry.get("g") or "")
        zipf = int(round(float(entry.get("z") or 0) * 100))
        buf.extend(struct.pack("<h", max(-32768, min(32767, zipf))))
    for key, lemma in forms.items():
        write_str(buf, key)
        write_str(buf, lemma)
    for key, entry in phrases.items():
        write_str(buf, key)
        write_str(buf, entry.get("g") or "")
        zipf = int(round(float(entry.get("z") or 0) * 100))
        buf.extend(struct.pack("<h", max(-32768, min(32767, zipf))))
    dest.write_bytes(buf)
    print(dest.name, dest.stat().st_size, "words", len(words), "forms", len(forms), "phrases", len(phrases))


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    pack(ROOT / "data" / "en-pl.json", OUT / "en-pl.brl")
    pack(ROOT / "data" / "de-pl.json", OUT / "de-pl.brl")


if __name__ == "__main__":
    main()
