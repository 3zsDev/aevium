// Completion and hover for the project files `control/config.avc` and `control/package.avm`.
const vscode = require("vscode");

// Language id -> section -> key -> { doc, kind: "string" | "bool", values: [{ text, doc }], default, example
// }.
const FILES = {
  "aevium-config": {
    language: {
      typing: {
        doc: "Must variables and constants say their type?",
        kind: "string",
        values: [
          { text: "dynamic", doc: "The compiler works types out: `const n = 5`." },
          { text: "static", doc: "Every variable and constant is written with its type: `const n: integer = 5`." },
        ],
        default: "dynamic",
      },
      memory: {
        doc: "May the code reach past the language's own checks?",
        kind: "string",
        values: [
          { text: "safe", doc: "No raw memory, no assembly, no outside code: a mistake cannot damage memory." },
          { text: "manual", doc: "`internal.mem`, `Type.at(address)`, `asm(...)` and `extern function` are allowed (for drivers, kernels and talking to hardware)." },
        ],
        default: "safe",
      },
      strict: {
        doc: "Must a type name its interfaces? One file can choose with a first line `\"use strict\"`.",
        kind: "bool",
        values: [
          { text: "true", doc: "A type fits an interface only when it says `implements`." },
          { text: "false", doc: "Default: a type with the right methods and fields fits." },
        ],
        default: "false",
      },
      division: {
        doc: "What `/` gives for two whole numbers. `div(a, b)` is whole-number division with either setting. One file can choose with a first line `\"use exact division\"` or `\"use whole division\"`.",
        kind: "string",
        values: [
          { text: "whole", doc: "`7 / 2` is `3` (the fraction is dropped)." },
          { text: "exact", doc: "`7 / 2` is `3.5` (a `number`; write `div(7, 2)` for `3`)." },
        ],
        default: "whole",
      },
      float: {
        doc: "What a number written with a fraction, like `1.5`, is. One file can choose with a first line `\"use single floats\"` or `\"use double floats\"`.",
        kind: "string",
        values: [
          { text: "double", doc: "64 bits (about 15 digits): a `number`." },
          { text: "single", doc: "32 bits (about 7 digits): an `f32`." },
        ],
        default: "double",
      },
      overflow: {
        doc: "What happens when a sized whole number (`u8`, `i32`, ...) does not fit. One file can choose with a first line `\"use checked overflow\"` or `\"use wrapping overflow\"`.",
        kind: "string",
        values: [
          { text: "wrap", doc: "It wraps around as the machine does: a `u8` `250 + 10` is `4`." },
          { text: "check", doc: "The program stops with an error that says so." },
        ],
        default: "wrap",
      },
      contracts: {
        doc: "Which rules (`requires`, `ensures`, `invariant`) does the program check while it runs? `av test` always checks all.",
        kind: "string",
        values: [
          { text: "prove", doc: "Those that `av build` cannot prove. A proved rule is not in the program; one that some values break is an error." },
          { text: "force", doc: "All: a broken rule stops the program with an error." },
          { text: "requires", doc: "Only `requires`: what must be true when a function is called." },
          { text: "ignore", doc: "None, and nothing of them is in the program. Never use a contract to check input." },
        ],
        default: "force",
      },
      unproved: {
        doc: "What is a rule that `contracts = \"prove\"` cannot prove?",
        kind: "string",
        values: [
          { text: "check", doc: "It is checked while the program runs, and the build lists it." },
          { text: "error", doc: "An error: the program is not built." },
        ],
        default: "check",
      },
      full_ranges: {
        doc: "Must an inclusive range (`a..=b`) that ends at the largest `integer` end properly on every target? Loops over `..=` are then slower, and each build says so once (warning W0013). One file can choose with a first line `\"use full ranges\"` or `\"use fast ranges\"`.",
        kind: "bool",
        values: [
          { text: "true", doc: "Such a range ends properly everywhere; `..=` loops are a little slower." },
          { text: "false", doc: "Default: faster loops, but a range ending at the largest `integer` never ends in native code." },
        ],
        default: "false",
      },
      warnings: {
        doc: "What a warning does.",
        kind: "string",
        values: [
          { text: "show", doc: "It is printed, and the program still runs." },
          { text: "error", doc: "It stops `av run`, `av build` and `av check`, like an error." },
          { text: "hide", doc: "It is not printed." },
        ],
        default: "show",
      },
    },
    build: {
      target: {
        doc: "What `av run` and `av build` use when no `-t` is given. When not set: `av run` interprets, `av build` makes a program for this computer.",
        kind: "string",
        values: [
          { text: "interp", doc: "The interpreter (`av run` only)." },
          { text: "native", doc: "A native program, through a C compiler." },
          { text: "x86", doc: "A native program for x86, made without a C compiler." },
          { text: "arm64", doc: "A native program for 64-bit ARM, made without a C compiler." },
          { text: "js", doc: "JavaScript." },
          { text: "wasm", doc: "WebAssembly for browsers and Node." },
          { text: "wasi", doc: "WebAssembly for WASI runtimes such as wasmtime." },
          { text: "python", doc: "Python." },
          { text: "circuitpython", doc: "Python for a board that runs CircuitPython." },
          { text: "thumb", doc: "Firmware for ARM Cortex-M." },
          { text: "riscv", doc: "Firmware for RISC-V." },
        ],
      },
      output: {
        doc: "The folder `av build` writes to when no `-o` is given.",
        kind: "string",
        values: [],
        default: "dist",
        example: "dist",
      },
      kind: {
        doc: "What a page (`.avp`) makes: a web site, or an app shown by Aevium's own engine (as if `--app` were given). `--web` makes the site anyway.",
        kind: "string",
        values: [
          { text: "site", doc: "A web site for a browser." },
          { text: "app", doc: "An app shown by Aevium's own engine (its `fetch(\"/...\")` goes to `[app] server`)." },
        ],
        default: "site",
      },
      mode: {
        doc: "How native code is compiled (`--debug` / `--release` choose for one command).",
        kind: "string",
        values: [
          { text: "debug", doc: "Every check on, compiled quickly." },
          { text: "release", doc: "Every check still on, optimized harder: faster programs, slower builds." },
        ],
        default: "debug",
      },
      circuitpython: { doc: "The major version of CircuitPython on the board. The drive's `boot_out.txt` wins.", kind: "string", values: [], example: "10" },
    },
    app: {
      width: { doc: "The inside of the window, in CSS pixels (default 800; `--size` wins).", kind: "number", values: [], default: "800" },
      height: { doc: "The inside of the window, in CSS pixels (default 600; `--size` wins).", kind: "number", values: [], default: "600" },
      min_width: { doc: "The window cannot be made narrower than this.", kind: "number", values: [], default: "320" },
      min_height: { doc: "The window cannot be made lower than this.", kind: "number", values: [], default: "400" },
      resizable: {
        doc: "Can the window be resized? `false` gives a frame that does not change size.",
        kind: "bool",
        values: [
          { text: "true", doc: "Default." },
          { text: "false", doc: "A fixed-size window." },
        ],
        default: "true",
      },
      title: { doc: "The window title when the page has no `<title>`.", kind: "string", values: [], example: "My app" },
      console: {
        doc: "Is the app a console program (`print` shows in its console)?",
        kind: "bool",
        values: [
          { text: "true", doc: "A console program." },
          { text: "false", doc: "Default: no console." },
        ],
        default: "false",
      },
      server: { doc: "Where `fetch(\"/...\")` goes in an app, e.g. `http://localhost:8080`. Not set: it throws, as with no connection.", kind: "string", values: [], example: "http://localhost:8080" },
    },
    format: {
      indent: {
        doc: "How `av fmt` lays out code: spaces per level (a number), or `\"tab\"` for tabs.",
        kind: "number",
        values: [
          { text: "2", doc: "Two spaces per level.", raw: true },
          { text: "4", doc: "Four spaces per level.", raw: true },
          { text: "8", doc: "Eight spaces per level.", raw: true },
          { text: "tab", doc: "One tab per level." },
        ],
        default: "4",
      },
      line_width: {
        doc: "`av fmt` lists the lines that are longer than this (it never splits a line).",
        kind: "number",
        values: [],
        default: "100",
      },
      number_separators: {
        doc: "Whether `av fmt` writes `_` into long decimal numbers: 5 or more digits before the point are grouped by three (`10000` becomes `10_000`).",
        kind: "bool",
        values: [
          { text: "true", doc: "`av fmt` groups the digits." },
          { text: "false", doc: "Default: numbers stay as written." },
        ],
        default: "false",
      },
    },
    firmware: {
      board: { doc: "The board, which gives the processor, the memory and the serial port (the reference lists them).", kind: "string", values: [], example: "lm3s6965evb" },
      cpu: { doc: "The processor, as `--arch` takes it. Not set: the board's.", kind: "string", values: [], example: "cortex-m3" },
      flash: { doc: "Where the program is stored, and how big that memory is: `\"<start>:<size>\"`. Not set: the board's.", kind: "string", values: [], example: "0x00000000:256K" },
      ram: { doc: "The start and size of RAM: `\"<start>:<size>\"`. Not set: the board's.", kind: "string", values: [], example: "0x20000000:64K" },
      heap: { doc: "The size of the garbage-collected heap (at least `3K`; `\"0\"`: none). Not set: a quarter of RAM, at most `64K`.", kind: "string", values: [], example: "16K" },
      stack: { doc: "Bytes kept free for the stack at the top of RAM. Not set: an eighth of RAM, at most `4K`.", kind: "string", values: [], example: "4K" },
      interrupts: { doc: "Device interrupts in the vector table. Not set: the board's, else 32.", kind: "number", values: [], default: "32" },
      optimize: {
        doc: "What the C compiler of `-t native` aims for.",
        kind: "string",
        values: [
          { text: "size", doc: "Default: small (`-Os`)." },
          { text: "smallest", doc: "As small as it can be (`-Oz`)." },
          { text: "speed", doc: "Fast (`-O2`)." },
        ],
        default: "size",
      },
      early_console: {
        doc: "Does `print` go to the board's first serial port when the program has no `aevium_putc`?",
        kind: "bool",
        values: [
          { text: "true", doc: "Default." },
          { text: "false", doc: "Left out (about 300 bytes of flash)." },
        ],
        default: "true",
      },
      link: { doc: "C libraries and object files to link, by path from the project's folder: `\"vendor/libhal.a, mylib.o\"`.", kind: "string", values: [], example: "vendor/libhal.a" },
      ram_functions: { doc: "Top-level functions that run from RAM: `\"fast_copy, tick\"`.", kind: "string", values: [] },
    },
    packages: {
      install: {
        doc: "Where `av install` puts packages when neither `--global` nor `--project` is given.",
        kind: "string",
        values: [
          { text: "project", doc: "Default: into the project's own environment." },
          { text: "global", doc: "Into the environment in your home folder." },
        ],
        default: "project",
      },
    },
  },
  "aevium-manifest": {
    package: {
      name: { doc: "The name of this project.", kind: "string", values: [] },
      version: { doc: "The version of this project.", kind: "string", values: [], example: "0.1.0" },
      language: { doc: "The version of the Aevium language the code is written in (`av fix` updates it). New projects: `0.9`.", kind: "string", values: [{ text: "0.9", doc: "The current language version." }], example: "0.9" },
      entry: { doc: "The file `av run` starts when you name none (a `.avp` page for a web project: `av build` and `av serve` start from it).", kind: "string", values: [], example: "src/main.av" },
    },
    dependencies: {
      "*": { doc: "Another project this one uses, by folder (`shapes = \"../shapes\"`) or from a git host (`av install` writes the line). Then, in code: `import { area } from library.shapes`.", kind: "string", values: [] },
    },
    pylib: {
      "*": { doc: "A Python package and its exact version (`av install pylib:requests` writes the line). Then, in code: `import * as requests from py.requests`.", kind: "string", values: [] },
    },
  },
};

