// Project knowledge for pages (.avp), styles (.avs) and web scripts (.avw): small, tolerant, regex-level
// scanners and an index over many files. No VS Code API in here.
"use strict";

// Attributes of an app page that VS Code's HTML help does not offer yet, by element ("*": every element),
// each with the values it is written with.
const PAGE_ATTRIBUTES = {
  "*": { anchor: [], headingoffset: [], headingreset: [], writingsuggestions: ["true", "false"] },
  a: { interestfor: [] },
  area: { interestfor: [] },
  audio: { controlslist: [], loading: ["lazy", "eager"] },
  button: { command: ["show-modal", "close", "request-close", "show-popover", "hide-popover", "toggle-popover"], commandfor: [], interestfor: [] },
  dialog: { closedby: ["any", "closerequest", "none"] },
  input: { alpha: [], colorspace: ["limited-srgb", "display-p3"], incremental: [], results: [], switch: [], webkitdirectory: [] },
  link: { blocking: ["render"], fetchpriority: ["high", "low", "auto"], imagesizes: [], imagesrcset: [] },
  script: { blocking: ["render"], fetchpriority: ["high", "low", "auto"] },
  style: { blocking: ["render"] },
  template: { shadowrootmode: ["open", "closed"], shadowrootdelegatesfocus: [], shadowrootclonable: [], shadowrootserializable: [] },
  video: { controlslist: [], disablepictureinpicture: [], disableremoteplayback: [], loading: ["lazy", "eager"], playsinline: [] },
};

