import { analyzeBook, pageGlosses, paginate } from "./analyze.js?v=14";
import { parseEpub, sha256 } from "./epub.js?v=13";
import { loadLexicon, lookup } from "./lexicon.js?v=13";

const splash = document.getElementById("splash");
const app = document.getElementById("app");
const start = document.getElementById("start");
const reader = document.getElementById("reader");
const statusEl = document.getElementById("start-status");
const pageEl = document.getElementById("page");
const glossEl = document.getElementById("glosses");
const hoverCloud = document.getElementById("hover-cloud");
const hoverWord = document.getElementById("hover-word");
const hoverBody = document.getElementById("hover-body");

const state = {
  lang: localStorage.getItem("beside.lang") || "",
  level: localStorage.getItem("beside.level") || "",
  fontSize: Number(localStorage.getItem("beside.font") || 21),
  book: null,
  bookId: "",
  hasLastBook: false,
  analysis: null,
  lexicon: null,
  chapter: 0,
  page: 0,
  pages: [],
};

function positionKey() {
  return state.bookId ? `beside.pos:${state.bookId}:${state.lang}:${state.level}` : "";
}

function savePosition() {
  const key = positionKey();
  if (!key) return;
  localStorage.setItem(key, JSON.stringify({ chapter: state.chapter, page: state.page }));
}

function restorePosition() {
  const key = positionKey();
  if (!key) return;
  try {
    const saved = JSON.parse(localStorage.getItem(key) || "null");
    if (!saved) return;
    if (saved.chapter >= 0 && saved.chapter < state.analysis.length) state.chapter = saved.chapter;
    state.page = saved.page >= 0 ? saved.page : 0;
  } catch {
    // A damaged position entry can be ignored.
  }
}

function setStatus(text) {
  statusEl.textContent = text;
}

function markChoices() {
  for (const button of document.querySelectorAll("[data-lang]")) {
    button.classList.toggle("selected", button.dataset.lang === state.lang);
  }
  for (const button of document.querySelectorAll("[data-level]")) {
    button.classList.toggle("selected", button.dataset.level === state.level);
  }
  document.getElementById("sample-en").classList.toggle("hidden", state.lang !== "en");
  document.getElementById("sample-de").classList.toggle("hidden", state.lang !== "de");
  document.getElementById("resume-book").classList.toggle("hidden", !(state.lang && state.level && state.hasLastBook));
}

function openDb() {
  return new Promise((resolve, reject) => {
    const request = indexedDB.open("beside-reader", 2);
    request.onupgradeneeded = () => {
      const db = request.result;
      if (!db.objectStoreNames.contains("analysis")) db.createObjectStore("analysis");
      if (!db.objectStoreNames.contains("books")) db.createObjectStore("books");
    };
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error);
  });
}

async function saveLastBook(buffer, label) {
  try {
    const db = await openDb();
    await new Promise((resolve, reject) => {
      const tx = db.transaction("books", "readwrite");
      tx.objectStore("books").put({ label, buffer }, "last");
      tx.oncomplete = () => resolve();
      tx.onerror = () => reject(tx.error);
    });
    state.hasLastBook = true;
  } catch {
    // Reading can continue even if the last book cannot be stored.
  }
}

async function loadLastBook() {
  try {
    const db = await openDb();
    return await new Promise((resolve, reject) => {
      const tx = db.transaction("books", "readonly");
      const request = tx.objectStore("books").get("last");
      request.onsuccess = () => resolve(request.result || null);
      request.onerror = () => reject(request.error);
    });
  } catch {
    return null;
  }
}

async function cacheGet(key) {
  try {
    const db = await openDb();
    return await new Promise((resolve, reject) => {
      const tx = db.transaction("analysis", "readonly");
      const request = tx.objectStore("analysis").get(key);
      request.onsuccess = () => resolve(request.result || null);
      request.onerror = () => reject(request.error);
    });
  } catch {
    return null;
  }
}

async function cacheSet(key, value) {
  try {
    const db = await openDb();
    await new Promise((resolve, reject) => {
      const tx = db.transaction("analysis", "readwrite");
      tx.objectStore("analysis").put(value, key);
      tx.oncomplete = () => resolve();
      tx.onerror = () => reject(tx.error);
    });
  } catch {
    // The book can still be read if the browser blocks local storage.
  }
}