const SECTION_DOCS = {
  "aevium-config": {
    language: "How the code of this project is read. Every setting is shown with its default.",
    build: "What `av run` and `av build` do when no option says otherwise.",
    app: "The window of an app (a page built with `kind = \"app\"` or `--app`).",
    format: "How `av fmt` lays out code.",
    firmware: "The board and its memory, for programs on a microcontroller.",
    packages: "Where `av install` puts packages.",
  },
  "aevium-manifest": {
    package: "What this project is. (The settings for how its code is read are in `config.avc`.)",
    dependencies: "Other projects this one uses, by folder or from a git host.",
    pylib: "The Python packages this project uses.",
  },
};

// The section the line `line` belongs to, or "".
function sectionAt(doc, line) {
  for (let l = line; l >= 0; l--) {
    const m = /^\s*\[\s*([A-Za-z0-9_.\-]+)\s*\]/.exec(doc.lineAt(l).text);
    if (m) return m[1];
  }
  return "";
}

// Whether the end of `text` is inside a comment (`//` or `#` outside a string).
function inComment(text) {
  let quote = "";
  for (let i = 0; i < text.length; i++) {
    const c = text[i];
    if (quote) {
      if (c === "\\") i++;
      else if (c === quote) quote = "";
    } else if (c === '"' || c === "'") quote = c;
    else if (c === "#" || (c === "/" && text[i + 1] === "/")) return true;
  }
  return false;
}

