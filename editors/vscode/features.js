// Aevium VS Code extension: editor niceties built on the analysis that extension.js keeps.
const vscode = require("vscode");

let ctx; // { analyses: Map<uri, analysis>, compiler(): string, analyzed: Event }
const cfg = () => vscode.workspace.getConfiguration("aevium");
// What a setting is for the user: its global value (the language's own first), else its default.
const userGet = (config, key, fallback) => {
  const seen = config.inspect(key);
  if (seen) for (const v of [seen.globalLanguageValue, seen.globalValue, seen.defaultLanguageValue, seen.defaultValue]) if (v !== undefined) return v;
  return fallback;
};
// Aevium code: `.av` files and web scripts (`.avw`).
const isAv = (doc) => doc && (doc.languageId === "aevium" || doc.languageId === "aevium-web");
const toRange = (r) => new vscode.Range(r[0], r[1], r[2], r[3]);
const samePath = (a, b) => (a || "").toLowerCase() === (b || "").toLowerCase();

// Setting name -> semantic token selectors and TextMate scopes it colors (all Aevium-only).
const ANNOTATED = ["type", "class", "enum", "interface", "typeParameter", "*"];
const COLOR_TARGETS = {
  keyword: { tm: ["storage.type.aevium", "storage.type.class.aevium", "storage.type.function.aevium", "storage.type.function.constructor.aevium", "storage.modifier.aevium", "storage.modifier.static.aevium", "keyword.other.directive.aevium", "keyword.operator.new.aevium", "keyword.operator.logical.word.aevium", "variable.language.this.aevium"] },
  controlKeyword: { tm: ["keyword.control.aevium", "keyword.control.exception.aevium", "keyword.control.import.aevium"] },
  function: { sem: ["function"], tm: ["entity.name.function.aevium", "entity.name.function.call.aevium", "support.function.builtin.aevium"] },
  method: { sem: ["method"], tm: ["entity.name.function.method.aevium"] },
  typeName: { sem: ["class", "enum", "interface", "type", "typeParameter"], tm: ["entity.name.type.aevium", "entity.name.type.class.aevium", "support.class.builtin.aevium"] },
  type: { sem: ANNOTATED.map((t) => `${t}.annotation`), tm: ["support.type.primitive.aevium"] },
  parameter: { sem: ["parameter"], tm: ["variable.parameter.aevium"] },
  variable: { sem: ["variable"], tm: ["variable.other.readwrite.aevium"] },
  constant: { sem: ["variable.readonly"], tm: ["variable.other.constant.aevium"] },
  property: { sem: ["property"], tm: ["variable.other.property.aevium"] },
  enumMember: { sem: ["enumMember"] },
  namespace: { sem: ["namespace"], tm: ["entity.name.namespace.module.aevium", "entity.name.namespace.source.aevium"] },
  string: { tm: ["string.quoted.double.aevium", "string.quoted.single.aevium", "string.quoted.double.raw.aevium", "string.quoted.single.raw.aevium", "string.template.aevium"] },
  escape: { tm: ["constant.character.escape.aevium"] },
  number: { tm: ["constant.numeric.integer.aevium", "constant.numeric.float.aevium", "constant.numeric.hex.aevium", "constant.numeric.binary.aevium", "constant.numeric.octal.aevium"] },
  boolean: { tm: ["constant.language.boolean.aevium", "constant.language.null.aevium"] },
  comment: { tm: ["comment.line.double-slash.aevium", "comment.block.aevium"] },
  docComment: { tm: ["comment.line.documentation.aevium"] },
  punctuation: { tm: ["punctuation.accessor.aevium", "punctuation.definition.template-expression.begin.aevium", "punctuation.definition.template-expression.end.aevium"] },
};
const OPERATOR_SCOPES = ["arithmetic", "assignment", "bitwise", "comparison", "increment", "logical", "optional", "pattern", "pipeline", "postfix", "power", "range", "spread", "ternary"].map((s) => `keyword.operator.${s}.aevium`);
const ARROW_SCOPES = ["storage.type.function.arrow.aevium", "keyword.operator.arrow.aevium"];
const HEX = /^#([0-9a-f]{3,4}|[0-9a-f]{6}|[0-9a-f]{8})$/i;

