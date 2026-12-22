const EOCD = 0x06054b50;
const CENTRAL = 0x02014b50;
const LOCAL = 0x04034b50;

function u16(view, offset) {
  return view.getUint16(offset, true);
}
function u32(view, offset) {
  return view.getUint32(offset, true);
}

function findEocd(view) {
  const start = Math.max(0, view.byteLength - 22 - 65535);
  for (let i = view.byteLength - 22; i >= start; i -= 1) {
    if (u32(view, i) === EOCD) return i;
  }
  throw new Error("To nie wygląda na plik EPUB.");
}

async function inflate(bytes, method) {
  if (method === 0) return bytes;
  if (method !== 8) throw new Error("Nieobsługiwana kompresja EPUB.");
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream("deflate-raw"));
  return new Uint8Array(await new Response(stream).arrayBuffer());
}

export async function readZip(buffer) {
  const view = new DataView(buffer);
  const bytes = new Uint8Array(buffer);
  const eocd = findEocd(view);
  const count = u16(view, eocd + 10);
  let offset = u32(view, eocd + 16);
  const files = new Map();
  const decoder = new TextDecoder();

  for (let i = 0; i < count; i += 1) {
    if (u32(view, offset) !== CENTRAL) throw new Error("Uszkodzony EPUB.");
    const method = u16(view, offset + 10);
    const compressed = u32(view, offset + 20);
    const nameLen = u16(view, offset + 28);
    const extraLen = u16(view, offset + 30);
    const commentLen = u16(view, offset + 32);
    const localOffset = u32(view, offset + 42);
    const name = decoder.decode(bytes.subarray(offset + 46, offset + 46 + nameLen));
    if (u32(view, localOffset) !== LOCAL) throw new Error("Uszkodzony EPUB.");
    const localName = u16(view, localOffset + 26);
    const localExtra = u16(view, localOffset + 28);
    const dataStart = localOffset + 30 + localName + localExtra;
    const payload = bytes.subarray(dataStart, dataStart + compressed);
    files.set(name, await inflate(payload, method));
    offset += 46 + nameLen + extraLen + commentLen;
  }
  return files;
}

function textOf(bytes) {
  return new TextDecoder("utf-8").decode(bytes);
}

function resolvePath(base, href) {
  const parts = `${base}/${href}`.split("/");
  const out = [];
  for (const part of parts) {
    if (!part || part === ".") continue;
    if (part === "..") out.pop();
    else out.push(part);
  }
  return out.join("/");
}

function chapterBlocks(html) {
  const doc = new DOMParser().parseFromString(html, "application/xhtml+xml");
  const root = doc.querySelector("body") || doc.documentElement;
  const blocks = [];
  const walker = doc.createTreeWalker(root, NodeFilter.SHOW_ELEMENT);
  const seen = new Set();
  let node = root;
  while (node) {
    const tag = node.tagName.toUpperCase();
    if (/^(H1|H2|H3|P|LI|BLOCKQUOTE)$/.test(tag) && !seen.has(node)) {
      const text = node.textContent.replace(/\s+/g, " ").trim();
      if (text) {
        blocks.push({ type: tag === "P" || tag === "LI" ? "p" : "h", text });
        seen.add(node);
      }
    }
    node = walker.nextNode();
  }
  if (!blocks.length) {
    const text = root.textContent.replace(/\s+/g, " ").trim();
    if (text) blocks.push({ type: "p", text });
  }
  return blocks;
}

export async function parseEpub(buffer) {
  const files = await readZip(buffer);
  const container = files.get("META-INF/container.xml");
  if (!container) throw new Error("Brak pliku container.xml.");
  const containerDoc = new DOMParser().parseFromString(textOf(container), "application/xml");
  const opfPath = containerDoc.querySelector("rootfile")?.getAttribute("full-path");
  if (!opfPath || !files.has(opfPath)) throw new Error("Nie znaleziono zawartości książki.");
  const opf = new DOMParser().parseFromString(textOf(files.get(opfPath)), "application/xml");
  const opfDir = opfPath.includes("/") ? opfPath.slice(0, opfPath.lastIndexOf("/")) : "";
  const title =
    opf.querySelector("title")?.textContent?.trim() ||
    opf.getElementsByTagName("dc:title")[0]?.textContent?.trim() ||
    "Bez tytułu";
  const manifest = new Map();
  for (const item of opf.querySelectorAll("manifest item")) {
    manifest.set(item.getAttribute("id"), item.getAttribute("href"));
  }
  const chapters = [];
  for (const item of opf.querySelectorAll("spine itemref")) {
    const href = manifest.get(item.getAttribute("idref"));
    if (!href) continue;
    const path = resolvePath(opfDir, href);
    const data = files.get(path);
    if (!data) continue;
    const blocks = chapterBlocks(textOf(data));
    if (!blocks.length) continue;
    const heading = blocks.find((block) => block.type === "h")?.text || `Dział ${chapters.length + 1}`;
    chapters.push({ title: heading, blocks });
  }
  if (!chapters.length) throw new Error("Książka nie zawiera tekstu do czytania.");
  return { title, chapters };
}

export async function sha256(buffer) {
  const hash = await crypto.subtle.digest("SHA-256", buffer);
  return [...new Uint8Array(hash)].map((b) => b.toString(16).padStart(2, "0")).join("");
}