// What is at the cursor: { part: "section" | "key" | "value", key, section, after } or null.
function where(doc, pos) {
  const text = doc.lineAt(pos.line).text.slice(0, pos.character);
  if (inComment(text)) return null;
  if (/^\s*\[[^\]]*$/.test(text)) return { part: "section" };
  const section = sectionAt(doc, pos.line);
  const eq = text.indexOf("=");
  if (eq < 0) return /^\s*[A-Za-z0-9_.\-]*$/.test(text) ? { part: "key", section } : null;
  return { part: "value", key: text.slice(0, eq).trim(), section, after: text.slice(eq + 1) };
}

function lookup(lang, section, key) {
  const s = (FILES[lang] || {})[section];
  return s ? s[key] || s["*"] || null : null;
}

function md(text) {
  const m = new vscode.MarkdownString(text);
  m.isTrusted = false;
  return m;
}

function keyItem(name, def) {
  const it = new vscode.CompletionItem(name, vscode.CompletionItemKind.Property);
  if (def.values.length) it.detail = def.values.map((v) => v.text).join(" | ");
  it.documentation = md(def.doc + (def.default ? `\n\nDefault: \`${def.default}\`` : ""));
  const choices = def.values.map((v) => v.text).join(",");
  it.insertText = new vscode.SnippetString(
    def.kind === "number" ? `${name} = \${1:${def.default || ""}}` : def.values.length ? (def.kind === "bool" ? `${name} = \${1|${choices}|}` : `${name} = "\${1|${choices}|}"`) : `${name} = "\${1:${def.example || ""}}"`
  );
  return it;
}