function wantedColors() {
  const c = { get: (key, fallback) => userGet(cfg(), key, fallback) };
  const sem = {};
  const tm = [];
  const color = (name) => {
    const v = (c.get(`colors.${name}`) || "").trim();
    return HEX.test(v) ? v : "";
  };
  for (const [name, target] of Object.entries(COLOR_TARGETS)) {
    const v = color(name);
    if (!v) continue;
    for (const s of target.sem || []) sem[`${s}:aevium`] = v;
    if (target.tm) tm.push({ name: `Aevium: ${name}`, scope: target.tm, settings: { foreground: v } });
  }
  // Operators: an explicit color wins; otherwise red when the toggle is on.
  const op = color("operator") || (c.get("operators.red") ? color("operatorRed") || "#F14C4C" : "");
  if (op) tm.push({ name: "Aevium: operator", scope: OPERATOR_SCOPES, settings: { foreground: op } });
  // `=>`: its own color, else blue like a keyword when `functionArrows` is on, else the operator color.
  const arrow = color("arrow") || (c.get("operators.functionArrows") ? "#569CD6" : op);
  if (arrow) tm.push({ name: "Aevium: arrow", scope: ARROW_SCOPES, settings: { foreground: arrow } });
  return { sem, tm };
}

async function applyColors() {
  const editorCfg = vscode.workspace.getConfiguration("editor");
  const enabled = userGet(cfg(), "colors.enabled", true);
  const { sem, tm } = enabled ? wantedColors() : { sem: {}, tm: [] };

  const current = editorCfg.inspect("semanticTokenColorCustomizations")?.globalValue || {};
  const rules = {};
  for (const [k, v] of Object.entries(current.rules || {})) if (!k.endsWith(":aevium")) rules[k] = v;
  Object.assign(rules, sem);
  if (JSON.stringify(rules) !== JSON.stringify(current.rules || {})) {
    await editorCfg.update("semanticTokenColorCustomizations", { ...current, rules }, vscode.ConfigurationTarget.Global);
  }

  const cur = editorCfg.inspect("tokenColorCustomizations")?.globalValue || {};
  const all = cur.textMateRules || [];
  const others = all.filter((r) => !(typeof r.name === "string" && r.name.startsWith("Aevium")));
  const next = [...others, ...tm];
  if (JSON.stringify(next) !== JSON.stringify(all)) {
    await editorCfg.update("tokenColorCustomizations", { ...cur, textMateRules: next }, vscode.ConfigurationTarget.Global);
  }
}

const LIGATURE_FONTS = /cascadia code|fira code|jetbrains mono|iosevka|victor mono|monaspace|hasklig|monoid|lilex|maple mono|commit mono|geist mono/i;
const DEFAULT_SYMBOLS = { "===": "≡", "!==": "≢", "==": "⩵", "!=": "≠", "<=": "≤", ">=": "≥", "=>": "⇒", "->": "→", "|>": "▷", "&&": "∧", "||": "∨", "??": "⁇", "..=": "⋯", "..": "‥" };
const symbolTypes = new Map(); // symbol -> decoration type
let symbolTimer;

// `forUser`: from the user's settings only; the symbols drawn over the text may follow the workspace.
function combineMode(forUser = false) {
  const get = (config, key, fallback) => (forUser ? userGet(config, key, fallback) : config.get(key, fallback));
  if (!get(cfg(), "operators.combine", false)) return "off";
  const style = get(cfg(), "operators.combineStyle", "auto");
  if (style !== "auto") return style;
  const font = get(vscode.workspace.getConfiguration("editor", { languageId: "aevium" }), "fontFamily", "");
  return LIGATURE_FONTS.test(font) ? "font" : "symbols";
}

