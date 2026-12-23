import { inflateRawSync } from "node:zlib";
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { analyzeBook, pageGlosses } from "../js/analyze.js";
import { isHard, lookup } from "../js/lexicon.js";

const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..");
const failures = [];
let passed = 0;

function check(name, ok, detail = "") {
  if (ok) {
    passed += 1;
    console.log(`PASS  ${name}`);
  } else {
    failures.push(detail ? `${name}: ${detail}` : name);
    console.log(`FAIL  ${name}${detail ? ` — ${detail}` : ""}`);
  }
}

function loadLexicon(lang) {
  const file = lang === "de" ? "data/de-pl.json" : "data/en-pl.json";
  const data = JSON.parse(readFileSync(join(ROOT, file), "utf8"));
  const phrases = Object.keys(data.phrases).sort((a, b) => b.length - a.length);
  const phrasesByFirst = new Map();
  for (const phrase of phrases) {
    const first = phrase.split(" ")[0].toLowerCase();
    if (!phrasesByFirst.has(first)) phrasesByFirst.set(first, []);
    phrasesByFirst.get(first).push(phrase);
  }
  return { ...data, phraseList: phrases, phrasesByFirst };
}

function u16(buf, offset) {
  return buf[offset] | (buf[offset + 1] << 8);
}
function u32(buf, offset) {
  return (buf[offset] | (buf[offset + 1] << 8) | (buf[offset + 2] << 16) | (buf[offset + 3] << 24)) >>> 0;
}

function readZip(path) {
  const buf = readFileSync(path);
  let eocd = -1;
  for (let i = buf.length - 22; i >= Math.max(0, buf.length - 22 - 65535); i -= 1) {
    if (u32(buf, i) === 0x06054b50) {
      eocd = i;
      break;
    }
  }
  if (eocd < 0) throw new Error(`not a zip: ${path}`);
  const count = u16(buf, eocd + 10);
  let offset = u32(buf, eocd + 16);
  const files = new Map();
  for (let i = 0; i < count; i += 1) {
    const method = u16(buf, offset + 10);
    const compressed = u32(buf, offset + 20);
    const nameLen = u16(buf, offset + 28);
    const extraLen = u16(buf, offset + 30);
    const commentLen = u16(buf, offset + 32);
    const localOffset = u32(buf, offset + 42);
    const name = buf.subarray(offset + 46, offset + 46 + nameLen).toString("utf8");
    const localName = u16(buf, localOffset + 26);
    const localExtra = u16(buf, localOffset + 28);
    const dataStart = localOffset + 30 + localName + localExtra;
    const payload = buf.subarray(dataStart, dataStart + compressed);
    const raw = method === 0 ? payload : inflateRawSync(payload);
    files.set(name, raw.toString("utf8"));
    offset += 46 + nameLen + extraLen + commentLen;
  }
  return files;
}

function parseSample(path) {
  const files = readZip(path);
  const container = files.get("META-INF/container.xml");
  const opfPath = container.match(/full-path="([^"]+)"/)[1];
  const opf = files.get(opfPath);
  const opfDir = opfPath.includes("/") ? opfPath.slice(0, opfPath.lastIndexOf("/")) : "";
  const title = (opf.match(/<dc:title[^>]*>([^<]+)/) || [])[1] || "Bez tytułu";
  const manifest = new Map();
  for (const match of opf.matchAll(/<item\b[^>]*>/g)) {
    const id = match[0].match(/\bid="([^"]+)"/)?.[1];
    const href = match[0].match(/\bhref="([^"]+)"/)?.[1];
    if (id && href) manifest.set(id, href);
  }
  const chapters = [];
  for (const match of opf.matchAll(/<itemref\b[^>]*>/g)) {
    const idref = match[0].match(/\bidref="([^"]+)"/)?.[1];
    const href = manifest.get(idref);
    if (!href) continue;
    const full = `${opfDir}/${href}`.replace(/\/+/g, "/");
    const html = files.get(full) || files.get(href);
    if (!html) continue;
    const blocks = [];
    for (const block of html.matchAll(/<(h[1-3]|p|li|blockquote)\b[^>]*>([\s\S]*?)<\/\1>/gi)) {
      const text = block[2].replace(/<[^>]+>/g, " ").replace(/\s+/g, " ").trim();
      if (text) blocks.push({ type: block[1].toLowerCase() === "p" || block[1].toLowerCase() === "li" ? "p" : "h", text });
    }
    if (!blocks.length) continue;
    const heading = blocks.find((block) => block.type === "h")?.text || `Dział ${chapters.length + 1}`;
    chapters.push({ title: heading, blocks });
  }
  return { title, chapters };
}

function piecesOf(analysis) {
  return analysis.flatMap((chapter) => chapter.blocks.flatMap((block) => block.pieces));
}