function needsChoice() {
  if (!state.lang || !state.level) {
    setStatus("Najpierw wybierz język książki i poziom.");
    return true;
  }
  return false;
}

function escapeHtml(text) {
  return text
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;");
}

function renderPieces(pieces) {
  let html = "";
  let plain = "";
  for (const piece of pieces) {
    const text = escapeHtml(piece.text);
    const glue =
      plain &&
      !/^[,.;:!?…)\]»”"']/.test(piece.text) &&
      !/[(\[„«"“]$/.test(plain)
        ? " "
        : "";
    plain += `${glue}${piece.text}`;
    if (piece.hard) {
      html += `${glue}<span class="hard" tabindex="0" data-lemma="${escapeHtml(piece.lemma)}" data-meaning="${escapeHtml(piece.meaning || "")}">${text}</span>`;
    } else {
      html += `${glue}${text}`;
    }
  }
  return html;
}

function hideCloud() {
  hoverCloud.classList.add("hidden");
}

function cleanDefinition(text) {
  return (text || "")
    .replace(/\bUsage:\s*/g, "")
    .replace(/\s+/g, " ")
    .trim();
}

function placeCloud(target) {
  const rect = target.getBoundingClientRect();
  const width = hoverCloud.offsetWidth;
  const height = hoverCloud.offsetHeight;
  let left = rect.left;
  let top = rect.top - height - 8;
  if (left + width > window.innerWidth - 12) left = window.innerWidth - width - 12;
  if (top < 12) top = rect.bottom + 8;
  hoverCloud.style.left = `${Math.max(12, left)}px`;
  hoverCloud.style.top = `${Math.max(12, top)}px`;
}

function showCloud(target) {
  const lemma = target.dataset.lemma;
  const entry = lookup(state.lexicon, lemma);
  const meaning = cleanDefinition(target.dataset.meaning || entry?.g || "");
  hoverWord.textContent = lemma;
  hoverBody.textContent = meaning || "Brak hasła w słowniku.";
  hoverCloud.classList.remove("hidden");
  placeCloud(target);
}

function showPage() {
  hideCloud();
  const chapter = state.analysis[state.chapter];
  state.pages = paginate(chapter, state.fontSize);
  if (state.page >= state.pages.length) state.page = state.pages.length - 1;
  const blocks = state.pages[state.page];
  pageEl.style.fontSize = `${state.fontSize}px`;
  pageEl.innerHTML = blocks
    .map((block) => {
      const tag = block.type === "h" ? "h1" : "p";
      return `<${tag}>${renderPieces(block.pieces)}</${tag}>`;
    })
    .join("");
  const glosses = pageGlosses(blocks);
  glossEl.innerHTML = glosses.length
    ? glosses
        .map(
          (piece) =>
            `<p class="gloss"><b>${escapeHtml(piece.text)}</b><span>${escapeHtml(piece.meaning)}</span></p>`
        )
        .join("")
    : `<p class="gloss"><span>Na tej stronie nie ma nowych podpowiedzi.</span></p>`;
  document.getElementById("book-title").textContent = state.book.title;
  document.getElementById("chapter-title").textContent = chapter.title;
  document.getElementById("page-label").textContent =
    `Dział ${state.chapter + 1} z ${state.analysis.length} · strona ${state.page + 1} z ${state.pages.length}`;
  savePosition();
}

async function openBuffer(buffer, label) {
  if (needsChoice()) return;
  setStatus("Otwieram książkę…");
  const book = await parseEpub(buffer);
  const id = await sha256(buffer);
  state.bookId = id;
  const key = `${id}:${state.lang}:${state.level}:v9`;
  state.lexicon = await loadLexicon(state.lang);
  let analysis = await cacheGet(key);
  if (!analysis) {
    setStatus("Analizuję tekst. To dzieje się raz dla tej książki i poziomu.");
    analysis = analyzeBook(book, state.lexicon, state.lang, state.level);
    await cacheSet(key, analysis);
  }
  state.book = book;
  state.analysis = analysis;
  state.chapter = 0;
  state.page = 0;
  restorePosition();
  start.classList.add("hidden");
  reader.classList.remove("hidden");
  showPage();
  await saveLastBook(buffer, label || book.title);
  setStatus(label || "");
}

function bytesFromBase64(text) {
  const binary = atob(text);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i += 1) bytes[i] = binary.charCodeAt(i);
  return bytes;
}

async function openSample(file) {
  const packed = globalThis.BESIDE_SAMPLES?.[file];
  if (packed) {
    await openBuffer(bytesFromBase64(packed).buffer);
    return;
  }
  const response = await fetch(`samples/${file}`);
  if (!response.ok) throw new Error("Nie udało się wczytać przykładu.");
  await openBuffer(await response.arrayBuffer());
}

function bind() {
  document.getElementById("lang-choices").addEventListener("click", (event) => {
    const button = event.target.closest("[data-lang]");
    if (!button) return;
    state.lang = button.dataset.lang;
    localStorage.setItem("beside.lang", state.lang);
    markChoices();
  });
  document.getElementById("level-choices").addEventListener("click", (event) => {
    const button = event.target.closest("[data-level]");
    if (!button) return;
    state.level = button.dataset.level;
    localStorage.setItem("beside.level", state.level);
    markChoices();
  });
  document.getElementById("epub-input").addEventListener("change", async (event) => {
    const file = event.target.files?.[0];
    if (!file) return;
    try {
      await openBuffer(await file.arrayBuffer(), file.name);
    } catch (error) {
      setStatus(error.message || "Nie udało się otworzyć pliku.");
    }
  });
  document.getElementById("sample-en").addEventListener("click", () => {
    openSample("the-glass-key.epub").catch((error) => setStatus(error.message));
  });
  document.getElementById("sample-de").addEventListener("click", () => {
    openSample("der-glaeserne-schluessel.epub").catch((error) => setStatus(error.message));
  });
  document.getElementById("back-btn").addEventListener("click", () => {
    reader.classList.add("hidden");
    start.classList.remove("hidden");
    markChoices();
  });
  document.getElementById("resume-book").addEventListener("click", async () => {
    const saved = await loadLastBook();
    if (!saved?.buffer) {
      setStatus("Nie znaleziono ostatniej książki.");
      return;
    }
    try {
      await openBuffer(saved.buffer, saved.label || "");
    } catch (error) {
      setStatus(error.message || "Nie udało się otworzyć ostatniej książki.");
    }
  });
  document.getElementById("font-up").addEventListener("click", () => {
    state.fontSize = Math.min(30, state.fontSize + 1);
    localStorage.setItem("beside.font", String(state.fontSize));
    showPage();
  });
  document.getElementById("font-down").addEventListener("click", () => {
    state.fontSize = Math.max(16, state.fontSize - 1);
    localStorage.setItem("beside.font", String(state.fontSize));
    showPage();
  });
  document.getElementById("prev-page").addEventListener("click", () => {
    if (state.page > 0) state.page -= 1;
    else if (state.chapter > 0) {
      state.chapter -= 1;
      state.page = 999;
    }
    showPage();
  });
  document.getElementById("next-page").addEventListener("click", () => {
    if (state.page < state.pages.length - 1) state.page += 1;
    else if (state.chapter < state.analysis.length - 1) {
      state.chapter += 1;
      state.page = 0;
    }
    showPage();
  });
  pageEl.addEventListener("mouseover", (event) => {
    const target = event.target.closest("[data-lemma]");
    if (target) showCloud(target);
  });
  pageEl.addEventListener("mouseout", (event) => {
    const target = event.target.closest("[data-lemma]");
    if (target && !target.contains(event.relatedTarget)) hideCloud();
  });
  pageEl.addEventListener("focusin", (event) => {
    const target = event.target.closest("[data-lemma]");
    if (target) showCloud(target);
  });
  pageEl.addEventListener("focusout", (event) => {
    const target = event.target.closest("[data-lemma]");
    if (target) hideCloud();
  });
  window.addEventListener("scroll", hideCloud, true);
}

async function boot() {
  state.hasLastBook = Boolean(await loadLastBook());
  markChoices();
  bind();
  const brand = document.getElementById("splash-brand");
  const logo = document.getElementById("splash-app");
  const credit = document.getElementById("splash-credit");
  let finished = false;
  const finish = () => {
    if (finished) return;
    finished = true;
    splash.classList.add("hidden");
    app.classList.remove("hidden");
  };
  splash.addEventListener("click", finish);
  window.addEventListener("keydown", finish);
  await new Promise((resolve) => setTimeout(resolve, 800));
  if (finished) return;
  brand.classList.add("hidden");
  credit.classList.add("hidden");
  logo.classList.remove("hidden");
  await new Promise((resolve) => setTimeout(resolve, 900));
  finish();
}

boot();