// Font ligatures are an editor option, set for .av files only.
async function applyLigatures() {
  const mode = combineMode(true);
  const ed = vscode.workspace.getConfiguration("editor", { languageId: "aevium" });
  const now = ed.inspect("fontLigatures")?.globalLanguageValue;
  if (mode === "font" && now !== true) await ed.update("fontLigatures", true, vscode.ConfigurationTarget.Global, true);
  // Only undo what this extension turned on.
  if (mode !== "font" && now === true && ctx.state.get("ligaturesByAevium")) await ed.update("fontLigatures", undefined, vscode.ConfigurationTarget.Global, true);
  await ctx.state.update("ligaturesByAevium", mode === "font");
}

// Operators outside strings and comments: [{ line, col, text }].
function findOperators(text, ops) {
  const out = [];
  const sorted = [...ops].sort((a, b) => b.length - a.length);
  const starts = new Set(sorted.map((o) => o[0]));
  let line = 0, col = 0;
  const stack = []; // open template strings: brace depth at which `${` closes
  let depth = 0;
  for (let i = 0; i < text.length; ) {
    const c = text[i], n = text[i + 1];
    const adv = (k) => { for (let j = 0; j < k; j++) { if (text[i + j] === "\n") { line++; col = 0; } else col++; } i += k; };
    if (c === "/" && n === "/") { let k = 0; while (i + k < text.length && text[i + k] !== "\n") k++; adv(k); continue; }
    if (c === "/" && n === "*") { const e = text.indexOf("*/", i + 2); adv((e < 0 ? text.length : e + 2) - i); continue; }
    if (c === '"' || c === "'") { let k = 1; while (i + k < text.length && text[i + k] !== c && text[i + k] !== "\n") k += text[i + k] === "\\" ? 2 : 1; adv(k + 1); continue; }
    if (c === "`" || (c === "}" && stack.length && stack[stack.length - 1] === depth)) {
      // Inside a template string until its end or the next `${`.
      if (c === "}") stack.pop();
      let k = 1, open = false;
      while (i + k < text.length) {
        if (text[i + k] === "\\") { k += 2; continue; }
        if (text[i + k] === "`") { k++; break; }
        if (text[i + k] === "$" && text[i + k + 1] === "{") { k += 2; open = true; break; }
        k++;
      }
      if (open) stack.push(depth);
      adv(k);
      continue;
    }
    if (c === "{") depth++;
    if (c === "}") depth--;
    if (starts.has(c)) {
      const op = sorted.find((o) => text.startsWith(o, i));
      // Not part of a longer run of operator characters (`<==`, `...`).
      if (op && !"=<>!&|.?".includes(text[i + op.length] || " ") && !(i > 0 && "=<>!&|.?".includes(text[i - 1]))) {
        out.push({ line, col, text: op });
        adv(op.length);
        continue;
      }
    }
    adv(1);
  }
  return out;
}

function symbolType(sym) {
  if (!symbolTypes.has(sym)) {
    // The operator's own text shrinks to nothing and the symbol is drawn in its place.
    symbolTypes.set(sym, vscode.window.createTextEditorDecorationType({
      textDecoration: "none; font-size: 0.01em",
      before: { contentText: sym, textDecoration: "none; font-size: 100em" },
      rangeBehavior: vscode.DecorationRangeBehavior.ClosedClosed,
    }));
  }
  return symbolTypes.get(sym);
}

function updateSymbols(editor) {
  if (!editor || !isAv(editor.document)) return;
  const on = combineMode() === "symbols";
  const map = on ? { ...DEFAULT_SYMBOLS, ...(cfg().get("operators.symbols") || {}) } : {};
  const byType = new Map();
  if (on) {
    // The line being edited shows the real text.
    const busy = new Set(editor.selections.flatMap((s) => { const ls = []; for (let l = s.start.line; l <= s.end.line; l++) ls.push(l); return ls; }));
    const reveal = cfg().get("operators.revealOnCursorLine", true);
    for (const o of findOperators(editor.document.getText(), Object.keys(map).filter((k) => map[k]))) {
      if (reveal && busy.has(o.line)) continue;
      const t = symbolType(map[o.text]);
      if (!byType.has(t)) byType.set(t, []);
      byType.get(t).push(new vscode.Range(o.line, o.col, o.line, o.col + o.text.length));
    }
  }
  for (const t of symbolTypes.values()) editor.setDecorations(t, byType.get(t) || []);
}
function scheduleSymbols() {
  clearTimeout(symbolTimer);
  symbolTimer = setTimeout(() => vscode.window.visibleTextEditors.forEach(updateSymbols), 60);
}

