#!/usr/bin/env python3
"""Build a single HTML reader that opens from disk."""

from __future__ import annotations

import base64
import gzip
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "beside-reader.html"


def data_uri(path: Path, mime: str) -> str:
    payload = base64.b64encode(path.read_bytes()).decode("ascii")
    return f"data:{mime};base64,{payload}"


def strip_module(source: str) -> str:
    source = re.sub(r"^import\s+.+?;\s*$", "", source, flags=re.M)
    source = re.sub(r"^export\s+", "", source, flags=re.M)
    return source.strip() + "\n"


def packed_json(path: Path) -> str:
    raw = path.read_bytes()
    json.loads(raw)
    return base64.b64encode(gzip.compress(raw, compresslevel=9)).decode("ascii")


def main() -> None:
    html = (ROOT / "index.html").read_text(encoding="utf-8")
    css = (ROOT / "css" / "app.css").read_text(encoding="utf-8")
    scripts = "\n".join(
        strip_module((ROOT / "js" / name).read_text(encoding="utf-8"))
        for name in ("epub.js", "lexicon.js", "analyze.js", "app.js")
    )
    packed = {
        "en": packed_json(ROOT / "data" / "en-pl.json"),
        "de": packed_json(ROOT / "data" / "de-pl.json"),
    }
    samples = {
        "the-glass-key.epub": base64.b64encode((ROOT / "samples" / "the-glass-key.epub").read_bytes()).decode("ascii"),
        "der-glaeserne-schluessel.epub": base64.b64encode((ROOT / "samples" / "der-glaeserne-schluessel.epub").read_bytes()).decode("ascii"),
    }
    favicon = data_uri(ROOT / "favicon.svg", "image/svg+xml")
    brand = data_uri(ROOT / "splash-brand.png", "image/png")
    app = data_uri(ROOT / "splash-app.png", "image/png")

    html = html.replace(
        '<link rel="icon" href="favicon.svg" type="image/svg+xml" />',
        f'<link rel="icon" href="{favicon}" type="image/svg+xml" />',
    )
    html = html.replace(
        '<link rel="stylesheet" href="css/app.css?v=18" />',
        f"<style>\n{css}\n</style>",
    )
    html = html.replace('src="splash-brand.png?v=2"', f'src="{brand}"')
    html = html.replace('src="splash-app.png?v=2"', f'src="{app}"')
    script_tag = re.search(r'    <script type="module" src="js/app\.js\?v=\d+"></script>', html)
    if not script_tag:
        raise SystemExit("Standalone HTML still points at external files.")
    inline = (
        "    <script>\n"
        f"window.BESIDE_PACKED = {json.dumps(packed)};\n"
        f"window.BESIDE_SAMPLES = {json.dumps(samples)};\n"
        f"{scripts}"
        "    </script>"
    )
    html = html[: script_tag.start()] + inline + html[script_tag.end() :]
    if "js/app.js" in html or "css/app.css" in html:
        raise SystemExit("Standalone HTML still points at external files.")
    OUT.write_text(html, encoding="utf-8")
    print(f"{OUT.name} {OUT.stat().st_size}")


if __name__ == "__main__":
    main()
