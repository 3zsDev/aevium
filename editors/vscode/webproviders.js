// What the extension knows about a project's pages, styles and web scripts, on top of VS Code's own HTML and
// CSS help.
const vscode = require("vscode");
const fs = require("fs");
const path = require("path");
const { WebIndex, tokenAt, cssSelectorContext, kindOf, pageTagAt, pageAttributes } = require("./webindex");

const index = new WebIndex();
const dirty = new Set(); // fsPaths changed on disk since they were read
let loaded = null; // promise of the first full read
const EXCLUDE = "**/{node_modules,target,.git,dist}/**";
const IMAGE = /\.(png|jpe?g|gif|svg|webp|ico|avif|bmp)$/i;
const FIND_ARG = /\.(?:find|querySelector|querySelectorAll|closest)\s*\(\s*(["'])[^"']*$/;

const keyOf = (uri) => uri.fsPath;
const openDoc = (key) => vscode.workspace.textDocuments.find((d) => d.uri.scheme === "file" && d.uri.fsPath === key);

async function readDisk(key) {
  try {
    const st = fs.statSync(key);
    index.set(key, fs.readFileSync(key, "utf8"), "d" + st.mtimeMs + ":" + st.size);
  } catch (e) {
    index.delete(key);
  }
}

// Brings the index up to date: first run reads every project file; later runs only the files that changed on
// disk, plus the open editors (by document version).
async function ensure() {
  if (!loaded) {
    loaded = (async () => {
      const uris = await vscode.workspace.findFiles("**/*.{avp,avs,avw}", EXCLUDE, 5000);
      for (const u of uris) await readDisk(keyOf(u));
    })().catch(() => {});
  }
  await loaded;
  for (const key of [...dirty]) {
    dirty.delete(key);
    if (!openDoc(key)) await readDisk(key);
  }
  for (const d of vscode.workspace.textDocuments) {
    if (d.uri.scheme === "file" && kindOf(d.fileName)) index.set(keyOf(d.uri), d.getText(), "v" + d.version);
  }
}

const range = (key, offset, length) => {
  const a = index.position(key, offset);
  const b = index.position(key, offset + length);
  return new vscode.Range(a.line, a.character, b.line, b.character);
};
const location = (hit) => new vscode.Location(vscode.Uri.file(hit.key), range(hit.key, hit.offset, hit.length));

function workspaceRoot(doc) {
  const f = vscode.workspace.getWorkspaceFolder(doc.uri);
  return f ? f.uri.fsPath : path.dirname(doc.fileName);
}

function resolveLink(doc, value) {
  const clean = value.split(/[?#]/)[0];
  if (!clean || /^[a-z][a-z0-9+.-]*:/i.test(clean) || clean.startsWith("//")) return null;
  const target = clean.startsWith("/") ? path.join(workspaceRoot(doc), clean) : path.resolve(path.dirname(doc.fileName), clean);
  return fs.existsSync(target) ? target : null;
}

const SEL_ITEM = (kind, name) => {
  const item = new vscode.CompletionItem((kind === "class" ? "." : "#") + name, vscode.CompletionItemKind.Value);
  return item;
};

function attributeItems(doc, pos) {
  const at = pageTagAt(doc.getText(), doc.offsetAt(pos));
  if (!at) return undefined;
  const known = pageAttributes(at.tag);
  const word = doc.getWordRangeAtPosition(pos, /[\w-]+/);
  if (at.attribute) {
    return (known[at.attribute] || []).map((v) => {
      const item = new vscode.CompletionItem(v, vscode.CompletionItemKind.Value);
      if (word) item.range = word;
      return item;
    });
  }
  return Object.keys(known)
    .filter((n) => !at.written.includes(n))
    .map((n) => {
      const item = new vscode.CompletionItem(n, vscode.CompletionItemKind.Property);
      if (word) item.range = word;
      return item;
    });
}

const pageCompletion = {
  async provideCompletionItems(doc, pos) {
    try {
      await ensure();
      const before = doc.lineAt(pos.line).text.slice(0, pos.character);
      const m = /(?:^|[\s<"'])(class|id|href|src)\s*=\s*(["'])([^"']*)$/i.exec(before);
      if (!m) return attributeItems(doc, pos);
      const attr = m[1].toLowerCase();
      const value = m[3];
      if (attr === "class" || attr === "id") {
        const word = attr === "class" ? value.split(/\s+/).pop() : value;
        const r = new vscode.Range(pos.line, pos.character - word.length, pos.line, pos.character);
        return index.names(attr, "avs").map((n) => {
          const item = new vscode.CompletionItem(n, vscode.CompletionItemKind.Value);
          item.range = r;
          item.detail = "from a .avs file of the project";
          return item;
        });
      }
      // Href / src: the project's styles, scripts, pages and images, relative to this page.
      const dir = path.dirname(doc.fileName);
      const files = await vscode.workspace.findFiles("**/*.{avs,avw,avp,png,jpg,jpeg,gif,svg,webp,ico,avif,bmp}", EXCLUDE, 2000);
      const r = new vscode.Range(pos.line, pos.character - value.length, pos.line, pos.character);
      return files
        .filter((u) => u.fsPath !== doc.fileName)
        .filter((u) => (attr === "src" ? /\.(avw|js)$|/.test("") && (/\.avw$/i.test(u.fsPath) || IMAGE.test(u.fsPath)) : true))
        .map((u) => {
          const rel = path.relative(dir, u.fsPath).split(path.sep).join("/");
          const item = new vscode.CompletionItem(rel, vscode.CompletionItemKind.File);
          item.range = r;
          return item;
        });
    } catch (e) {
      return undefined;
    }
  },
};

const pageDefinition = {
  async provideDefinition(doc, pos) {
    try {
      await ensure();
      const key = keyOf(doc.uri);
      const e = index.get(key);
      if (!e) return undefined;
      const off = doc.offsetAt(pos);
      const link = e.links.find((l) => off >= l.offset && off <= l.offset + l.length);
      if (link) {
        const target = resolveLink(doc, link.value);
        return target ? new vscode.Location(vscode.Uri.file(target), new vscode.Position(0, 0)) : undefined;
      }
      const t = e.tokens.find((x) => off >= x.offset && off <= x.offset + x.length);
      if (!t) return undefined;
      const hits = index.find(t.kind, t.name, "avs");
      return hits.length ? hits.map(location) : undefined;
    } catch (e) {
      return undefined;
    }
  },
};

const styleCompletion = {
  async provideCompletionItems(doc, pos) {
    try {
      await ensure();
      const before = doc.lineAt(pos.line).text.slice(0, pos.character);
      const m = /([.#])([\w-]*)$/.exec(before);
      if (!m || !cssSelectorContext(doc.getText(), doc.offsetAt(pos) - m[0].length)) return undefined;
      const kind = m[1] === "." ? "class" : "id";
      const r = new vscode.Range(pos.line, pos.character - m[2].length, pos.line, pos.character);
      return index.names(kind, "avp").map((n) => {
        const item = new vscode.CompletionItem(n, vscode.CompletionItemKind.Value);
        item.range = r;
        item.detail = "used in a page of the project";
        return item;
      });
    } catch (e) {
      return undefined;
    }
  },
};

let hints;
const hintTimers = new Map();
async function refreshHints(doc) {
  try {
    if (!hints || !/\.avs$/i.test(doc.fileName) || doc.uri.scheme !== "file") return;
    await ensure();
    const key = keyOf(doc.uri);
    const e = index.get(key);
    if (!e || !index.hasUsers()) return hints.delete(doc.uri);
    const out = [];
    for (const t of e.tokens) {
      if (index.isUsed(t.kind, t.name)) continue;
      const d = new vscode.Diagnostic(range(key, t.offset - 1, t.length + 1), `No page or script of this project uses the ${t.kind} "${t.name}".`, vscode.DiagnosticSeverity.Information);
      d.source = "aevium";
      d.code = "unused-selector";
      out.push(d);
    }
    hints.set(doc.uri, out);
  } catch (e) {}
}
const scheduleHints = (doc) => {
  clearTimeout(hintTimers.get(doc.uri.toString()));
  hintTimers.set(doc.uri.toString(), setTimeout(() => refreshHints(doc), 400));
};

const scriptCompletion = {
  async provideCompletionItems(doc, pos) {
    try {
      const before = doc.lineAt(pos.line).text.slice(0, pos.character);
      if (!FIND_ARG.test(before)) return undefined;
      await ensure();
      const word = /[.#][\w-]*$/.exec(before);
      const r = new vscode.Range(pos.line, pos.character - (word ? word[0].length : 0), pos.line, pos.character);
      const items = [];
      for (const [kind, ch] of [["id", "#"], ["class", "."]]) {
        if (word && word[0][0] !== ch) continue;
        for (const n of index.names(kind, "avp")) {
          const item = SEL_ITEM(kind, n);
          item.range = r;
          item.insertText = ch + n;
          item.filterText = ch + n;
          item.detail = "used in a page of the project";
          items.push(item);
        }
      }
      return items;
    } catch (e) {
      return undefined;
    }
  },
};

const scriptDefinition = {
  async provideDefinition(doc, pos) {
    try {
      await ensure();
      const e = index.get(keyOf(doc.uri));
      const t = e && tokenAt(e.tokens, doc.offsetAt(pos));
      if (!t) return undefined;
      const hits = index.find(t.kind, t.name, "avp");
      return hits.length ? hits.map(location) : undefined;
    } catch (e) {
      return undefined;
    }
  },
};

function activate(context) {
  hints = vscode.languages.createDiagnosticCollection("aevium-web-hints");
  const avp = [{ pattern: "**/*.avp" }];
  const avs = [{ pattern: "**/*.avs" }];
  const avw = [{ pattern: "**/*.avw" }];
  const watcher = vscode.workspace.createFileSystemWatcher("**/*.{avp,avs,avw}");
  const onDisk = (u) => {
    dirty.add(keyOf(u));
    for (const d of vscode.workspace.textDocuments) if (/\.avs$/i.test(d.fileName)) scheduleHints(d);
  };
  watcher.onDidChange(onDisk);
  watcher.onDidCreate(onDisk);
  watcher.onDidDelete((u) => {
    index.delete(keyOf(u));
    onDisk(u);
  });
  const touched = (d) => {
    if (!kindOf(d.fileName)) return;
    if (/\.avs$/i.test(d.fileName)) scheduleHints(d);
    else for (const o of vscode.workspace.textDocuments) if (/\.avs$/i.test(o.fileName)) scheduleHints(o);
  };
  context.subscriptions.push(
    hints,
    watcher,
    { dispose: () => hintTimers.forEach(clearTimeout) },
    vscode.languages.registerCompletionItemProvider(avp, pageCompletion, '"', "'", " ", "/"),
    vscode.languages.registerDefinitionProvider(avp, pageDefinition),
    vscode.languages.registerCompletionItemProvider(avs, styleCompletion, ".", "#"),
    vscode.languages.registerCompletionItemProvider(avw, scriptCompletion, ".", "#", '"', "'"),
    vscode.languages.registerDefinitionProvider(avw, scriptDefinition),
    vscode.workspace.onDidOpenTextDocument(touched),
    vscode.workspace.onDidChangeTextDocument((e) => touched(e.document)),
    vscode.workspace.onDidCloseTextDocument((d) => hints.delete(d.uri))
  );
  vscode.workspace.textDocuments.forEach(touched);
}

module.exports = { activate };
