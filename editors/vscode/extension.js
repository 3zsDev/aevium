// Aevium VS Code extension.
const vscode = require("vscode");
const { spawn } = require("child_process");
const fs = require("fs");
const path = require("path");
const features = require("./features");
const project = require("./project");
const debuggerSupport = require("./debugger");
const webProviders = require("./webproviders");
const { createClient } = require("./lspclient");
const trust = require("./trust");

let collection;
const analyses = new Map(); // uri -> last successful analysis
const timers = new Map();
const hintsChanged = new vscode.EventEmitter();
const tokensChanged = new vscode.EventEmitter();

// Must match the token types/modifiers emitted by `av analyze` (compiler/ide.av).
const legend = new vscode.SemanticTokensLegend(
  ["namespace", "type", "class", "enum", "interface", "typeParameter", "parameter", "variable", "property", "enumMember", "function", "method"],
  ["declaration", "readonly", "defaultLibrary", "static", "annotation"]
);
let warnedMissing = false;
let lsp; // the client of `av lsp`

// Aevium code: `.av` files and web scripts (`.avw`, the same language with the browser in scope).
const CODE_LANGS = ["aevium", "aevium-web"];
const selector = (langs) => langs.map((language) => ({ language, scheme: "file" }));
// Pages (`.avp`) and styles (`.avs`) are HTML and CSS files: VS Code's own HTML and CSS support edits them,
// and `av analyze` adds the diagnostics of the build.
const WEB_SELECTOR = [
  { language: "html", scheme: "file", pattern: "**/*.avp" },
  { language: "css", scheme: "file", pattern: "**/*.avs" },
];
const isWebFile = (doc) => /\.av[ps]$/i.test(doc.fileName) && (doc.languageId === "html" || doc.languageId === "css");
const isChecked = (doc) => CODE_LANGS.includes(doc.languageId) || isWebFile(doc);

function warnMissing() {
  if (warnedMissing) return;
  warnedMissing = true;
  if (!trust.trusted(vscode)) {
    vscode.window.showWarningMessage("Aevium: no `av` on the PATH or in your user setting \"aevium.compilerPath\" (this workspace is not trusted, so its own `av` and settings are not used).");
    return;
  }
  vscode.window.showWarningMessage(`Aevium: could not find the compiler \`${compiler()}\`. Build it with \`sh bootstrap/build.sh\` (Windows: \`bootstrap\\build.ps1\`) or set "aevium.compilerPath".`);
}

// The `aevium.compilerPath` setting wins; otherwise use an `av` built in an open workspace (bin/av), and
// finally `av` from the PATH.
function compiler() {
  return trust.chooseCompiler(vscode);
}

// Running, testing and debugging start the folder's own program: only in a trusted workspace.
function needTrust() {
  if (trust.trusted(vscode)) return false;
  vscode.window
    .showInformationMessage("Aevium: running, testing and debugging need a trusted workspace (this folder's code would run).", "Manage Workspace Trust")
    .then((pick) => pick && vscode.commands.executeCommand("workbench.trust.manage"));
  return true;
}

function toRange(r) {
  return new vscode.Range(r[0], r[1], r[2], Math.max(r[3], r[2] === r[0] ? r[1] + 1 : r[3]));
}

// `av analyze` of a program like the compiler takes more than a GB: at most this many at once, and of one
// document only the newest text.
const MAX_ANALYSES = 2;
// A file that imports hundreds of others takes a minute on a slow computer.
const ANALYSIS_LIMIT = 5 * 60 * 1000;
// The status bar says what is being checked when it takes longer than this.
const SHOW_AFTER = 1000;
let running = 0;
const waiting = []; // functions that start the next one
const children = new Map(); // uri -> the `av analyze` of the document

// From the language server, which checks again only what an edit changed; from `av analyze` when the server
// does not offer it or fails.
async function runAnalyze(doc) {
  const name = path.basename(doc.fileName);
  const work = fromServer(doc);
  showWhile(`Aevium: checking ${name}`, work);
  return (await work) || (doc.isClosed ? null : runAlone(doc));
}

async function fromServer(doc) {
  try {
    if (!(await lsp.offers("analysis")) || doc.isClosed) return null;
    return await lsp.request(doc, "aevium/analysis", {}, ANALYSIS_LIMIT);
  } catch {
    return null;
  }
}