const completion = {
  provideCompletionItems(doc, pos) {
    const lang = doc.languageId;
    const at = where(doc, pos);
    if (!at || !FILES[lang]) return [];
    const items = [];
    if (at.part === "section") {
      for (const name of Object.keys(FILES[lang])) {
        const it = new vscode.CompletionItem(name, vscode.CompletionItemKind.Module);
        it.documentation = md((SECTION_DOCS[lang] || {})[name] || "");
        items.push(it);
      }
      return items;
    }
    if (at.part === "key") {
      const keys = FILES[lang][at.section];
      if (!keys) {
        // Before any known `[section]` header: offer the headers.
        for (const name of Object.keys(FILES[lang])) {
          const it = new vscode.CompletionItem(`[${name}]`, vscode.CompletionItemKind.Module);
          it.documentation = md((SECTION_DOCS[lang] || {})[name] || "");
          items.push(it);
        }
        return items;
      }
      for (const [name, def] of Object.entries(keys)) if (name !== "*") items.push(keyItem(name, def));
      return items;
    }
    // A value: the choices of this key.
    const def = lookup(lang, at.section, at.key);
    if (!def || !def.values.length) return [];
    const typed = at.after.trim();
    for (const v of def.values) {
      const it = new vscode.CompletionItem(v.text, vscode.CompletionItemKind.EnumMember);
      it.documentation = md(v.doc);
      if ((def.kind === "string" || (def.kind === "number" && !v.raw)) && !typed.startsWith('"') && !typed.startsWith("'")) it.insertText = `"${v.text}"`;
      items.push(it);
    }
    return items;
  },
};

