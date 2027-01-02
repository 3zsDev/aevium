# Aevium for VS Code

Language support for the Aevium programming language (`.av` files).

- **Syntax highlighting:** keywords, types, template strings with `${...}`, `class`/`declare`/`enum`, and `import ... from npm.x` / `py.x`.
- **Live diagnostics:** errors and warnings from the `av` compiler appear as you type, with notes, help and related locations. Clicking an error code runs `av explain`.
- **Compiler-backed editing:** hover (kind, type or signature, doc comment, where it is declared), rename (checked against the new name colliding, capturing or breaking the naming rule), find references across the project's files, the outline, workspace symbols (`Ctrl+T`), signature help and formatting come from the compiler's own language server (`av lsp`), so they always agree with the compiler. Without `av` they show the "could not find the compiler" message.
- **Web files:** web scripts (`.avw`) get everything `.av` files get, including hovers and completion for the browser bindings (`document.`, `Element`, `fetch`, ...). Pages (`.avp`) and styles (`.avs`) are plain HTML and CSS, so they open as HTML and CSS with VS Code's own support for them (completion, hovers, formatting, Emmet, color pickers), and show the compiler's errors as you type: a linked page, style or web script that does not exist or is outside the site's folder. They also show its warnings for styles no browser reads (an unknown property or value, a misspelled pseudo-class), and in a project made for an app (`[build] kind = "app"`) what the app does not draw and elements and attributes that do nothing. CSS completion includes every property the compiler knows, and pages complete the newest attributes (`command`, `closedby`, ...).
- **Project-aware web help** (added to the HTML and CSS help, from the `.avp`, `.avs` and `.avw` files of your workspace): in a page, `class="..."` and `id="..."` complete from the selectors of the project's styles, `href` and `src` complete with the project's styles, scripts, pages and images, and Ctrl+click on a class or id goes to its rule in the `.avs` (on a linked file name, to the file). In a style, `.class` and `#id` complete from the pages, Find All References lists the pages and the `document.find("#id")`-style calls (`find`, `querySelector`, `querySelectorAll`, `closest`) of scripts that use a selector, and a selector that no page or script uses gets an information hint (never a warning). In a web script, inside the string of those calls, `#id` and `.class` complete from the pages and Ctrl+click goes to the element in the page. The reading is tolerant and regex-level; it skips comments and strings.
- **Aevium Icons (file icon theme):** pick it under File Icon Theme (Ctrl+K Ctrl+T). It gives `.avp`, `.avs`, `.avw`, `.avc`, `.avm` and `.av` files their own icons by extension. This does not change the files' language: pages and styles still open as HTML and CSS. A file icon theme replaces the whole icon set, so with it selected every other file and folder shows a plain file or folder icon (VS Code has no way to fall back to another theme's icons: only the one selected theme is used). If you prefer your usual icons for everything else, keep your theme; `.av`, `.avm`, `.avc` and `.avw` then still show their own icons, but `.avp` and `.avs` show the HTML and CSS ones (an icon belongs to a language, and those two use the HTML and CSS languages).
- **Project files:** `control/package.avm` and `control/config.avc` are highlighted, with completion and hover for the known settings (`typing`, `memory`, `strict`, `division`, `float`, and `[package]` / `[dependencies]`).
- **Run commands:** the ▶ button in the editor title, plus `Aevium: Run File`, `Aevium: Run File (WebAssembly)` and `Aevium: Run File (Native)` in the command palette. See [Commands](#commands).
- **Debugger:** F5, the Debug button in the editor title, `Aevium: Debug File` (Ctrl+Alt+D) or the "Debug" lens above `main`. Breakpoints (also with a condition, and on function names), stepping into, over and out, the call stack with one thread per task, variables with their parts, watches, hovers and the Debug Console; the program runs in the interpreter (`av debug --dap`). While the program runs, a line typed in the Debug Console is its input (or set `"console": "integratedTerminal"` in the launch configuration).
- **Snippets:** `function`, `class`, `switch`, `for`, `forof`, `importpy`, `staticget`, `destructure`, `jsonparse`, and more.

## Changelog
- **0.32.0:** `invariant` at the start of a loop is coloured as a keyword, and the settings `contracts = "prove"` and `unproved` have help in `control/config.avc` (needs `av` 0.11.3).
- **0.31.0:** `requires`, `ensures` and `allocates nothing` after a function's signature are coloured as keywords, and the setting `contracts` has help in `control/config.avc`.
- **0.30.0:** warning W0019 at `fs.removeAll(path, true)`, which also deletes folders that `removeAll` otherwise refuses (needs `av` 0.10). Any error or warning can be hidden in the editor: quick fixes hide it on its line (`// av-ignore E0301`), in the file (`// av-ignore-file E0301`), in the project or everywhere (`aevium.hideProblems`). The status bar shows how many are hidden, and `av` still reports them when it builds.
- **0.29.0 (language 0.9):** `library.` is highlighted as an import source: every library that is not the language's own is imported from it (`from library.shapes`; before: `pkg.shapes`). The settings help for `control/package.avm` names language 0.9.
- **0.28.1:** the snippets write today's forms (methods with `function`, `|| Error`, `assertEq`, `toString`); *Run tests in this file* also stands over `testName` functions; *Aevium: Explain Error* asks for a code when none is under the cursor; two color settings describe what they color.
- **0.28.0:** app pages: warnings in styles and pages, the newest CSS properties and HTML attributes in completion (the CSS names also reach plain `.css` files). Web scripts may use `selectedOptions`, `complete`, `style.priority`, `style.names` and `webkitRelativePath` (needs the `av` that has them), and in an app project the modules a program has.
- **0.27.14:** the extension is open source: the Apache License 2.0, at [github.com/3zsDev/aevium](https://github.com/3zsDev/aevium). Files that import very much (such as the compiler's own) are checked to the end instead of being given up after 15 seconds; the status bar shows it, and says when a check failed.
- **0.27.13:** less memory and fewer runs: at most two `av analyze` at once, and only for the newest text of a file; a request you no longer wait for is cancelled in the server; a language server that ends by itself three times in ten minutes is not started again until later, and the reason is shown (for example that its memory was full: the variable `AEVIUM_LSP_MEMORY` sets the limit in MB, 4096 when not set). Find all references, rename and go to symbol may take up to three minutes in a large project (it was 30 seconds).
- **0.27.12:** the compiler of a trusted folder is its `bin/av` (`bin/av.exe` on Windows), where `bootstrap/build.sh` / `bootstrap\build.ps1` build it from the Aevium sources. The "could not find the compiler" message names the build script.
- **0.27.11:** a folder's own settings (`.vscode/settings.json`) no longer reach your global settings. The colours (`aevium.colors.*`, red operators, blue arrows) and the ligature setting that the extension writes to your user settings are worked out from your user settings only; the toggle commands start from your user value too.
- **0.27.10:** workspace trust. In a folder VS Code does not trust, the extension no longer starts a compiler found inside that folder or named by the folder's own settings, and Run / Test / Debug are off until the folder is trusted; links in hovers can only open the explanation of an error code. A trusted folder works as before.
- **0.27.9:** the debugger can launch arm64 programs (`"target": "arm64"` in a launch configuration, on an arm64 Linux computer). With the new `av`: a one-line edit in a large project that uses typed JSON with tasks, generic interfaces or `<const N>` is checked in a fraction of the time, and an error inside a chained comparison is shown once.
- **0.27.8:** chained comparisons (`0 <= i < n` means `0 <= i && i < n`) and grey text that swaps the two forms: after a chain the expanded form, after an `&&` of comparisons that could be a chain the chain; click the grey text, or use the light bulb ("Write as a chained comparison" / "Write as two comparisons"), to rewrite the code (`aevium.inlayHints.chainedComparisons`, on by default). Grey text at the end of a long block (`// function loadUsers`, `// for (const u of users)`; `aevium.inlayHints.blockEnds`, `aevium.inlayHints.blockEndsMinLines`, default 20 lines). Grey value after a constant the compiler can work out (`const LIMIT = 64 * KB` shows `= 65_536`; enum members show their numbers; `aevium.inlayHints.constantValues`).
- **0.27.7:** digit separators: numbers can be written `10_000` (language rule: a `_` only between two digits). New grey text: a `_` shown inside a long decimal number without one (`10000` reads as `10_000`; the file does not change; setting `aevium.inlayHints.numberSeparators`, on by default). New setting `aevium.format.numberSeparators` (off by default): Format Document writes the `_` into the file; the project's `[format] number_separators = true` in `control/config.avc` does the same for `av fmt` and for every editor.
- **0.27.6:** pages (`.avp`) and styles (`.avs`) show their errors while you type (the compiler's link checks, from `av lsp`). Hover on a class or an id in a page, a style or a web script says what it is, where it is declared (the element in the page, the rules in the style) and how many uses it has; hover on `<script src="x.avw">` lists what that script declares. Find All References and Rename work on classes and ids across `.avp`, `.avs` and `.avw` (selectors in `querySelector`, `getElementById`, `classList.add` ...); rename refuses a name that is taken or that a selector cannot say.
- **0.27.5:** the debugger of compiled programs takes 32-bit x86 code too: `"target": "x86"` debugs 32-bit code (`"arch"` left out or `"x86"`), `"arch": "x86_64"` 64-bit code.
- **0.27.3:** hovers on every kind of name now also say what it is and where it is declared (file and line), show the doc comment of fields, and cover type parameters, built-in types, type arguments and namespace aliases (`lib.f`, `text.f`). Find All References works on type parameters, namespace aliases and library functions, and also reads `.avw` files and the other files of the project (`control/package.avm`). Rename checks the program again with the new name and refuses, with the reason, when the name is taken where it would collide or capture, is a library name or a keyword, or breaks the naming rule (W0018); renaming a library name gives its own message. `Ctrl+T` finds declarations in the whole workspace.
- **0.20 to 0.27.2 (language 0.8 names):** hovers and completions show TypeScript's names for the built-in kinds: `length` and `size` as properties, `toUpperCase`, `toLowerCase`, `includes`, `replaceAll`, `codePointAt`, `forEach`, `some`, `every`; method signatures in hovers are camelCase (`isEmpty()`, `indexOf(...)`).
- **0.20 to 0.27.2 (language 0.7 names):** library names are camelCase: the grammar highlights `staticAssert`, `embedBytes`, `shaderSource`, `shaderBinary`, `target.pointerBits`; snippets write `assertEq`, `staticAssert` and a `toString` method; the web help no longer lists `find_all` (use `querySelectorAll`).
- **0.19.0:** highlighting for the low-level pieces of `raw` types: bitfields (`flags: u32 : 3`), big-endian field types (`u16be` ... `i64be`), `inline` before a field's type, `align(N)` after a type's name or a field's type, and typed pointers (`ptr<T>`). Hovers show each bitfield with its bits, and a `raw` type's `align`. No new `config.avc` keys.
- **0.18.0:** highlighting for `never` (a result type) and `fnptr<(A) => R>` / `fnptr(f)`, `extern const NAME: T = "sym"`, `shader vertex|fragment|compute(N) function`, `uniform` before a parameter of a shader stage, and `shaderSource` / `shaderBinary`; `x else throw Error("...")` and `x ?? throw ...` were already covered. Formatting (`av fmt`, also through `av lsp`) indents a line that goes on inside a bracket the line before opened once, also for text with broken tokens. No new `config.avc` keys since 0.16.0.
- **0.17.0:** highlighting for `if (comptime ...)`, the built-in `target` (`.name`, `.arch`, `.os`, `.pointerBits`, `.freestanding`), `asm(...)` as a built-in, and `select { ... }` written on one line in an expression (`const x = select { v from ch => v * 2, after 100 => 0 }`); the `= "c_name"` form of `extern` is covered by the tests. No new `config.avc` keys since 0.16.0.
- **0.16.0:** highlighting and snippets for `select { x from ch => ..., after ms => ..., closed => ... }`, `protected`, `usize`, `extern "library" stdcall function`, operator lines and `Self` in interfaces, `Cancelled` and `cancelled()`, plain object literals, and the `"use full ranges"` / `"use fast ranges"` lines; `config.avc` completion and hover for `full_ranges`, `[build] kind` and the `[app]` section; new projects suggest language `0.6`.
- **0.15.0:** Aevium Icons file icon theme; project-aware class/id/link completion, go to definition, references and unused-selector hints across pages, styles and web scripts.
- **0.14.0:** pages and styles open as HTML and CSS.

## Requirements

The `av` compiler must be installed. Either put it on your `PATH`, or set `aevium.compilerPath` to the full path of `av.exe`. In a trusted folder that builds the compiler itself (the Aevium repository: `sh bootstrap/build.sh`, on Windows `bootstrap\build.ps1`), the folder's `bin/av` (`bin/av.exe`) is used.

## Settings

| Setting | Default | Meaning |
|---|---|---|
| `aevium.compilerPath` | `av` | Path to the compiler |
| `aevium.checkOnType` | `true` | Re-check while typing (otherwise only on save) |
| `aevium.inlayHints.types` | `true` | Show the worked-out types in grey (`const total: integer = ...`, lambda parameters, loop variables) |
| `aevium.inlayHints.parameterNames` | `"all"` | Show parameter names before arguments: `"none"`, `"literals"` (only before literal values, in calls with several parameters) or `"all"` (not where the argument already has the parameter's name) |
| `aevium.inlayHints.numberSeparators` | `true` | Show a grey `_` inside long numbers where `av fmt` would write one; the file does not change |
| `aevium.inlayHints.chainedComparisons` | `true` | Show the other way to write a comparison in grey (`0 <= i < n` and `0 <= i && i < n`); click it to rewrite |
| `aevium.inlayHints.blockEnds` | `true` | Show in grey after the `}` of a long block what it closes |
| `aevium.inlayHints.blockEndsMinLines` | `20` | How many lines a block needs before `blockEnds` names it |
| `aevium.inlayHints.constantValues` | `true` | Show the value of a `const` that is worked out before the program runs, and the number of an enum member written without a value |
| `aevium.format.numberSeparators` | `false` | Format Document writes `_` into long numbers, even when the project does not set `[format] number_separators` |
| `aevium.hideProblems` | `[]` | Errors and warnings the editor does not show, by code, such as `["E0301", "W0011"]`: everywhere (user settings) or in one project (folder settings) |
| `aevium.inlineErrors.enabled` | `true` | Write the error or warning of a line after its code |
| `aevium.inlineErrors.show` | `"all"` | Which problems are written inline: `"all"` or `"errors"` |
| `aevium.inlineErrors.highlightLine` | `true` | Tint lines that have a problem |
| `aevium.inlineErrors.showCode` | `false` | Put the error code (E0301) before the inline message |
| `aevium.inlineErrors.showHelp` | `true` | Add the compiler's suggestion to the inline message |
| `aevium.inlineErrors.maxLength` | `140` | Longest inline message, in characters; longer ones are cut |
| `aevium.operators.red` | `false` | Color operators red |
| `aevium.operators.functionArrows` | `false` | Color `=>` like a keyword instead of like an operator |
| `aevium.operators.combine` | `false` | Draw operators of several characters as one symbol (`<=` as `≤`); the file keeps the normal characters |
| `aevium.operators.combineStyle` | `"auto"` | How they are drawn: `"auto"` (font ligatures if the font has them, else symbols), `"font"` or `"symbols"` |
| `aevium.operators.symbols` | `{}` | Your own symbols for the `symbols` style, such as `{ "==": "=" }`; an empty string leaves an operator as written |
| `aevium.operators.revealOnCursorLine` | `true` | With the `symbols` style, show the real characters on the line you edit |
| `aevium.codeLens.enabled` | `true` | Show Run and Debug above `main`, and Run tests in this file above the first test function (`testName`) |
| `aevium.statusBar.enabled` | `true` | Show the number of errors and warnings of the file in the status bar |
| `aevium.colors.enabled` | `true` | Use the colors below (in `.av` files only); off: your theme's colors |

Each color is a setting `aevium.colors.<name>`. An empty value keeps your theme's color.

| Name | Default | What it colors |
|---|---|---|
| `keyword` | empty | `function`, `const`, `let`, `class`, `declare`, `static`, `new`, `this` |
| `controlKeyword` | empty | `if`, `else`, `for`, `while`, `switch`, `case`, `return`, `try`, `catch`, `throw`, `import`, `from` |
| `function` | empty | function names |
| `method` | empty | method names |
| `typeName` | empty | names of classes, enums, interfaces and type parameters where declared or used as values |
| `type` | `#7EE2A8` | types in type annotations |
| `parameter` | `#C4B5FD` | parameters of functions and lambdas |
| `variable` | empty | variables declared with `let` |
| `constant` | `#4FC1FF` | variables declared with `const` |
| `property` | empty | fields of objects |
| `enumMember` | empty | enum variants |
| `namespace` | empty | imported modules |
| `string` | empty | strings |
| `escape` | empty | escapes inside strings (`\n`) |
| `number` | empty | numbers |
| `boolean` | empty | `true`, `false` and `null` |
| `comment` | empty | comments |
| `docComment` | empty | documentation comments |
| `operator` | empty | operators; when empty, `aevium.operators.red` decides |
| `operatorRed` | `#F14C4C` | the red of `aevium.operators.red` |
| `arrow` | empty | the `=>` of functions and lambdas |
| `punctuation` | empty | the `.` of member access, and `${` `}` in template strings |

## Commands

| Command (`Aevium: ...` in the command palette) | Does |
|---|---|
| Run File (Ctrl+Alt+R) | run the file |
| Run File (WebAssembly), Run File (Native) | run it built for that target |
| Debug File (Ctrl+Alt+D) | run it in the debugger |
| Run Tests in This File (Ctrl+Alt+T) | `av test` on the file |
| Explain Error Code | show what an error code means; the link on an error code in a hover runs it |
| Toggle Red Operators | turn `aevium.operators.red` on or off |
| Toggle Combined Operators | turn `aevium.operators.combine` on or off |
| Toggle Inline Errors | turn `aevium.inlineErrors.enabled` on or off |
| Toggle Inlay Hints | turn the grey hints on or off |
| Open Settings | the settings of this extension |