function hardTexts(analysis) {
  return piecesOf(analysis).filter((piece) => piece.hard).map((piece) => piece.text);
}

const en = loadLexicon("en");
const de = loadLexicon("de");

check("said resolves to say", lookup(en, "said")?.lemma === "say", JSON.stringify(lookup(en, "said")));
check("clerk stays clerk", lookup(en, "clerk")?.lemma === "clerk", JSON.stringify(lookup(en, "clerk")));
check("clerk is hard at B1", isHard(lookup(en, "clerk"), "B1"));
check("the is not hard at B1", !isHard(lookup(en, "the"), "B1"));
check("Häuser resolves", Boolean(lookup(de, "Häuser")), JSON.stringify(lookup(de, "Häuser")));
check("aufstehen resolves", lookup(de, "aufstehen")?.lemma === "aufstehen");

const enBook = parseSample(join(ROOT, "samples/the-glass-key.epub"));
const deBook = parseSample(join(ROOT, "samples/der-glaeserne-schluessel.epub"));
check("English sample has 4 chapters", enBook.chapters.length === 4, String(enBook.chapters.length));
check("German sample has 4 chapters", deBook.chapters.length === 4, String(deBook.chapters.length));
check("English sample title", /Glass Key/i.test(enBook.title), enBook.title);
check("German sample title", /gläserne Schlüssel/i.test(deBook.title), deBook.title);
check("English sample opens as a story", /Mara Ellison reached the harbour museum/i.test(enBook.chapters[0].blocks.map((block) => block.text).join(" ")));
check("German sample opens as a story", /Lena Vogt kam nach Mitternacht/i.test(deBook.chapters[0].blocks.map((block) => block.text).join(" ")));

const enB1 = analyzeBook(enBook, en, "en", "B1");
const enC2 = analyzeBook(enBook, en, "en", "C2");
const deB1 = analyzeBook(deBook, de, "de", "B1");

const enHard = hardTexts(enB1);
check("English B1 marks hard words", enHard.length >= 8, String(enHard.length));
check("Mara is not marked", !enHard.includes("Mara"));
check("Hale is not marked", !enHard.includes("Hale"));
check("Pike is not marked", !enHard.includes("Pike"));
check("Owen is not marked", !enHard.includes("Owen"));
check("phrase come to the rescue is marked", enHard.some((text) => /come to the rescue/i.test(text)), enHard.filter((t) => /rescue/i.test(t)).join(" | "));
check("inflected phrase came to the rescue is marked", enHard.some((text) => /came to the rescue/i.test(text)), enHard.filter((t) => /rescue/i.test(t)).join(" | "));
check("C2 marks fewer words than B1", hardTexts(enC2).length < enHard.length, `${hardTexts(enC2).length} vs ${enHard.length}`);
check("B1 sample is a denser showcase than C2", hardTexts(enB1).length > hardTexts(enC2).length * 3, `${hardTexts(enB1).length} vs ${hardTexts(enC2).length}`);

const chapter1 = enB1[0];
const glossed = [];
const repeats = [];
const seen = new Set();
for (const block of chapter1.blocks) {
  for (const piece of block.pieces) {
    if (!piece.hard) continue;
    if (piece.gloss) {
      glossed.push(piece.lemma);
      check(`first gloss has meaning: ${piece.lemma}`, Boolean(piece.meaning), piece.text);
      if (seen.has(piece.lemma)) failures.push(`duplicate first gloss ${piece.lemma}`);
      seen.add(piece.lemma);
    } else if (seen.has(piece.lemma)) {
      repeats.push(piece.lemma);
    }
  }
}
check("chapter has first-occurrence glosses", glossed.length >= 4, String(glossed.length));
check("later repeats stay bold without a new gloss", repeats.length >= 1, String(repeats.length));

const page = pageGlosses(chapter1.blocks.slice(0, 3));
check("page glosses keep at most 8", page.length <= 8, String(page.length));
check("page glosses are unique", new Set(page.map((piece) => piece.lemma)).size === page.length);

const deHard = hardTexts(deB1);
check("German B1 marks hard words", deHard.length >= 8, String(deHard.length));
check("Lena is not marked", !deHard.includes("Lena"));
check("German glosses are present", piecesOf(deB1).some((piece) => piece.hard && piece.gloss && piece.meaning));
check("Regen ... auf is not treated as aufregen", !deHard.some((text) => /^aufregen$/i.test(text)));

const blot = piecesOf(enB1).find((piece) => piece.text === "blot" && piece.hard);
check("blot is marked with a Polish gloss", Boolean(blot?.meaning), blot ? blot.meaning : "missing");

console.log(`\n${passed} passed, ${failures.length} failed`);
if (failures.length) {
  for (const failure of failures) console.log(` - ${failure}`);
  process.exit(1);
}