async function runAlone(doc) {
  const key = doc.uri.toString();
  const version = doc.version;
  const before = children.get(key);
  if (before) before.kill();
  if (running >= MAX_ANALYSES) await new Promise((go) => waiting.push(go));
  running++;
  try {
    // Changed or closed while it waited: a newer call is on its way, or none is needed
    if (doc.isClosed || doc.version !== version) return null;
    return await startAnalyze(doc, key);
  } finally {
    running--;
    const go = waiting.shift();
    if (go) go();
  }
}

// Shows `text` with a spinner in the status bar until `work` settles.
function showWhile(text, work) {
  const timer = setTimeout(() => {
    vscode.window.withProgress({ location: vscode.ProgressLocation.Window, title: text }, () => work);
  }, SHOW_AFTER);
  work.then(() => clearTimeout(timer));
}

function startAnalyze(doc, key) {
  const name = path.basename(doc.fileName);
  const work = new Promise((resolve) => {
    let out = "";
    let errors = "";
    let child;
    let stopped = false; // the time limit ended it
    const exe = compiler();
    if (!exe) {
      warnMissing();
      return resolve(null);
    }
    try {
      child = spawn(exe, ["analyze", doc.fileName, "--stdin"], { windowsHide: true });
    } catch {
      return resolve(null);
    }
    children.set(key, child);
    const kill = child.kill.bind(child);
    let replaced = false; // a newer text of the document ended it
    child.kill = (...a) => ((replaced = true), kill(...a));
    const timer = setTimeout(() => ((stopped = true), kill()), ANALYSIS_LIMIT);
    child.on("error", (e) => {
      clearTimeout(timer);
      if (e.code === "ENOENT") warnMissing();
      resolve(null);
    });
    child.stdout.setEncoding("utf8");
    child.stdout.on("data", (d) => (out += d));
    child.stderr.on("data", (d) => (errors = (errors + d).slice(-2000)));
    child.on("close", () => {
      clearTimeout(timer);
      if (children.get(key) === child) children.delete(key);
      let result = null;
      try {
        result = JSON.parse(out.trim().split("\n").pop() || "null");
      } catch {}
      if (!result && !replaced) {
        const why = stopped ? `it took longer than ${ANALYSIS_LIMIT / 60000} minutes` : errors.trim().split("\n")[0] || "av ended without a result";
        vscode.window.setStatusBarMessage(`$(warning) Aevium: ${name} could not be checked: ${why}`, 15000);
      }
      resolve(result);
    });
    child.stdin.on("error", () => {});
    child.stdin.end(doc.getText());
  });
  showWhile(`Aevium: checking ${name}`, work);
  return work;
}

// The codes of `aevium.hideProblems`: the user's and the folder's together. W0019 (a forced `fs.removeAll`) counts
// only from the user, so that a project cannot hide it.
function hiddenCodes(doc) {
  const s = vscode.workspace.getConfiguration("aevium", doc.uri).inspect("hideProblems") || {};
  const list = (v) => (Array.isArray(v) ? v.map(String) : []);
  return new Set([...list(s.globalValue), ...[...list(s.workspaceValue), ...list(s.workspaceFolderValue)].filter((c) => c !== "W0019")]);
}

async function analyze(doc) {
  if (!isChecked(doc) || doc.uri.scheme !== "file") return;
  const version = doc.version;
  const result = await runAnalyze(doc);
  if (!result || doc.version !== version) return; // stale or failed: keep the previous results
  const codes = hiddenCodes(doc);
  const all = result.diagnostics || [];
  result.diagnostics = all.filter((d) => !d.ignored && !codes.has(d.code));
  result.hidden = all.filter((d) => d.ignored || codes.has(d.code)).map((d) => d.code);
  // The text these results describe, line by line: while you type, older results are only used on lines that
  // have not changed since.
  result.lines = doc.getText().split(/\r?\n/);
  analyses.set(doc.uri.toString(), result);
  // Diagnostics, grouped by file (errors can point into imported files).
  const byFile = new Map([[doc.uri.fsPath.toLowerCase(), { uri: doc.uri, list: [] }]]);
  for (const d of result.diagnostics || []) {
    const key = (d.file || doc.uri.fsPath).toLowerCase();
    if (!byFile.has(key)) byFile.set(key, { uri: vscode.Uri.file(d.file), list: [] });
    const sev = d.severity === "error" ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning;
    const diag = new vscode.Diagnostic(toRange(d.range), d.message, sev);
    diag.code = d.code;
    diag.source = "aevium";
    diag.relatedInformation = (d.related || []).map(
      (r) => new vscode.DiagnosticRelatedInformation(new vscode.Location(vscode.Uri.file(r.file), toRange(r.range)), r.message)
    );
    byFile.get(key).list.push(diag);
  }
  for (const { uri, list } of byFile.values()) collection.set(uri, list);
  hintsChanged.fire();
  tokensChanged.fire();
}