let lensTypes = null;
function makeLensTypes() {
  const mk = (color, bg) => ({
    text: vscode.window.createTextEditorDecorationType({ after: { color: new vscode.ThemeColor(color), fontStyle: "italic", margin: "0 0 0 2.5em" }, rangeBehavior: vscode.DecorationRangeBehavior.ClosedOpen }),
    line: vscode.window.createTextEditorDecorationType({ isWholeLine: true, backgroundColor: bg }),
  });
  return {
    0: mk("editorError.foreground", "rgba(241, 76, 76, 0.10)"),
    1: mk("editorWarning.foreground", "rgba(204, 167, 0, 0.09)"),
    2: mk("editorInfo.foreground", "rgba(55, 148, 255, 0.08)"),
  };
}

function updateLens(editor) {
  if (!editor || !isAv(editor.document)) return;
  if (!lensTypes) lensTypes = makeLensTypes();
  const c = cfg();
  // Another extension already doing this wins (no doubled messages).
  const other = vscode.extensions.getExtension("usernamehw.errorlens");
  const on = c.get("inlineErrors.enabled", true) && !(other && other.isActive);
  const worst = new Map(); // line -> diagnostic
  if (on) {
    const only = c.get("inlineErrors.show", "all");
    for (const d of vscode.languages.getDiagnostics(editor.document.uri)) {
      if (d.severity > 2 || (only === "errors" && d.severity !== 0)) continue;
      const l = d.range.start.line;
      if (!worst.has(l) || d.severity < worst.get(l).severity) worst.set(l, d);
    }
  }
  const max = Math.max(20, c.get("inlineErrors.maxLength", 140));
  const tint = c.get("inlineErrors.highlightLine", true);
  const showCode = c.get("inlineErrors.showCode", false);
  const texts = { 0: [], 1: [], 2: [] }, lines = { 0: [], 1: [], 2: [] };
  for (const [l, d] of worst) {
    if (l >= editor.document.lineCount) continue;
    const parts = String(d.message).split("\n");
    let msg = parts[0].trim();
    // The compiler's suggestion fits on the line too: "cannot find `totl` (did you mean `total`?)".
    const help = parts.find((p) => p.startsWith("help: "));
    if (help && c.get("inlineErrors.showHelp", true)) msg += `  (${help.slice(6)})`;
    if (showCode && d.code) msg = `${typeof d.code === "object" ? d.code.value : d.code}: ${msg}`;
    if (msg.length > max) msg = msg.slice(0, max - 1) + "…";
    const end = editor.document.lineAt(l).range.end;
    texts[d.severity].push({ range: new vscode.Range(end, end), renderOptions: { after: { contentText: msg } } });
    if (tint) lines[d.severity].push(new vscode.Range(l, 0, l, 0));
  }
  for (const s of [0, 1, 2]) {
    editor.setDecorations(lensTypes[s].text, texts[s]);
    editor.setDecorations(lensTypes[s].line, lines[s]);
  }
}
const updateAllLens = () => vscode.window.visibleTextEditors.forEach(updateLens);

// Every place that names the same thing as the name at `pos` (in this file).
function sameName(doc, pos) {
  const a = ctx.analyses.get(doc.uri.toString());
  if (!a) return null;
  const here = doc.uri.fsPath;
  const key = (t) => `${(t.file || "").toLowerCase()}|${t.range.join(",")}`;
  const defs = (a.defs || []).filter((d) => d.range[3] > d.range[1] || d.range[2] > d.range[0]);
  let target = null;
  const use = defs.find((d) => toRange(d.range).contains(pos));
  if (use) target = use.target;
  else {
    const decl = defs.find((d) => samePath(d.target.file, here) && toRange(d.target.range).contains(pos));
    if (decl) target = decl.target;
  }
  if (!target) return null;
  const uses = defs.filter((d) => key(d.target) === key(target)).map((d) => toRange(d.range));
  const decl = samePath(target.file, here) ? toRange(target.range) : null;
  return { target, uses, decl };
}

