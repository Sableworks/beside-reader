import { isHard, lookup } from "./lexicon.js?v=11";

const TOKEN = /[\p{L}\p{M}]+(?:['’][\p{L}\p{M}]+)?|\d+|[^\s]/gu;
const SEPARABLE = ["ab", "an", "auf", "aus", "bei", "ein", "mit", "nach", "vor", "zu", "zurück", "fest", "her", "hin"];

function tokensOf(text) {
  return text.match(TOKEN) || [];
}

function phraseFirstKeys(token, lexicon) {
  const keys = new Set([token.toLowerCase()]);
  const lemma = lexicon.forms[token] || lexicon.forms[token.toLowerCase()];
  if (lemma && !lemma.includes(" ")) keys.add(lemma.toLowerCase());
  return keys;
}

function phraseAt(tokens, index, lexicon) {
  const options = [];
  const seen = new Set();
  for (const key of phraseFirstKeys(tokens[index], lexicon)) {
    for (const phrase of lexicon.phrasesByFirst.get(key) || []) {
      if (seen.has(phrase)) continue;
      seen.add(phrase);
      options.push(phrase);
    }
  }
  options.sort((a, b) => b.length - a.length);
  for (const phrase of options) {
    const parts = phrase.split(" ");
    if (index + parts.length > tokens.length) continue;
    const slice = tokens.slice(index, index + parts.length);
    if (slice.some((token) => !/^[\p{L}\p{M}'’]+$/u.test(token))) continue;
    const surfaceParts = slice.map((token) => token.toLowerCase());
    const wanted = phrase.toLowerCase();
    const wantedFirst = wanted.split(" ")[0];
    if (surfaceParts[0] !== wantedFirst) {
      const lemma = lexicon.forms[slice[0]] || lexicon.forms[surfaceParts[0]];
      if (!lemma || lemma.toLowerCase() !== wantedFirst) continue;
      surfaceParts[0] = wantedFirst;
    }
    const surface = surfaceParts.join(" ");
    const loose = wanted
      .replaceAll("someone's", "(?:the|a|an|his|her|my|their|our)")
      .replaceAll("somebody's", "(?:the|a|an|his|her|my|their|our)");
    if (surface === wanted || (loose !== wanted && new RegExp(`^${loose}$`).test(surface))) {
      return { phrase, length: parts.length, entry: lookup(lexicon, phrase) };
    }
  }
  return null;
}

function germanSeparable(tokens, index, lexicon) {
  const verb = tokens[index];
  if (!/^[\p{L}]+$/u.test(verb)) return null;
  for (let j = index + 1; j < Math.min(tokens.length, index + 8); j += 1) {
    const maybe = tokens[j].toLowerCase();
    if (!SEPARABLE.includes(maybe)) continue;
    const next = tokens[j + 1] || "";
    // A separable prefix sits at the end of its clause, not before an article.
    if (next && !/^[,.;:!?]$/.test(next)) continue;
    const entry = lookup(lexicon, maybe + verb.toLowerCase()) || lookup(lexicon, verb.toLowerCase() + maybe);
    if (entry) return { entry, prefixIndex: j, lemma: entry.lemma };
  }
  return null;
}

function bareName(token) {
  return token.replace(/['’]s$/u, "");
}

function looksLikeName(token) {
  return /^[A-ZÄÖÜ][a-zäöüß]+$/.test(bareName(token));
}

function nameGloss(entry) {
  const gloss = (entry?.g || "").toLowerCase();
  return /^(nazwa|imię|imie|nazwisko)\b/.test(gloss) || /\bimię\b/.test(gloss);
}

function bookNames(book, lang) {
  const names = new Set();
  for (const chapter of book.chapters) {
    for (const block of chapter.blocks) {
      const tokens = tokensOf(block.text);
      for (let i = 0; i < tokens.length; i += 1) {
        const previous = tokens[i - 1] || "";
        const sentenceStart = i === 0 || /^[.!?]$/.test(previous);
        const token = bareName(tokens[i]);
        if (!looksLikeName(tokens[i])) continue;
        if (lang === "en" && !sentenceStart) names.add(token);
        if (lang === "de" && looksLikeName(previous) && !sentenceStart) names.add(token);
      }
    }
  }
  return names;
}

export function analyzeBook(book, lexicon, lang, level) {
  const names = bookNames(book, lang);
  return book.chapters.map((chapter, chapterIndex) => {
    const seen = new Set();
    const blocks = chapter.blocks.map((block) => {
      const tokens = tokensOf(block.text);
      const pieces = [];
      for (let i = 0; i < tokens.length; i += 1) {
        const phrase = phraseAt(tokens, i, lexicon);
        if (phrase?.entry && isHard(phrase.entry, level)) {
          const surface = tokens.slice(i, i + phrase.length).join(" ");
          const first = !seen.has(phrase.entry.lemma);
          seen.add(phrase.entry.lemma);
          pieces.push({
            text: surface,
            hard: true,
            gloss: first,
            lemma: phrase.entry.lemma,
            meaning: phrase.entry.g,
            zipf: phrase.entry.z || 0,
            full: phrase.entry.f,
          });
          i += phrase.length - 1;
          continue;
        }

        const token = tokens[i];
        const previous = tokens[i - 1] || "";
        const name = bareName(token);
        if (names.has(name) || names.has(token)) {
          pieces.push({ text: token, hard: false });
          continue;
        }
        if (lang === "de" && looksLikeName(token) && looksLikeName(previous)) {
          pieces.push({ text: token, hard: false });
          continue;
        }
        let entry = lookup(lexicon, token);
        if (entry && nameGloss(entry)) {
          pieces.push({ text: token, hard: false });
          continue;
        }
        if (lang === "de") {
          const sep = germanSeparable(tokens, i, lexicon);
          if (sep?.entry && isHard(sep.entry, level)) entry = sep.entry;
        }
        if (entry && isHard(entry, level) && /^[\p{L}]/u.test(token)) {
          const first = !seen.has(entry.lemma);
          seen.add(entry.lemma);
          pieces.push({
            text: token,
            hard: true,
            gloss: first,
            lemma: entry.lemma,
            meaning: entry.g,
            zipf: entry.z || 0,
            full: entry.f,
          });
        } else {
          pieces.push({ text: token, hard: false });
        }
      }
      return { type: block.type, pieces };
    });
    return { title: chapter.title, index: chapterIndex, blocks };
  });
}

export function paginate(chapter, fontSize) {
  const budget = Math.max(420, Math.round(980 - (fontSize - 20) * 28));
  const pages = [];
  let current = [];
  let used = 0;
  for (const block of chapter.blocks) {
    const size = block.pieces.reduce((sum, piece) => sum + piece.text.length + 1, 0) + 40;
    if (current.length && used + size > budget) {
      pages.push(current);
      current = [];
      used = 0;
    }
    current.push(block);
    used += size;
  }
  if (current.length) pages.push(current);
  return pages.length ? pages : [[]];
}

export function pageGlosses(blocks, limit = 8) {
  const found = [];
  const seen = new Set();
  for (const block of blocks) {
    for (const piece of block.pieces) {
      if (!piece.hard || !piece.gloss || seen.has(piece.lemma)) continue;
      seen.add(piece.lemma);
      found.push(piece);
    }
  }
  found.sort((a, b) => a.zipf - b.zipf);
  return found.slice(0, limit).sort((a, b) => a.lemma.localeCompare(b.lemma, "pl"));
}