// Where an offset of a page is inside a start tag: `{ tag, attribute }` for the value of an attribute,
// `{ tag, written }` (the names already there) where a name may be written; null elsewhere.
function pageTagAt(text, offset) {
  const before = text.slice(0, offset).replace(/<!--[\s\S]*?(-->|$)/g, "").replace(/(<(script|style)\b[^>]*>)[\s\S]*?(<\/\2\s*>|$)/gi, "$1");
  const open = /<([a-zA-Z][\w-]*)((?:\s+[^\s"'=<>\/]+(?:\s*=\s*(?:"[^"]*"|'[^']*'|[^\s"'=<>`]+))?)*)(\s+[^\s"'=<>\/]*(?:\s*=\s*(?:"[^"]*|'[^']*)?)?)$/.exec(before);
  if (!open) return null;
  const tag = open[1].toLowerCase();
  const value = /([^\s"'=<>\/]+)\s*=\s*(?:"[^"]*|'[^']*)?$/.exec(open[3]);
  if (value) return { tag, attribute: value[1].toLowerCase() };
  return { tag, written: (open[2].match(/[^\s"'=]+(?=\s*=|\s|$)/g) || []).map((n) => n.toLowerCase()) };
}

const pageAttributes = (tag) => ({ ...PAGE_ATTRIBUTES["*"], ...PAGE_ATTRIBUTES[tag] });

const blank = (s) => s.replace(/[^\r\n]/g, " ");

function selectorTokens(str, base = 0) {
  const out = [];
  const t = String(str).replace(/\[[^\]]*\]/g, blank).replace(/(["'])(?:\\.|(?!\1).)*\1/g, blank);
  const re = /([.#])(-?[_a-zA-Z][\w-]*)/g;
  let m;
  while ((m = re.exec(t))) out.push({ kind: m[1] === "." ? "class" : "id", name: m[2], offset: base + m.index + 1, length: m[2].length });
  return out;
}

// Comments and string contents become spaces (offsets stay the same).
function maskCss(text) {
  let out = "";
  const n = text.length;
  for (let i = 0; i < n; ) {
    const c = text[i];
    if (c === "/" && text[i + 1] === "*") {
      let j = text.indexOf("*/", i + 2);
      j = j < 0 ? n : j + 2;
      out += blank(text.slice(i, j));
      i = j;
    } else if (c === '"' || c === "'") {
      let j = i + 1;
      while (j < n && text[j] !== c && text[j] !== "\n") j += text[j] === "\\" ? 2 : 1;
      j = Math.min(j, n);
      const closed = j < n && text[j] === c;
      out += c + blank(text.slice(i + 1, j)) + (closed ? c : "");
      i = closed ? j + 1 : j;
    } else {
      out += c;
      i++;
    }
  }
  return out;
}

const GROUP_AT = /^@(media|supports|layer|container|document|scope)\b/i;

// Walks the rules: calls onSelector(preludeStart, preludeText) for each selector list; with `stopAt` it
// returns whether a selector may be written at that offset.
function walkCss(masked, onSelector, stopAt) {
  const stack = [];
  let start = 0;
  const inSelectors = () => stack.length === 0 || stack[stack.length - 1] === "group";
  for (let i = 0; i <= masked.length; i++) {
    if (stopAt !== undefined && i === stopAt) return inSelectors();
    const c = masked[i];
    if (c === "{") {
      const prelude = masked.slice(start, i);
      if (inSelectors()) {
        const trimmed = prelude.trim();
        if (trimmed[0] === "@") stack.push(GROUP_AT.test(trimmed) ? "group" : "rule");
        else {
          if (onSelector) onSelector(start, prelude);
          stack.push("rule");
        }
      } else stack.push("rule");
      start = i + 1;
    } else if (c === "}") {
      stack.pop();
      start = i + 1;
    } else if (c === ";") start = i + 1;
  }
  return inSelectors();
}

function scanCss(text) {
  const out = [];
  try {
    walkCss(maskCss(String(text)), (start, prelude) => out.push(...selectorTokens(prelude, start)));
  } catch (e) {}
  return out;
}

function cssSelectorContext(text, offset) {
  try {
    return walkCss(maskCss(String(text)), null, offset);
  } catch (e) {
    return false;
  }
}

function maskHtml(text) {
  return text
    .replace(/<!--[\s\S]*?(-->|$)/g, blank)
    .replace(/(<(script|style)\b[^>]*>)([\s\S]*?)(<\/\2>)/gi, (m, a, _t, body, z) => a + blank(body) + z);
}

// Class and id attributes (one token per class name) and href/src values (`links`).
function scanHtml(text) {
  const tokens = [];
  const links = [];
  try {
    const t = maskHtml(String(text));
    const tagRe = /<[A-Za-z][\w:-]*((?:"[^"]*"|'[^']*'|[^>"'])*)>/g;
    let tag;
    while ((tag = tagRe.exec(t))) {
      const attrs = tag[1];
      const base = tag.index + tag[0].length - 1 - attrs.length;
      const attrRe = /([^\s=\/"'<>]+)\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s"'>]+))/g;
      let a;
      while ((a = attrRe.exec(attrs))) {
        const name = a[1].toLowerCase();
        const value = a[2] ?? a[3] ?? a[4];
        const quoted = a[4] === undefined;
        const vstart = base + a.index + a[0].length - value.length - (quoted ? 1 : 0);
        if (name === "class") {
          const re = /[^\s]+/g;
          let w;
          while ((w = re.exec(value))) tokens.push({ kind: "class", name: w[0], offset: vstart + w.index, length: w[0].length });
        } else if (name === "id") {
          const v = value.trim();
          if (v) tokens.push({ kind: "id", name: v, offset: vstart + value.indexOf(v), length: v.length });
        } else if (name === "href" || name === "src") {
          links.push({ attr: name, value, offset: vstart, length: value.length });
        }
      }
    }
  } catch (e) {}
  return { tokens, links };
}

const FIND_CALL = /\.(find|querySelector|querySelectorAll|closest)\s*\(\s*$/;

// Reads strings outside comments.
function scanAvw(text) {
  const uses = [];
  const words = new Set();
  const calls = []; // content ranges of the strings of find-calls
  try {
    const s = String(text);
    const n = s.length;
    let code = ""; // the code so far without comments (strings squashed), for the call check
    for (let i = 0; i < n; ) {
      const c = s[i];
      if (c === "/" && s[i + 1] === "/") {
        while (i < n && s[i] !== "\n") i++;
      } else if (c === "/" && s[i + 1] === "*") {
        const j = s.indexOf("*/", i + 2);
        i = j < 0 ? n : j + 2;
      } else if (c === '"' || c === "'" || c === "`") {
        let j = i + 1;
        while (j < n && s[j] !== c && (c === "`" || s[j] !== "\n")) j += s[j] === "\\" ? 2 : 1;
        j = Math.min(j, n);
        const content = s.slice(i + 1, j);
        const re = /[A-Za-z_][\w-]*/g;
        let w;
        while ((w = re.exec(content))) words.add(w[0]);
        if (FIND_CALL.test(code.slice(-80))) {
          uses.push(...selectorTokens(content, i + 1));
          calls.push({ start: i + 1, end: j });
        }
        code += c + "_" + c;
        i = j + 1;
      } else {
        code += c;
        i++;
      }
    }
  } catch (e) {}
  return { uses, words, calls };
}