function schedule(doc) {
  if (!isChecked(doc)) return;
  const key = doc.uri.toString();
  clearTimeout(timers.get(key));
  timers.set(key, setTimeout(() => analyze(doc), 300));
}

function contains(range, pos) {
  const r = toRange(range);
  return r.contains(pos);
}

// Class and id names (and the script a page names) in pages, styles and web scripts have no analysis of their
// own: `av lsp` answers them (compiler/ide_web.av).
async function webHover(doc, pos) {
  try {
    const r = await lsp.request(doc, "textDocument/hover", { position: { line: pos.line, character: pos.character } });
    if (!r || !r.contents) return null;
    const range = r.range && new vscode.Range(r.range.start.line, r.range.start.character, r.range.end.line, r.range.end.character);
    return { md: r.contents.value, range };
  } catch {
    return null;
  }
}

const hoverProvider = {
  async provideHover(doc, pos) {
    const a = analyses.get(doc.uri.toString());
    if (!a) return null;
    const parts = [];
    let range;
    // Errors and warnings at this position: explain what, why and how to fix.
    for (const d of a.diagnostics || []) {
      if ((d.file || "").toLowerCase() !== doc.uri.fsPath.toLowerCase() || !contains(d.range, pos)) continue;
      const icon = d.severity === "error" ? "$(error)" : "$(warning)";
      let md = `${icon} **${d.severity} ${d.code}: ${d.title || d.headline}**\n\n${escapeMd(d.message)}\n\n`;
      if (d.explanation) md += `---\n\n${d.explanation}\n\n`;
      md += `[More details](command:aevium.explain?${encodeURIComponent(JSON.stringify([d.code]))})`;
      parts.push(md);
    }
    // The innermost hover range that contains the cursor.
    let best = null;
    for (const h of a.hovers || []) {
      if (!contains(h.range, pos)) continue;
      const size = (h.range[2] - h.range[0]) * 10000 + (h.range[3] - h.range[1]);
      if (!best || size < best.size) best = { h, size };
    }
    if (best) {
      parts.push(best.h.markdown);
      range = toRange(best.h.range);
    }
    if (!best && (isWebFile(doc) || doc.languageId === "aevium-web")) {
      const w = await webHover(doc, pos);
      if (w) {
        parts.push(w.md);
        range = w.range;
      }
    }
    if (!parts.length) return null;
    const md = new vscode.MarkdownString(parts.join("\n\n---\n\n"), true);
    md.isTrusted = { enabledCommands: ["aevium.explain"] };
    md.supportThemeIcons = true;
    return new vscode.Hover(md, range);
  },
};

function escapeMd(s) {
  return s.replace(/[\\`*_{}[\]<>#|]/g, (c) => "\\" + c).replace(/\n/g, "  \n");
}

const inlayProvider = {
  onDidChangeInlayHints: hintsChanged.event,
  provideInlayHints(doc, range) {
    const cfg = vscode.workspace.getConfiguration("aevium.inlayHints");
    const a = analyses.get(doc.uri.toString());
    if (!a) return [];
    const out = [];
    for (const h of a.hints || []) {
      if (h.kind === "type" && !cfg.get("types", true)) continue;
      if (h.kind === "parameter") {
        // "all": every argument; "literals": only literal values in calls with several parameters.
        let mode = cfg.get("parameterNames", "all");
        if (mode === true) mode = "all";
        if (mode === false || mode === "none") continue;
        if (mode === "literals" && (h.literal === false || h.single === true)) continue;
      }
      const pos = new vscode.Position(h.line, h.col);
      if (!range.contains(pos)) continue;
      if (h.kind === "blockEnd") {
        // ` // function loadUsers` after the `}` of a long block (`lines`: how long it is)
        if (!cfg.get("blockEnds", true) || h.lines < cfg.get("blockEndsMinLines", 20)) continue;
        out.push(new vscode.InlayHint(pos, h.label));
        continue;
      }
      if (h.kind === "value") {
        // ` = 65_536` after `const LIMIT = 64 * KB`, ` = 1` after an enum member
        if (cfg.get("constantValues", true)) out.push(new vscode.InlayHint(pos, h.label));
        continue;
      }
      if (h.kind === "chain") {
        // The other way to write a comparison, in grey; a click on it rewrites the code to that form.
        if (!cfg.get("chainedComparisons", true)) continue;
        if (!a.lines || a.lines[h.line] !== doc.lineAt(h.line).text) continue;
        const edit = new vscode.TextEdit(toRange(h.range), h.text);
        const part = new vscode.InlayHintLabelPart(h.label);
        part.tooltip = h.toChain ? "Click to write it as a chained comparison" : "Click to write it as two comparisons";
        part.command = { command: "aevium.swapComparison", title: part.tooltip, arguments: [doc.uri, h.range, h.text] };
        const hint = new vscode.InlayHint(pos, [part]);
        hint.textEdits = [edit];
        out.push(hint);
        continue;
      }
      if (h.kind === "digits") {
        // The `_` of `10_000` shown inside `10000`: grey text with no padding, so the digits stay together.
        if (!cfg.get("numberSeparators", true)) continue;
        out.push(new vscode.InlayHint(pos, h.label));
        continue;
      }
      const hint = new vscode.InlayHint(pos, h.label, h.kind === "type" ? vscode.InlayHintKind.Type : vscode.InlayHintKind.Parameter);
      if (h.kind === "parameter") hint.paddingRight = true;
      out.push(hint);
    }
    return out;
  },
};