const hover = {
  provideHover(doc, pos) {
    const lang = doc.languageId;
    const line = doc.lineAt(pos.line).text;
    if (inComment(line.slice(0, pos.character + 1))) return null;
    const sec = /^\s*\[\s*([A-Za-z0-9_.\-]+)\s*\]/.exec(line);
    if (sec) {
      const start = line.indexOf(sec[1]);
      const d = (SECTION_DOCS[lang] || {})[sec[1]];
      if (!d || pos.character < start || pos.character > start + sec[1].length) return null;
      return new vscode.Hover(md(`**[${sec[1]}]**\n\n${d}`), new vscode.Range(pos.line, start, pos.line, start + sec[1].length));
    }
    const kv = /^(\s*)([A-Za-z_][A-Za-z0-9_.\-]*)(\s*=\s*)(.*)$/.exec(line);
    if (!kv) return null;
    const def = lookup(lang, sectionAt(doc, pos.line), kv[2]);
    if (!def) return null;
    const keyStart = kv[1].length;
    if (pos.character >= keyStart && pos.character <= keyStart + kv[2].length) {
      let text = `**${kv[2]}**\n\n${def.doc}`;
      if (def.values.length) text += "\n\n" + def.values.map((v) => `- \`${v.text}\`: ${v.doc}`).join("\n");
      if (def.default) text += `\n\nDefault: \`${def.default}\``;
      return new vscode.Hover(md(text), new vscode.Range(pos.line, keyStart, pos.line, keyStart + kv[2].length));
    }
    // A value: explain the choice under the cursor.
    const m = /^["']?([A-Za-z0-9_]+)["']?/.exec(kv[4]);
    if (m && def.values.length) {
      const valueStart = keyStart + kv[2].length + kv[3].length;
      const wordStart = valueStart + kv[4].indexOf(m[1]);
      const choice = def.values.find((v) => v.text === m[1]);
      if (choice && pos.character >= valueStart && pos.character <= wordStart + m[1].length + 1) {
        return new vscode.Hover(md(`\`${choice.text}\`: ${choice.doc}`), new vscode.Range(pos.line, wordStart, pos.line, wordStart + m[1].length));
      }
    }
    return null;
  },
};

function activate(extContext) {
  const sel = [{ language: "aevium-config" }, { language: "aevium-manifest" }];
  extContext.subscriptions.push(
    vscode.languages.registerCompletionItemProvider(sel, completion, "=", '"', "["),
    vscode.languages.registerHoverProvider(sel, hover)
  );
}

module.exports = { activate, FILES, where, lookup, completion, hover };