const kindOf = (key) => {
  const m = /\.(avp|avs|avw)$/i.exec(key);
  return m ? m[1].toLowerCase() : null;
};

class WebIndex {
  constructor() {
    this.files = new Map(); // key -> { kind, version, text, tokens, links, words, calls, starts }
  }
  // Re-reads a file only when its version changed.
  set(key, text, version) {
    const kind = kindOf(key);
    if (!kind) return;
    const old = this.files.get(key);
    if (old && old.version === version) return;
    const e = { kind, version, text, tokens: [], links: [], words: new Set(), calls: [], starts: null };
    if (kind === "avs") e.tokens = scanCss(text);
    else if (kind === "avp") Object.assign(e, scanHtml(text));
    else {
      const r = scanAvw(text);
      e.tokens = r.uses;
      e.words = r.words;
      e.calls = r.calls;
    }
    this.files.set(key, e);
  }
  delete(key) {
    this.files.delete(key);
  }
  get(key) {
    return this.files.get(key);
  }
  keys(kind) {
    return [...this.files].filter(([, e]) => e.kind === kind).map(([k]) => k);
  }
  // Sorted names of one kind ("class" | "id") used in files of `fileKind` ("avs" | "avp" | "avw").
  names(selKind, fileKind) {
    const set = new Set();
    for (const e of this.files.values()) if (e.kind === fileKind) for (const t of e.tokens) if (t.kind === selKind) set.add(t.name);
    return [...set].sort();
  }
  // Where the tokens named `name` are, in files of `fileKind`: [{ key, offset, length }].
  find(selKind, name, fileKind) {
    const out = [];
    for (const [key, e] of this.files)
      if (e.kind === fileKind) for (const t of e.tokens) if (t.kind === selKind && t.name === name) out.push({ key, offset: t.offset, length: t.length });
    return out;
  }
  // Used by a page, or by a script (a find-call, or the word in any string)?
  isUsed(selKind, name) {
    for (const e of this.files.values()) {
      if (e.kind === "avp" || e.kind === "avw") {
        if (e.tokens.some((t) => t.kind === selKind && t.name === name)) return true;
        if (e.kind === "avw" && e.words.has(name)) return true;
      }
    }
    return false;
  }
  hasUsers() {
    for (const e of this.files.values()) if (e.kind !== "avs") return true;
    return false;
  }
  // { line, character } of an offset in a file.
  position(key, offset) {
    const e = this.files.get(key);
    if (!e) return { line: 0, character: 0 };
    if (!e.starts) {
      e.starts = [0];
      for (let i = 0; i < e.text.length; i++) if (e.text[i] === "\n") e.starts.push(i + 1);
    }
    let lo = 0;
    let hi = e.starts.length - 1;
    while (lo < hi) {
      const mid = (lo + hi + 1) >> 1;
      if (e.starts[mid] <= offset) lo = mid;
      else hi = mid - 1;
    }
    return { line: lo, character: offset - e.starts[lo] };
  }
}

// The token of `list` that the offset touches (inside the name, or on the "." / "#" before it).
function tokenAt(list, offset) {
  return list.find((t) => offset >= t.offset - 1 && offset <= t.offset + t.length);
}

module.exports = { selectorTokens, maskCss, scanCss, cssSelectorContext, scanHtml, scanAvw, WebIndex, tokenAt, kindOf, PAGE_ATTRIBUTES, pageTagAt, pageAttributes };