// Colors every use of a name by what it is: parameters, constants (`const`), variables, functions, methods,
// types, enum variants, fields and modules.
const semanticProvider = {
  onDidChangeSemanticTokens: tokensChanged.event,
  provideDocumentSemanticTokens(doc) {
    const builder = new vscode.SemanticTokensBuilder(legend);
    const a = analyses.get(doc.uri.toString());
    // A token is only right where the line still reads as it did when it was worked out.
    const lines = (a && a.lines) || [];
    for (const [line, col, len, type, mods] of (a && a.tokens) || []) {
      if (line < doc.lineCount && lines[line] === doc.lineAt(line).text) builder.push(line, col, len, type, mods);
    }
    return builder.build();
  },
};

// `av complete <file> --stdin --at line:col` returns [{label, kind, detail, doc}].
const KINDS = {
  method: "Method", function: "Function", field: "Field", variable: "Variable", parameter: "Variable", constant: "Constant",
  class: "Class", enum: "Enum", enumMember: "EnumMember", interface: "Interface", module: "Module", keyword: "Keyword",
};
const completionProvider = {
  provideCompletionItems(doc, pos) {
    return new Promise((resolve) => {
      let out = "";
      let child;
      const exe = compiler();
      if (!exe) return resolve([]);
      try {
        child = spawn(exe, ["complete", doc.fileName, "--stdin", "--at", `${pos.line}:${pos.character}`], { windowsHide: true });
      } catch {
        return resolve([]);
      }
      const timer = setTimeout(() => child.kill(), 5000);
      child.on("error", () => {
        clearTimeout(timer);
        resolve([]);
      });
      child.stdout.setEncoding("utf8");
      child.stdout.on("data", (d) => (out += d));
      child.on("close", () => {
        clearTimeout(timer);
        try {
          resolve(
            JSON.parse(out).map((it, i) => {
              const item = new vscode.CompletionItem(it.label, vscode.CompletionItemKind[KINDS[it.kind] || "Text"]);
              if (it.detail) item.detail = it.detail;
              if (it.doc) item.documentation = new vscode.MarkdownString(it.doc);
              item.sortText = String(i).padStart(4, "0");
              return item;
            })
          );
        } catch {
          resolve([]);
        }
      });
      child.stdin.on("error", () => {});
      child.stdin.end(doc.getText());
    });
  },
};

const definitionProvider = {
  provideDefinition(doc, pos) {
    const a = analyses.get(doc.uri.toString());
    if (!a) return null;
    const d = (a.defs || []).find((x) => contains(x.range, pos));
    if (!d) return null;
    return new vscode.Location(vscode.Uri.file(d.target.file), toRange(d.target.range));
  },
};

function runIn(target, verb = "run") {
  const ed = vscode.window.activeTextEditor;
  if (!ed || ed.document.languageId !== "aevium") return;
  if (needTrust()) return;
  ed.document.save().then(() => {
    const term = vscode.window.terminals.find((t) => t.name === "Aevium") || vscode.window.createTerminal("Aevium");
    term.show(true);
    const q = (s) => (s.includes(" ") ? `"${s}"` : s);
    const prefix = process.platform === "win32" && compiler().includes(" ") ? "& " : "";
    term.sendText(`${prefix}${q(compiler())} ${verb} ${q(ed.document.fileName)}${target ? " --target " + target : ""}`);
  });
}