const highlightProvider = {
  provideDocumentHighlights(doc, pos) {
    const s = sameName(doc, pos);
    if (!s) return [];
    const out = s.uses.map((r) => new vscode.DocumentHighlight(r, vscode.DocumentHighlightKind.Read));
    if (s.decl) out.push(new vscode.DocumentHighlight(s.decl, vscode.DocumentHighlightKind.Write));
    return out;
  },
};

// Outline, references, rename, signature help and formatting come from `av lsp` (compiler/lsp.av), so the
// editor and the compiler always agree.
const lspPos = (p) => ({ line: p.line, character: p.character });
const fromLspRange = (r) => new vscode.Range(r.start.line, r.start.character, r.end.line, r.end.character);
const fromLspUri = (u) => vscode.Uri.parse(u);

// These read the other files of the project: a large one takes longer.
const SEARCHES = new Set(["textDocument/references", "textDocument/rename", "workspace/symbol"]);

// Request wrapper: null when the server is missing or fails, or the editor cancelled the request.
async function ask(doc, method, params, token, quiet) {
  try {
    const r = await ctx.lsp.request(doc, method, params, SEARCHES.has(method) ? 180000 : 30000, token);
    return token && token.isCancellationRequested ? null : r;
  } catch (e) {
    if (!quiet && !(token && token.isCancellationRequested)) throw e;
    return null;
  }
}

function toSymbol(s) {
  const kind = vscode.SymbolKind[s.kind - 1] === undefined ? vscode.SymbolKind.Variable : s.kind - 1; // LSP numbers from 1, VS Code from 0
  const sym = new vscode.DocumentSymbol(s.name, s.detail || "", kind, fromLspRange(s.range), fromLspRange(s.selectionRange));
  sym.children = (s.children || []).map(toSymbol);
  return sym;
}
const symbolProvider = {
  async provideDocumentSymbols(doc, token) {
    const r = await ask(doc, "textDocument/documentSymbol", {}, token, true);
    return (r || []).map(toSymbol);
  },
};

// Ctrl+T: declarations of the whole workspace (the compiler reads the files that mention the query).
const workspaceSymbolProvider = {
  async provideWorkspaceSymbols(query, token) {
    const ed = vscode.window.activeTextEditor;
    if (!ed || !isAv(ed.document)) return [];
    const r = await ask(ed.document, "workspace/symbol", { query }, token, true);
    return (r || []).map((s) => {
      const kind = vscode.SymbolKind[s.kind - 1] === undefined ? vscode.SymbolKind.Variable : s.kind - 1;
      return new vscode.SymbolInformation(s.name, kind, s.containerName || "", new vscode.Location(fromLspUri(s.location.uri), fromLspRange(s.location.range)));
    });
  },
};

const referenceProvider = {
  async provideReferences(doc, pos, context, token) {
    const r = await ask(doc, "textDocument/references", { position: lspPos(pos), context: { includeDeclaration: !!context.includeDeclaration } }, token, true);
    return (r || []).map((l) => new vscode.Location(fromLspUri(l.uri), fromLspRange(l.range)));
  },
};

const renameProvider = {
  async prepareRename(doc, pos, token) {
    let r;
    try {
      r = await ask(doc, "textDocument/prepareRename", { position: lspPos(pos) }, token, false);
    } catch (e) {
      throw new Error(e.message); // the compiler's reason (a library name, a tied member)
    }
    if (!r) throw new Error(ctx.lsp.available() ? "There is no name here that can be renamed (only names declared in Aevium code can)." : "Rename needs the Aevium compiler (`av`).");
    return { range: fromLspRange(r.range || r), placeholder: r.placeholder };
  },
  async provideRenameEdits(doc, pos, newName, token) {
    let r;
    try {
      r = await ask(doc, "textDocument/rename", { position: lspPos(pos), newName }, token, false);
    } catch (e) {
      throw new Error(e.message); // the compiler's reason, shown to the user
    }
    if (!r) throw new Error("Rename needs the Aevium compiler (`av`).");
    const edit = new vscode.WorkspaceEdit();
    for (const [uri, edits] of Object.entries(r.changes || {})) {
      for (const e of edits) edit.replace(fromLspUri(uri), fromLspRange(e.range), e.newText);
    }
    return edit;
  },
};

