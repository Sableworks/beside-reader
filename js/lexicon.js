const cache = new Map();

function bytesFromBase64(text) {
  const binary = atob(text);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i += 1) bytes[i] = binary.charCodeAt(i);
  return bytes;
}

async function readPackedLexicon(lang) {
  const packed = globalThis.BESIDE_PACKED?.[lang];
  if (!packed) return null;
  const stream = new Blob([bytesFromBase64(packed)]).stream().pipeThrough(new DecompressionStream("gzip"));
  return JSON.parse(await new Response(stream).text());
}

export async function loadLexicon(lang) {
  if (cache.has(lang)) return cache.get(lang);
  let data = globalThis.BESIDE_LEXICON?.[lang] || (await readPackedLexicon(lang));
  if (!data) {
    const file = lang === "de" ? "data/de-pl.json" : "data/en-pl.json";
    const response = await fetch(file);
    if (!response.ok) throw new Error("Nie udało się wczytać słownika.");
    data = await response.json();
  }
  const phrases = Object.keys(data.phrases).sort((a, b) => b.length - a.length);
  const phrasesByFirst = new Map();
  for (const phrase of phrases) {
    const first = phrase.split(" ")[0].toLowerCase();
    if (!phrasesByFirst.has(first)) phrasesByFirst.set(first, []);
    phrasesByFirst.get(first).push(phrase);
  }
  const packed = { ...data, phraseList: phrases, phrasesByFirst };
  cache.set(lang, packed);
  return packed;
}

export function lookup(lexicon, surface) {
  const raw = surface.trim();
  if (!raw) return null;
  const candidates = [raw, raw.toLowerCase(), raw[0].toUpperCase() + raw.slice(1).toLowerCase()];
  for (const key of candidates) {
    if (lexicon.phrases[key]) return { lemma: key, ...lexicon.phrases[key] };
    const direct = lexicon.words[key];
    let lemma = lexicon.forms[key];
    const lowerLemma = lexicon.forms[key.toLowerCase()];
    if (lemma && lowerLemma && lemma !== lowerLemma) {
      const rare = lexicon.words[lemma] || lexicon.words[lemma.toLowerCase()];
      const common = lexicon.words[lowerLemma] || lexicon.words[lowerLemma.toLowerCase()];
      if ((common?.z || 0) > (rare?.z || 0) + 1) lemma = lowerLemma;
    }
    const formed = lemma ? lexicon.words[lemma] || lexicon.words[lemma.toLowerCase()] : null;
    const alias =
      Boolean(direct) &&
      Boolean(lemma) &&
      key === key.toLowerCase() &&
      lemma !== lemma.toLowerCase();
    if (formed && !alias && !lemma.includes(" ") && (!direct || (formed.z || 0) >= (direct.z || 0))) {
      return { lemma, ...formed };
    }
    if (direct) return { lemma: key, ...direct };
  }
  return null;
}

const CUTOFF = { B1: 4.09, B2: 3.7, C1: 3.4, C2: 3.15 };

export function isHard(entry, level) {
  if (!entry?.g) return false;
  const zipf = entry.z || 0;
  if (zipf === 0) return true;
  return zipf < CUTOFF[level];
}
