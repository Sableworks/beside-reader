#!/usr/bin/env python3
"""Build compact EN→PL and DE→PL gloss data for Beside Reader."""

from __future__ import annotations

import html
import json
import re
from pathlib import Path

from wordfreq import zipf_frequency

ROOT = Path(__file__).resolve().parents[1]
SRC = Path("/Users/mateusz/Desktop/Cursor/Pocketbook dic/build")
OUT = ROOT / "data"

TAG_RE = re.compile(r"<[^>]+>")
FORM_RE = re.compile(
    r"(?:forma|form)\s*→\s*([^;<]+)",
    re.IGNORECASE,
)
INFLECT_RE = re.compile(
    r"czasownika\s+(?:to\s+)?([A-Za-zÄÖÜäöüß\-]+)",
    re.IGNORECASE,
)
SENSE_RE = re.compile(
    r"•\s*(?:<i>[^<]+</i>\s*)?([^•]+)",
    re.IGNORECASE,
)
SKIP_GLOSS = re.compile(
    r"^(forma|form|nazwa|skr\.|contraction)\b",
    re.IGNORECASE,
)


def iter_entries(path: Path):
    key = None
    buf: list[str] = []
    with path.open(encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if "\t" in line:
                maybe, rest = line.split("\t", 1)
                if maybe and len(maybe) <= 80 and not maybe.startswith("<"):
                    if key is not None:
                        yield key, "".join(buf)
                    key = maybe
                    buf = [rest]
                    continue
            if key is not None:
                buf.append(line)
        if key is not None:
            yield key, "".join(buf)


def plain(text: str) -> str:
    text = html.unescape(TAG_RE.sub(" ", text))
    text = text.replace("\xa0", " ")
    return re.sub(r"\s+", " ", text).strip()


def polish_bits(entry: str) -> list[str]:
    bits = []
    for match in re.finditer(
        r"<i>(?:rzecz|czas|przym|przysł|przyim|spójn|zaim)\.</i>\s*([^•<]+)",
        entry,
        flags=re.IGNORECASE,
    ):
        piece = plain(match.group(1))
        piece = re.sub(r"\([^)]*\)", "", piece)
        piece = re.split(r"[.]", piece, maxsplit=1)[0].strip(" ,;")
        if piece and "forma " not in piece.lower() and "imiesłów" not in piece.lower():
            bits.append(piece)
    return bits


def short_gloss(entry: str, headword: str) -> str:
    text = plain(entry)
    if not text:
        return ""
    senses = polish_bits(entry)
    if not senses:
        for match in SENSE_RE.finditer(entry):
            piece = plain(match.group(1))
            piece = re.sub(r"\([^)]*\)", "", piece)
            piece = re.split(r"[.]", piece, maxsplit=1)[0].strip(" ,;")
            if not piece or SKIP_GLOSS.search(piece):
                continue
            if piece.startswith("/") or "forma czasu" in piece.lower():
                continue
            senses.append(piece)
            if len(senses) == 2:
                break
    if not senses:
        lines = [plain(part) for part in re.split(r"<br\s*/?>", entry)]
        for line in lines:
            if not line or line.startswith("/") or "forma" in line.lower():
                continue
            if re.search(r"[ąćęłńóśźż]", line):
                senses.append(re.split(r"[.;(]", line, maxsplit=1)[0].strip(" ,"))
                break
    cleaned = []
    for sense in senses:
        sense = re.sub(r"\([^)]*\)", "", sense)
        sense = re.sub(r"\s+", " ", sense).strip(" ,;")
        # Drop a leading German headword copied into the gloss.
        sense = re.sub(
            rf"^{re.escape(headword)}\b[\w\s\(\)\-]*?(?=[a-ząćęłńóśźż])",
            "",
            sense,
            flags=re.IGNORECASE,
        ).strip(" ,;")
        if not sense:
            continue
        if sense.lower() == headword.lower() and not re.search(r"[ąćęłńóśźż]", sense):
            # Same spelling in both languages is not a useful margin gloss.
            if len(sense) < 18:
                continue
        if sense not in cleaned:
            cleaned.append(sense)
        if len(cleaned) == 2:
            break
    gloss = "; ".join(cleaned)
    gloss = gloss.replace("(", "").replace(")", "")
    gloss = re.sub(r"\s*;\s*", "; ", gloss)
    gloss = re.sub(r"\s+", " ", gloss).strip(" ;,")
    if len(gloss) > 46:
        gloss = gloss[:43].rsplit(" ", 1)[0] + "…"
    return gloss


def form_target(entry: str) -> str:
    text = plain(entry)
    match = FORM_RE.search(text)
    if match:
        target = match.group(1).split(",")[0].strip()
        target = re.sub(r"^to\s+", "", target, flags=re.IGNORECASE)
        return target
    # Only treat the whole entry as a form when it does not also carry a real sense.
    if text.lower().startswith("forma") or re.search(
        r"^(?:•\s*)?(?:czas\.|rzecz\.)?\s*(?:forma|imiesłów)",
        text,
        re.I,
    ):
        inflected = INFLECT_RE.search(text)
        if inflected:
            return inflected.group(1)
    return ""


def clean_full(entry: str) -> str:
    text = plain(entry)
    text = re.sub(r"/[^/]{1,40}/", "", text)
    text = re.sub(r"\s+", " ", text).strip()
    if len(text) > 700:
        text = text[:697].rsplit(" ", 1)[0] + "…"
    return text


def build_pair(src_name: str, lang: str) -> dict:
    path = SRC / src_name
    raw: dict[str, str] = {}
    for key, entry in iter_entries(path):
        raw[key] = entry

    lemmas: dict[str, dict] = {}
    forms: dict[str, str] = {}

    def resolve(word: str, depth: int = 0) -> str:
        if depth > 4:
            return word
        entry = raw.get(word) or raw.get(word.lower()) or raw.get(word.capitalize())
        if not entry:
            return word
        target = form_target(entry)
        if target and target != word:
            return resolve(target, depth + 1)
        return word

    for key, entry in raw.items():
        if key.startswith("-") or len(key) > 60:
            continue
        target = form_target(entry)
        gloss = short_gloss(entry, key)
        inflection = bool(
            re.search(
                r"\b(forma|imiesłów|past simple|past participle|Partizip)\b",
                plain(entry),
                re.I,
            )
        )
        if target and target.lower() != key.lower() and (inflection or not gloss):
            lemma = resolve(key)
            forms[key] = lemma
            low = key.lower()
            # A capitalised alias must not replace the ordinary lowercase form.
            if low == key or low not in forms:
                forms[low] = lemma
            continue
        if not gloss:
            continue
        lemma_key = key
        zipf = zipf_frequency(key.lower(), lang)
        lemmas[lemma_key] = {
            "g": gloss,
            "z": round(zipf, 2),
            "f": clean_full(entry),
        }
        if key.lower() != key:
            lemmas.setdefault(key.lower(), lemmas[lemma_key])

    # Keep form pointers only when the lemma has a gloss.
    kept_forms = {}
    for form, lemma in forms.items():
        if lemma in lemmas or lemma.lower() in lemmas:
            kept_forms[form] = lemma if lemma in lemmas else lemma.lower()

    phrases = {
        key: value
        for key, value in lemmas.items()
        if " " in key and 2 <= len(key.split()) <= 6
    }
    words = {key: value for key, value in lemmas.items() if " " not in key}
    return {"words": words, "forms": kept_forms, "phrases": phrases}


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    en = build_pair("en-pl.txt", "en")
    de = build_pair("de-pl.txt", "de")
    (OUT / "en-pl.json").write_text(
        json.dumps(en, ensure_ascii=False, separators=(",", ":")),
        encoding="utf-8",
    )
    (OUT / "de-pl.json").write_text(
        json.dumps(de, ensure_ascii=False, separators=(",", ":")),
        encoding="utf-8",
    )
    print(
        "en",
        len(en["words"]),
        "forms",
        len(en["forms"]),
        "phrases",
        len(en["phrases"]),
    )
    print(
        "de",
        len(de["words"]),
        "forms",
        len(de["forms"]),
        "phrases",
        len(de["phrases"]),
    )
    for sample in ("rescue", "whisper", "threshold", "alibi"):
        print(sample, en["words"].get(sample))
    for sample in ("Zeuge", "zeuge", "retten", "Schwelle"):
        print(sample, de["words"].get(sample) or de["words"].get(sample.lower()))


if __name__ == "__main__":
    main()