const signatureProvider = {
  async provideSignatureHelp(doc, pos, token) {
    const r = await ask(doc, "textDocument/signatureHelp", { position: lspPos(pos) }, token, true);
    if (!r || !r.signatures || !r.signatures.length) return null;
    const help = new vscode.SignatureHelp();
    help.signatures = r.signatures.map((s) => {
      const sig = new vscode.SignatureInformation(s.label);
      const d = s.documentation && (s.documentation.value ?? s.documentation);
      if (d) sig.documentation = new vscode.MarkdownString(d);
      sig.parameters = (s.parameters || []).map((p) => new vscode.ParameterInformation(p.label));
      return sig;
    });
    help.activeSignature = r.activeSignature || 0;
    help.activeParameter = r.activeParameter || 0;
    return help;
  },
};

const formatProvider = {
  async provideDocumentFormattingEdits(doc, options, token) {
    // `aevium.format.numberSeparators` on: `_` in long numbers even when the project's config does not ask for it.
    const numberSeparators = vscode.workspace.getConfiguration("aevium.format", doc.uri).get("numberSeparators", false);
    const r = await ask(doc, "textDocument/formatting", { options: { tabSize: options.tabSize, insertSpaces: options.insertSpaces, numberSeparators } }, token, true);
    if (!r || !r.length) return [];
    // The server answers with the whole formatted text as one replacement.
    const all = new vscode.Range(doc.positionAt(0), doc.positionAt(doc.getText().length));
    return [vscode.TextEdit.replace(all, r[0].newText)];
  },
};

function distance(a, b) {
  const row = Array.from({ length: b.length + 1 }, (_, i) => i);
  for (let i = 1; i <= a.length; i++) {
    let prev = row[0];
    row[0] = i;
    for (let j = 1; j <= b.length; j++) {
      const cur = row[j];
      row[j] = Math.min(row[j] + 1, row[j - 1] + 1, prev + (a[i - 1] === b[j - 1] ? 0 : 1));
      prev = cur;
    }
  }
  return row[b.length];
}
// Replacements suggested by a problem's message, best first.
function suggestions(msg, written) {
  if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(written)) return [];
  const meant = /did you mean `([^`]+)`\?/.exec(msg);
  if (meant) return [meant[1]];
  // "`string` methods: len, upper, ...": the closest names.
  const list = /(?:methods|fields|variants|members): ([A-Za-z0-9_, ]+)/.exec(msg);
  if (!list) return [];
  return list[1].split(",").map((s) => s.trim()).filter(Boolean)
    .map((n) => [distance(written.toLowerCase(), n.toLowerCase()), n])
    .filter(([dist, n]) => dist <= Math.max(2, Math.floor(n.length / 2)) || n.startsWith(written) || written.startsWith(n))
    .sort((x, y) => x[0] - y[0]).slice(0, 3).map((x) => x[1]);
}
const quickFixProvider = {
  async provideCodeActions(doc, range, context) {
    const out = [];
    // "Write as a chained comparison" / "Write as two comparisons" (from `av lsp`)
    const swaps = await ask(doc, "textDocument/codeAction", { range: { start: { line: range.start.line, character: range.start.character }, end: { line: range.end.line, character: range.end.character } }, context: { diagnostics: [] } }, null, true);
    for (const s of swaps || []) {
      const a = new vscode.CodeAction(s.title, vscode.CodeActionKind.QuickFix);
      a.edit = new vscode.WorkspaceEdit();
      for (const c of Object.values(s.edit.changes)[0] || []) a.edit.replace(doc.uri, fromLspRange(c.range), c.newText);
      out.push(a);
    }
    for (const d of context.diagnostics) {
      if (d.source !== "aevium") continue;
      suggestions(String(d.message), doc.getText(d.range)).forEach((text, i) => {
        const a = new vscode.CodeAction(`Change to \`${text}\``, vscode.CodeActionKind.QuickFix);
        a.edit = new vscode.WorkspaceEdit();
        a.edit.replace(doc.uri, d.range, text);
        a.diagnostics = [d];
        a.isPreferred = i === 0;
        out.push(a);
      });
      const code = typeof d.code === "object" ? d.code.value : d.code;
      if (code) {
        const a = new vscode.CodeAction(`Explain ${code}`, vscode.CodeActionKind.QuickFix);
        a.command = { command: "aevium.explain", title: `Explain ${code}`, arguments: [code] };
        a.diagnostics = [d];
        out.push(a);
        const hide = new vscode.CodeAction(`Hide ${code} in this project or everywhere...`, vscode.CodeActionKind.QuickFix);
        hide.command = { command: "aevium.hideProblem", title: `Hide ${code}`, arguments: [code] };
        hide.diagnostics = [d];
        out.push(hide);
      }
    }
    return out;
  },
};