// Asks for an error code; the code of a problem at the cursor stands there already.
async function askCode() {
  const ed = vscode.window.activeTextEditor;
  const here = ed ? vscode.languages.getDiagnostics(ed.document.uri).find((d) => d.range.contains(ed.selection.active)) : undefined;
  const value = here && here.code ? String(here.code.value || here.code) : "";
  const code = await vscode.window.showInputBox({ prompt: "Error code, such as E0301", value });
  return code && code.trim().toUpperCase();
}

function activate(context) {
  collection = vscode.languages.createDiagnosticCollection("aevium");
  const sel = selector(CODE_LANGS);
  lsp = createClient({
    compiler,
    workspaceRoot: () => (vscode.workspace.workspaceFolders && vscode.workspace.workspaceFolders.length ? vscode.workspace.workspaceFolders[0].uri.fsPath : null),
    onMissing: warnMissing,
    uriOf: (p) => vscode.Uri.file(p).toString(),
    onMessage: (m) => vscode.window.showErrorMessage(`Aevium: ${m}`),
  });
  context.subscriptions.push(
    { dispose: () => lsp.stop() },
    collection,
    hintsChanged,
    tokensChanged,
    // Hovers explain the errors of pages and styles too
    vscode.languages.registerHoverProvider([...selector(CODE_LANGS), ...WEB_SELECTOR], hoverProvider),
    vscode.languages.registerDocumentSemanticTokensProvider(sel, semanticProvider, legend),
    vscode.workspace.onDidChangeConfiguration((e) => {
      if (e.affectsConfiguration("aevium.inlayHints")) hintsChanged.fire();
      if (e.affectsConfiguration("aevium.hideProblems")) vscode.workspace.textDocuments.forEach(analyze);
    }),
    vscode.languages.registerInlayHintsProvider(sel, inlayProvider),
    vscode.languages.registerDefinitionProvider(sel, definitionProvider),
    vscode.languages.registerCompletionItemProvider(sel, completionProvider, "."),
    vscode.workspace.onDidOpenTextDocument(analyze),
    vscode.workspace.onDidSaveTextDocument(analyze),
    vscode.workspace.onDidChangeTextDocument((e) => {
      if (vscode.workspace.getConfiguration("aevium").get("checkOnType", true)) schedule(e.document);
    }),
    vscode.workspace.onDidCloseTextDocument((d) => {
      lsp.close(d);
      collection.delete(d.uri);
      analyses.delete(d.uri.toString());
    }),
    vscode.commands.registerCommand("aevium.swapComparison", async (uri, range, text) => {
      const edit = new vscode.WorkspaceEdit();
      edit.replace(uri, toRange(range), text);
      await vscode.workspace.applyEdit(edit);
    }),
    vscode.commands.registerCommand("aevium.run", () => runIn("")),
    vscode.commands.registerCommand("aevium.runWasm", () => runIn("wasm")),
    vscode.commands.registerCommand("aevium.runNative", () => runIn("native")),
    vscode.commands.registerCommand("aevium.test", () => runIn("", "test")),
    vscode.commands.registerCommand("aevium.explain", async (code) => {
      // Also reached from a link in a hover, whose text can come from the source file
      const exe = compiler();
      if (code === undefined) code = await askCode();
      if (!trust.isCode(code) || !exe) return;
      const proc = spawn(exe, ["explain", code], { windowsHide: true });
      let out = "";
      proc.stdout.on("data", (d) => (out += d));
      proc.on("close", () => {
        const panel = vscode.window.createOutputChannel("Aevium: explain", { log: false });
        panel.clear();
        panel.append(out || `No explanation for ${code}`);
        panel.show(true);
      });
    })
  );
  features.activate(context, { analyses, compiler, lsp });
  project.activate(context, { compiler });
  debuggerSupport.activate(context, { compiler });
  webProviders.activate(context);
  // Trust given while open: the workspace's own `av` and settings count from now on.
  if (vscode.workspace.onDidGrantWorkspaceTrust) {
    context.subscriptions.push(
      vscode.workspace.onDidGrantWorkspaceTrust(() => {
        warnedMissing = false;
        vscode.workspace.textDocuments.forEach(analyze);
      })
    );
  }
  vscode.workspace.textDocuments.forEach(analyze);
}

function deactivate() {
  if (lsp) lsp.stop();
}

module.exports = { activate, deactivate };