const lensChanged = new vscode.EventEmitter();
const codeLensProvider = {
  onDidChangeCodeLenses: lensChanged.event,
  provideCodeLenses(doc) {
    // Run / Debug / tests start the folder's program: not offered in an untrusted workspace
    if (!cfg().get("codeLens.enabled", true) || vscode.workspace.isTrusted === false) return [];
    const out = [];
    let tests = 0;
    for (let l = 0; l < doc.lineCount; l++) {
      const m = /^(?:export\s+)?function\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(/.exec(doc.lineAt(l).text);
      if (!m) continue;
      const range = new vscode.Range(l, 0, l, 0);
      if (m[1] === "main") {
        out.push(new vscode.CodeLens(range, { title: "$(play) Run", command: "aevium.run" }));
        out.push(new vscode.CodeLens(range, { title: "$(debug-alt) Debug", command: "aevium.debug" }));
        out.push(new vscode.CodeLens(range, { title: "Native", command: "aevium.runNative" }));
        out.push(new vscode.CodeLens(range, { title: "WebAssembly", command: "aevium.runWasm" }));
      } else if (/^test(_|[A-Z])/.test(m[1])) {
        if (tests++ === 0) out.push(new vscode.CodeLens(range, { title: "$(beaker) Run tests in this file", command: "aevium.test" }));
      }
    }
    return out;
  },
};


let status;
function updateStatus() {
  const ed = vscode.window.activeTextEditor;
  if (!status || !ed || !isAv(ed.document) || !cfg().get("statusBar.enabled", true)) return status && status.hide();
  const ds = vscode.languages.getDiagnostics(ed.document.uri);
  const errors = ds.filter((d) => d.severity === 0).length, warnings = ds.filter((d) => d.severity === 1).length;
  const hidden = ctx.analyses?.get(ed.document.uri.toString())?.hidden || [];
  status.text = (errors || warnings ? `$(error) ${errors} $(warning) ${warnings}  Aevium` : "$(check) Aevium") + (hidden.length ? ` $(eye-closed) ${hidden.length}` : "");
  status.tooltip = "Aevium: click to run this file" + (hidden.length ? `\nHidden here: ${[...new Set(hidden)].join(", ")}. av still reports them when it builds.` : "");
  status.show();
}


// Adds a code to `aevium.hideProblems`, of this project or of the user.
async function hideProblem(code) {
  if (!/^[EW]\d{4}$/.test(code)) return;
  const places = [{ label: "Everywhere", description: "your user settings", target: vscode.ConfigurationTarget.Global, key: "globalValue" }];
  if (vscode.workspace.workspaceFolders && code !== "W0019") places.unshift({ label: "In this project", description: ".vscode/settings.json", target: vscode.ConfigurationTarget.Workspace, key: "workspaceValue" });
  const pick = await vscode.window.showQuickPick(places, { placeHolder: `Where should the editor hide ${code}? av still reports it when it builds.` });
  if (!pick) return;
  const now = cfg().inspect("hideProblems")?.[pick.key] || [];
  if (!now.includes(code)) await cfg().update("hideProblems", [...now, code], pick.target);
}

async function toggle(key, label) {
  const now = !userGet(cfg(), key, false);
  await cfg().update(key, now, vscode.ConfigurationTarget.Global);
  vscode.window.setStatusBarMessage(`Aevium: ${label} ${now ? "on" : "off"}`, 2500);
}

function activate(context, shared) {
  ctx = { ...shared, state: context.globalState };
  const sel = [{ language: "aevium", scheme: "file" }, { language: "aevium-web", scheme: "file" }];
  // Web scripts run in a page: no Run lenses for them; pages and styles get the Explain fixes
  const runnable = { language: "aevium", scheme: "file" };
  const pages = [{ language: "html", scheme: "file", pattern: "**/*.avp" }, { language: "css", scheme: "file", pattern: "**/*.avs" }];
  const checked = [...sel, ...pages];
  status = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Left, 0);
  status.command = "aevium.run";
  const refresh = () => { updateAllLens(); scheduleSymbols(); updateStatus(); };
  context.subscriptions.push(
    status,
    lensChanged,
    vscode.languages.registerDocumentSymbolProvider(sel, symbolProvider),
    // Find all uses and rename of a class or id in pages and styles: `av lsp`, compiler/ide_web.av
    vscode.languages.registerReferenceProvider(checked, referenceProvider),
    vscode.languages.registerWorkspaceSymbolProvider(workspaceSymbolProvider),
    vscode.languages.registerDocumentHighlightProvider(sel, highlightProvider),
    vscode.languages.registerRenameProvider(checked, renameProvider),
    vscode.languages.registerSignatureHelpProvider(sel, signatureProvider, "(", ","),
    vscode.languages.registerDocumentFormattingEditProvider(sel, formatProvider),
    vscode.languages.registerCodeLensProvider(runnable, codeLensProvider),
    vscode.languages.registerCodeActionsProvider(checked, quickFixProvider, { providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] }),
    vscode.languages.onDidChangeDiagnostics(() => { updateAllLens(); updateStatus(); }),
    vscode.commands.registerCommand("aevium.hideProblem", hideProblem),
    vscode.window.onDidChangeVisibleTextEditors(refresh),
    vscode.window.onDidChangeActiveTextEditor(refresh),
    vscode.window.onDidChangeTextEditorSelection((e) => { if (isAv(e.textEditor.document) && combineMode() === "symbols") scheduleSymbols(); }),
    vscode.workspace.onDidChangeTextDocument((e) => { if (isAv(e.document)) scheduleSymbols(); }),
    vscode.workspace.onDidChangeConfiguration((e) => {
      if (e.affectsConfiguration("aevium.colors") || e.affectsConfiguration("aevium.operators")) applyColors().catch(() => {});
      if (e.affectsConfiguration("aevium.operators") || e.affectsConfiguration("editor.fontFamily")) applyLigatures().catch(() => {});
      if (e.affectsConfiguration("aevium")) { refresh(); lensChanged.fire(); }
    }),
    vscode.commands.registerCommand("aevium.toggleRedOperators", () => toggle("operators.red", "red operators")),
    vscode.commands.registerCommand("aevium.toggleCombinedOperators", () => toggle("operators.combine", "combined operators")),
    vscode.commands.registerCommand("aevium.toggleInlineErrors", () => toggle("inlineErrors.enabled", "inline errors")),
    vscode.commands.registerCommand("aevium.toggleInlayHints", async () => {
      const ed = vscode.workspace.getConfiguration("editor", { languageId: "aevium" });
      const on = userGet(ed, "inlayHints.enabled", "on") !== "off";
      await ed.update("inlayHints.enabled", on ? "off" : "on", vscode.ConfigurationTarget.Global, true);
      vscode.window.setStatusBarMessage(`Aevium: inlay hints ${on ? "off" : "on"}`, 2500);
    }),
    vscode.commands.registerCommand("aevium.openSettings", () => vscode.commands.executeCommand("workbench.action.openSettings", "@ext:aevium.aevium"))
  );
  applyColors().catch(() => {});
  applyLigatures().catch(() => {});
  refresh();
}

module.exports = { activate, findOperators, suggestions, DEFAULT_SYMBOLS };
