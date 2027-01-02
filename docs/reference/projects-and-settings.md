# Projects and settings

> **In short.** A single `.av` file is a complete program. A *project* is a folder with a
> `control/` folder holding two plain-text files: `package.avm` (what the project is: name,
> version, language version, entry file, dependencies) and `config.avc` (how its code is read:
> `typing`, `strict`, `division`, `float`, `memory`, `overflow`, `full_ranges`, `warnings`; how it is built:
> `target`, `output`, `mode`; how `av fmt` lays it out: `indent`, `line_width`). `av new name`
> makes one; `av init` sets one up in the folder you are in. A single file can choose its own
> language settings with first lines such as `"use static"` or `"use exact division"`.

**On this page**

- [A project folder](#a-project-folder)
- [The format of the control files](#the-format-of-the-control-files)
- [`package.avm`](#packageavm)
- [Packages from git: the lock file and the store](#packages-from-git-the-lock-file-and-the-store)
- [Environments: npm and Python packages](#environments-npm-and-python-packages)
- [`config.avc`: the language settings](#configavc-the-language-settings)
- [First-line settings for one file: `"use ..."`](#first-line-settings-for-one-file-use-)
- [Which setting applies where](#which-setting-applies-where)
- [Language versions and `av fix`](#language-versions-and-av-fix)
- [Settings the compiler cannot follow](#settings-the-compiler-cannot-follow)
- [The older `aevium.toml`](#the-older-aeviumtoml)

## A project folder

`av new demo` makes:

```text
demo/
    control/
        package.avm     what the project is
        config.avc      how its code is read (every setting, with its default and an explanation)
    src/
        main.av         where the program starts
        greet.av        an example module
    tests/
        greet_test.av   an example test (`av test` runs it)
    .gitignore
    README.md
```

Inside the folder (or any folder below it), `av run`, `av build`, `av check` and `av test` work
without a file name: they use the project's entry file and its `tests/` folder
([tools](tools.md)). A file anywhere in the project is read with the project's settings: `av`
looks for `control/` in the file's folder and the folders above it.

## The format of the control files

Both files are made of `[section]` lines and `key = value` lines. Text values are in double
quotes; `true` and `false` are written bare. `//` (or `#`) starts a comment that runs to the end of
the line. Blank lines are ignored.

## `package.avm`

```text
[package]
name = "demo"
version = "0.1.0"               // the version of this project
language = "0.9"                // the version of the Aevium language the code is written in
entry = "src/main.av"           // the file `av run` starts when you name none

[dependencies]
shapes = "../shapes"            // another project, by folder: import { area } from library.shapes
colors = { git = "https://example.org/someone/colors", version = "1.2" }   // from a git host
```

| Key | Meaning | Default |
|---|---|---|
| `[package] name` | the project's name | |
| `[package] version` | the project's own version (any text) | |
| `[package] language` | the Aevium language version the code is written for ([below](#language-versions-and-av-fix)) | (no check) |
| `[package] entry` | the file `av run` starts | `src/main.av` |
| `[dependencies] name = "folder"` | another Aevium project used as `library.name` ([modules](modules-and-imports.md#packages-other-aevium-projects)) | |
| `[dependencies] name = { git = "https://...", version = "1.2" }` | a package from a git host, the newest `1.x.y` from 1.2.0 ([below](#packages-from-git-the-lock-file-and-the-store)) | |

## Packages from git: the lock file and the store

A package is a project in a git repository on any git host (GitHub, GitLab, Codeberg, a server of
your own) that can be read over `https://`. Its versions are its tags `vMAJOR.MINOR.PATCH`
(`v1.2.3`; other tags are ignored), and its code starts at `src/lib.av`, as for a folder package.
Publishing a version is pushing such a tag; nothing is built or uploaded.

| Command | What it does |
|---|---|
| `av install https://host/someone/colors` | adds `colors = { git = "...", version = "<newest>" }`, fetches it and what it uses, writes the lock |
| `av install https://host/someone/colors@1.2` | the same with `version = "1.2"` |
| `av index https://host/team/index` | sets your package index (a git repository with `names/<name>` files; `av index` shows it, `av index clear` removes it) |
| `av search color` | lists the names in your index that contain the word (any case), sorted, each with its description line; no match: `Nothing found ...`, exit 0; no index set: says how to set one, exit 1 |
| `av install colors` / `av install colors@1.2` | looks `colors` up in your index, says which address it is, then does what `av install <address>` does |
| `av fetch` | gets exactly the versions of the lock into the store (what CI runs) |
| `av update` / `av update colors` | moves every package (or only `colors`) to the newest version `package.avm` allows; rewrites the lock |
| `av remove colors` | takes it out of `package.avm` and the lock |

The name is the last part of the address (without `.git`; `-` and `.` become `_`): `library.colors`.
An address with `://` is a package from git. A bare name (`av install colors`) is always looked up in
your index; `av install npm:lodash` is an npm package (for programs built to JavaScript).

**The index.** An index is a git repository read at its `HEAD`; the package `colors` is the file
`names/colors` (names: lower-case letters, digits, `_`, not starting with a digit). Line 1 is the
address (`https://` as for `av install`; at most 500 characters, no spaces, no `@`), line 2 an optional
description (at most 200 characters, no address). A file over 1024 bytes, an empty one, one with
control characters or more than two lines is refused. An entry whose name the package tool will not
write (`aux`, `con`, `nul`, ...: Windows device names) is left out of the index; the rest works. Your index is the address in `.index` in the
package store folder (set it with `av index <address>`); there is no default. After the lookup the
address is written to `[dependencies]`; the lock, `av fetch`, `av update` and builds never read the
index.

**Versions.** `version = "1.2"` means the newest `1.x.y` at or above 1.2.0; `"1"` any 1.x.y;
`"1.2.3"` 1.2.3 or a newer 1.x.y. For a 0.x version the second number is the one that must stay:
`"0.3"` is a 0.3.x, and `"0.0.4"` exactly 0.0.4. The packages of packages are followed (from their
own `[dependencies]`; a package from git can only use packages from git). A build has one version
of each package: the newest that every user of it allows. When two need versions that do not fit
together, nothing is changed and the error names both:

```text
error: package `util` is needed in two versions that do not fit together: `app` needs 2.x from 2.0.0 (version = "2") and `colors` needs 1.x from 1.1.0 (version = "1.1"); a build has one version of each package
```

**The lock file**, `control/package.lock`, is written by `av install`, `av update` and `av remove`.
It has a section for every package, also those of packages, with the address, the exact
version, the commit, and the hash of its files. Keep it with the code: with it, every computer
builds with the same files.

```text
[colors]
git = "https://example.org/someone/colors"
version = "1.2.3"
revision = "4649aa9700619f94cf9c66876e9549d83420e16c"
hash = "sha256:0f6b1c..."
```

The hash is SHA-256 over every file of the package, sorted by its path relative to the package
(with `/`, compared byte by byte), each as the path, a zero byte, its length in decimal, a zero
byte and its contents exactly as stored (no line endings are changed; file modes and empty
folders do not count).

**The store.** Fetched packages are kept outside the project, in `.aevium/packages/` in your home
folder (`AEVIUM_PACKAGES` names another folder), one folder per name, version and hash, which is
never changed. `av build`, `av run`, `av check` and `av test` use the version of the lock and check
its files against the hash every time; a changed file stops the build:

```text
error: the files of package `colors` 1.2.3 in the package store (`...`) do not match `control/package.lock`: they were changed after the fetch
```

A build fetches only a locked package that is not in the store yet (exactly as locked); it never
changes a version. A package in `package.avm` but not in the lock, or no longer fitting it, stops
the build with the `av update <name>` to run. The editor never fetches.

**What is checked.** A package is data: fetching never runs anything from it (no build scripts,
no hooks). Only `https://` addresses are used (plain `http://` only to this computer), and a
redirect only to `https://`. Every git object is checked against its SHA-1, and the pack against
its own. Names in the package are checked: no `..`, no `/`, `\` or `:`, no control characters, no
`.git`, no names Windows keeps for devices (`con`, `nul`, ...), no two names that differ only in
case; symbolic links and submodules are left out (and named). Sizes are bounded: an answer of the
server at most 128 MiB, a file 64 MiB, a package 256 MiB and 50000 files.

**What the hash does and does not protect against.** Once a version is in the lock, a later fetch
(another computer, CI, a fresh store) gets exactly the same files or stops: a moved tag, a
changed host, or someone between you and the host cannot change them (`av fetch` also says when
the tag names another commit than the lock). The first fetch of a version (`av install`, `av update`)
trusts the host and the TLS connection to it: the hash cannot tell whether that code is good.
Read what you add, and review the lock file's changes like code.

**Limits.** An address is `https://` (plain `http://` only to this computer), in `package.avm` and in the lock alike. One
project's packages, with theirs, may be 500 with 2048 MiB of files together; `AEVIUM_MAX_PACKAGES` and
`AEVIUM_MAX_PACKAGES_MB` in the environment set other limits.

**Transport.** `av` speaks git's own HTTP protocol (a shallow fetch of the one tag); no `git`
program is needed. The servers must support TLS 1.3 (the large hosts do). The fetching code is
part of `av`: nothing has to be built before the first fetch, and a small package takes a few
seconds.

## Environments: npm and Python packages

`av install` (short: `av i`) installs every kind of package. The word says which kind:

| Word | Kind | Recorded in |
|---|---|---|
| `colors`, `colors@1.2`, `https://host/someone/colors[@1.2]` | an Aevium package (from your index, or by address; [above](#packages-from-git-the-lock-file-and-the-store)) | `[dependencies]` of package.avm, `control/package.lock` |
| `npm:lodash`, `npm:lodash@4`, `npm:@types/node@~22.1` (no ranges with `^ < > =`, no folders or addresses) | an npm package, for `import ... from npm.lodash` | the project's `package.json` and `package-lock.json` (npm's own) |
| `pylib:requests`, `pylib:requests@2.32.3`, `pylib:requests[socks]` | a Python package (from PyPI, with pip), for `import ... from py.requests` | `[pylib]` of package.avm (`requests = "2.32.3"`, the exact version installed) and `control/pylib.lock` |

Words of every kind can be mixed in one command. `av remove` takes the same words (without a version).
`av add`, the older name, only says to use `av install`.

**Where packages go.** By default into the *project's environment*, made on first use:

```text
demo/
    .aevium/env/python/     the project's Python packages: a venv (`python -m venv`)
    node_modules/           the project's npm packages (npm's own place)
    control/pylib.lock      every package of the venv at its exact version, with the hashes of its files
```

`av new` puts `.aevium/` into `.gitignore`: the environment is made again from the files in `control/`.
An `.aevium/env/python` that `av` did not make on this computer (it came with the project's files) is never used by
`av install`, `av remove` and `av fetch`: they delete it and make it again from the lock. (`av` notes the ones it made in
`.aevium/made/` of your home folder.)
`--global` installs into the *shared environment* instead, `.aevium/env/` in your home folder (a venv in
`python/`, npm packages in `node_modules/`, Aevium packages listed in its own `control/package.avm` and lock);
`--project` is the opposite. A package installed with `--global` is not written into the project. Outside a
project, `av install` needs `--global` (or the setting below).

**The setting.** Which one is the default:

```text
[packages]
install = "global"          // "project" (the default) or "global"
```

in the project's `control/config.avc` (for that project), or in `~/.aevium/settings.avc` (yours, for every
project and outside them; the same format). `--global` / `--project` on the command line win, then the
project's setting, then yours.

**When a program runs** (`av run`, `av test`), it finds packages in the project's environment first, then in
the shared one: Python runs from the project's venv when there is one (the shared venv's packages come after
its own), else from the shared venv, else from the standalone Python below, else the computer's `python3` /
`python`. `AEVIUM_PYTHON` still names the Python to use when it is set. An Aevium package the project does not
list is looked up in the shared environment's `control/package.avm`. An npm package installed with `--global`
is found by programs that `av run` starts (Node 20.6 or later: a loader hook that `av` writes next to the
program); a program built with `av build -t js` and started by hand finds only the `node_modules` above it.

**`av fetch`** makes the project's environment on another computer: the Aevium packages of the lock, and a
venv with exactly the packages of `control/pylib.lock` (without the lock: the versions of `[pylib]`, and the lock is
written). The lock has a line `name==version --hash=sha256:...` for each package, with the hash of every file that
version has on PyPI; pip installs only files with those hashes, so a package that was changed since is refused. A line
that is not written so stops `av fetch` (pip would take options from it). With another package index the lock has only
the hash of the file pip took on your system: it then works on systems that get the same files. The
npm packages come from `package-lock.json`, when the project has one and `node_modules` is missing or older.

**What an installation runs.** Packages run no code of their own when `av install`, `av remove` and `av fetch` work with
them, unless you allow it. Aevium packages have no way to. npm runs without install scripts (`--ignore-scripts`), also those of
the project's own `package.json`; pip takes only ready files (wheels, `--only-binary :all:`), also for what it needs to build
another. Most packages work so. When one wants more, `av` names it and says what to do:

```text
av install --scripts npm:esbuild        // its install scripts run, and only its
av install --scripts pylib:oldthing     // pip builds it from its source
```

The project remembers it in `control/package.avm` (`av remove` takes the line out with the package; with `--global` it is noted in
your home folder only):

```text
[scripts]
npm:esbuild = true
pylib:oldthing = true
```

`av fetch` then does the same on another computer and says so. The lines of somebody else's project count only when you say so
once on your computer: until then `av fetch` stops, names the packages and asks for `av fetch --scripts`. (What you allowed is
noted in `.aevium/made/` of your home folder.) Allowing a package means its code runs as you, with your files. And a package's
code runs in any case when a program that imports it runs, or when you start the Python of the environment yourself.

**No Python or Node on the computer.** `av install pylib:...` needs a Python 3 that can make a venv; `av
install npm:...` needs npm. When there is none (`AEVIUM_PYTHON` not set, no `python3` / `python` on the PATH that
starts and has `venv` and `ensurepip`; no `npm`), `av` downloads a standalone one once, says so and how big it
is, and keeps it in your home folder:

| | Version | From | Into | Size |
|---|---|---|---|---|
| Python | 3.14.11 | python-build-standalone 20261215 (`install_only`), github.com/astral-sh | `~/.aevium/python/3.14.11/` | 23 to 65 MB |
| Node.js (with npm) | 24.24.0 LTS | nodejs.org/dist | `~/.aevium/node/24.24.0/` | 32 to 56 MB |

These versions change with new versions of `av`. An environment keeps the Python it was made with: to move it, delete
`.aevium/env/python` and run `av fetch`.

Each build is pinned with its SHA-256 (from the release's own list of sums) for Windows (x86-64; Windows on
ARM gets the x86-64 Python, and its own Node), Linux and macOS (x86-64 and ARM64). The archive is checked
before anything is unpacked; one with another hash is deleted and nothing is installed:

```text
error: cpython-3.14.11+20261215-x86_64-pc-windows-msvc-install_only.tar.gz does not have the SHA-256 `av` expects (39653187...; it has 2c26b46b...): it was deleted and nothing was installed
```

The download uses `curl` where there is one (Windows 10 and later, macOS, most Linux), else `av`'s own HTTPS
client; only `https://` addresses are followed. On a computer without Internet access, put the archive (the
file name in the message) into a folder and set `AEVIUM_DOWNLOADS` to that folder: `av` takes it from there
and checks it the same way. The standalone Python is used only for venvs and programs `av` runs; nothing is
added to the PATH.

## `config.avc`: the language settings

The settings for how code is read go under `[language]`; how it is built under `[build]`; how
`av fmt` lays it out under `[format]`. Each is shown with its default. `av new` writes every one
of them, with an explanation, so the file is the list of what can be chosen.

| Setting | Values | Meaning |
|---|---|---|
| `typing` | `"dynamic"` (default), `"static"` | With `"static"`, every `let`, `const`, `=>` parameter, loop variable and part of a pattern must have its type written (error E0390 / E0392). With `"dynamic"`, the compiler works types out. Either way every type is checked before the program runs ([types](types.md#static-and-dynamic-typing)). [`av fix --static`](tools.md#av-fix---static) writes the types into existing code and sets this to `"static"`. |
| `strict` | `false` (default), `true` | A type fits an interface only when it names it (`implements`) ([classes](classes.md#strict-mode-implements)). |
| `division` | `"whole"` (default), `"exact"` | What `/` gives for two whole numbers: `7 / 2` is `3`, or `3.5` ([numbers](numbers.md#number-settings-exact-division-single-floats)). |
| `float` | `"double"` (default), `"single"` | What a number written with a fraction, like `1.5`, is when nothing else decides: a 64-bit `number`, or a 32-bit `f32`. |
| `memory` | `"safe"` (default), `"manual"` | With `"safe"`, `internal.mem`, `Type.at(address)`, `asm(...)` and `extern function` are refused (error E0393): a mistake with them can damage memory silently. `"manual"` allows them, for drivers, kernels and hardware ([low-level](low-level.md)). |
| `overflow` | `"wrap"` (default), `"check"` | What a sized whole number (`u8`, `i32`, `u64`, ...) does when a result of `+`, `-`, `*`, `/` or unary `-` does not fit: wrap around as the machine does (a `u8` 250 + 10 is 4), or stop the program with `integer overflow: 250 + 10 does not fit in u8`, the same on every target ([numbers](numbers.md#checked-overflow)). |
| `contracts` | `"force"` (default), `"prove"`, `"requires"`, `"ignore"` | Which rules the program checks while it runs: all (`requires`, `ensures`, `invariant`), those that `av build` cannot prove, only `requires`, or none, with nothing of them in the program. `av test` always checks all ([contracts](contracts.md)). |
| `unproved` | `"check"` (default), `"error"` | What a rule is that `contracts = "prove"` cannot prove: checked while the program runs and listed by the build, or an error ([proofs](contracts.md#rules-that-are-proved-prove)). |
| `full_ranges` | `false` (default), `true` | Language 0.6. With `true`, an inclusive range (`a..=b`) that ends at the largest `integer` (9223372036854775807) ends properly on every target; off, such a loop never ends in native code (the counter wraps around). The loop then tests for its last value in every round, so `..=` loops are slower, and each build says so once (warning W0013). A loop over a range with a `step` (`a..b step s`, `a..=b step s`) is covered too: it ends properly at either end of `integer`, and makes no array of the numbers first. |
| `warnings` | `"show"` (default), `"error"`, `"hide"` | What a warning does in `av run`, `av build` and `av check`: printed (the program still runs), treated like an error (nothing runs or is built), or not printed. |

| `[build]` setting | Values | Meaning |
|---|---|---|
| `target` | `"interp"`, `"js"`, `"wasm"`, `"wasi"`, `"native"`, `"x86"`, `"arm64"`, `"thumb"`, `"riscv"`, `"circuitpython"`, `"python"` | What `av run` and `av build` use when no `-t` is given. (Not set: `av run` interprets, `av build` uses the own backend for this computer (`-t js` writes JavaScript); `"interp"` applies to `av run` only.) |
| `output` | a folder (default `"dist"`) | Where `av build` writes when no `-o` is given, relative to the project folder: a folder inside it (an absolute path or `..` is refused, and so is a folder that is a symbolic link leading out of the project; `-o` names any folder). |
| `mode` | `"debug"` (default), `"release"` | How native code is compiled: `"release"` optimizes harder (`-O3`; whole-program optimization with MSVC), for faster programs and slower builds. Every check of the language (bounds, null, division by zero, overflow when checked) stays on in both. `--release` / `--debug` choose for one command. `--debug` on the command line also makes the program ready for an outside debugger (`#line`, debug information, little optimization: [debugging](debugging.md#outside-debuggers-gdb-lldb-visual-studio)); `mode = "debug"` here is the fast build of every day. The other targets build the same either way. |
| `kind` | `"site"` (default), `"app"` | What a page (`.avp`) makes: a web site, or with `"app"` an [app](apps.md) shown by Aevium's own engine, as if `--app` were given to `av run`, `av build` and `av check`; `--web` makes the site anyway. (An app's `fetch("/...")` goes to `server` under `[app]`: `server = "http://localhost:8080"`.) |
| `circuitpython` | a whole number such as `"10"` | The major version of CircuitPython on the board `-t circuitpython` builds for: it picks the `.mpy` libraries written to `lib/` next to `code.py` ([board libraries](circuitpython.md#libraries-on-the-board)). The drive's `boot_out.txt` wins; not set: the newest version the bundle has. |

| `[format]` setting | Values | Meaning |
|---|---|---|
| `indent` | 1 to 16 (default 4), or `"tab"` | Spaces per level of indentation for `av fmt`. |
| `line_width` | 20 to 1000 (default 100) | `av fmt` lists the lines longer than this (it never splits or joins lines). Not set: nothing is listed. |
| `number_separators` | `false` (default), `true` | With `true`, `av fmt` writes `_` into long decimal numbers: a whole-number part of 5 or more digits is grouped by three from the right (`10000` becomes `10_000`, `1234567.25` becomes `1_234_567.25`, `1_0000` becomes `10_000`; `1000` stays). Digits after the point, exponents, hexadecimal / binary / octal numbers and the `n` of a `bigint` are never touched. Off, `av fmt` leaves numbers as written. The VS Code extension has the same choice for Format Document (`aevium.format.numberSeparators`), and shows the `_` as grey text where it is off (`aevium.inlayHints.numberSeparators`). |

Three more sections of `config.avc` belong to one kind of work each:

| Section | Keys | Described in |
|---|---|---|
| `[app]` | `width`, `height`, `min_width`, `min_height`, `resizable`, `title`, `console`, `server` | [apps: the window](apps.md#the-window) |
| `[firmware]` | `board`, `cpu`, `flash`, `ram`, `heap`, `stack`, `interrupts`, `optimize`, `ram_functions`, `early_console`, `link` | [firmware](firmware.md) |
| `[packages]` | `install` | [environments](#environments-npm-and-python-packages) |
| `[scripts]` (in `package.avm`) | `npm:<name>`, `pylib:<name>` | [what an installation runs](#environments-npm-and-python-packages) |

```text
[language]
typing = "static"
division = "exact"
overflow = "check"

[build]
target = "native"
mode = "release"

[format]
indent = 2
```

## First-line settings for one file: `"use ..."`

A file can choose a setting for itself with a line made of just a string, at its very top
(before any other code; several such lines may follow each other). Each has an opposite, so a file
can also undo a project setting:

| First line | Same as |
|---|---|
| `"use static"` | `typing = "static"` |
| `"use dynamic"` | `typing = "dynamic"` |
| `"use strict"` | `strict = true` |
| `"use exact division"` | `division = "exact"` |
| `"use whole division"` | `division = "whole"` |
| `"use single floats"` | `float = "single"` |
| `"use double floats"` | `float = "double"` |
| `"use manual memory"` | `memory = "manual"` |
| `"use safe memory"` | `memory = "safe"` |
| `"use checked overflow"` | `overflow = "check"` |
| `"use wrapping overflow"` | `overflow = "wrap"` |
| `"use full ranges"` | `full_ranges = true` |
| `"use fast ranges"` | `full_ranges = false` |

```aevium
"use exact division"
"use static"

const half: number = 7 / 2
print(half, div(7, 2))
```

```text
3.5 3
```

Put them at the top, where readers look for them. (Today the compiler also obeys such a line
further down the file, at the top level, and then applies it to the whole file. A string that is
not exactly one of these lines is an ordinary expression and does nothing.)

### Lines for the whole program: `"use stack"` and `"use heap"`

Two first lines size the program's memory rather than choose how a file is read. A command-line
option does the same and wins over the line:

| First line | Option | What it sets |
|---|---|---|
| `"use stack 1G"` | `--stack 1G` | the stack of the main task, from `1M` to `16G` |
| `"use heap 64M"` | `--heap 64M` | the heap of a freestanding program ([low-level](low-level.md)) |

`"use stack"` is for programs that recurse very deeply, such as a parser that calls itself once
per nesting level. Without it, recursion stops with `stack overflow (too much recursion)` at
the depth each target allows by default (about 20000 calls on the interpreter). With it, the
limit follows the size; running out still gives the same panic. The line goes in the file you
run or build; in a file that another file imports it is an error (E0394), because the stack
belongs to the whole program. Tasks keep their own stacks.

```aevium
"use stack 1G"

function depth(n: integer): integer => if (n == 0) { 0 } else { 1 + depth(n - 1) }
print(depth(100000))
```

```text
100000
```

It works for the interpreter, `-t native`, `-t x86` and `-t arm64` on Linux, Windows and macOS. For
WebAssembly, JavaScript, shared libraries, kernels and firmware it is an error: the engine, the
browser or the boot code sizes those stacks (firmware: `stack` under `[firmware]`).

## Which setting applies where

- A file uses the project's `config.avc`, changed by its own first lines.
- Settings belong to the file the code is **written** in. A function from a file with exact
  division divides exactly even when a file with whole division calls it; a value imported from
  a static file is just a value.
- A file outside any project uses the defaults and its own first lines.
- The `--strict` option of `av` turns `strict` on for one run ([tools](tools.md)).

This project shows it: its settings say exact division, and `main.av` turns it off for itself.

```text file=calc/control/config.avc
[language]
division = "exact"
```

```aevium file=calc/src/half.av
export function half(n: integer): number => n / 2
```

```aevium name=calc/src/main.av
"use whole division"
import { half } from "./half.av"

print(7 / 2, half(7))
```

```text
3 3.5
```

## Language versions and `av fix`

`language = "0.9"` in `package.avm` says which version of the language the code was written for.
When the language changes in a way that affects old code, its version goes up, and `av fix`
updates a project:

- A project written for an **older** version still compiles (the old spellings keep working where
  possible), with warning W0011, which lists what changed and suggests `av fix`.
- `av fix --check` lists the changes it would make without writing anything; `av fix` makes them
  (and updates the `language` line).
- A project written for a **newer** version than this `av` knows is error E0420: update `av`.

What 0.2 changed from 0.1: the two control files replace `aevium.toml`; the settings moved under
`[language]`; the built-in library is imported as `internal.` instead of `std.`; raw memory,
placed objects, assembly and outside code need `"use manual memory"`.

What 0.3 changed from 0.2: `private` and `public` are keywords (a project recorded as older
still reads them as names until `av fix` renames those names to `private_` / `public_`; check
by hand where such a name is also used outside Aevium, as a JSON key or a member of a JavaScript
or Python value); named arguments are evaluated in the order they are written (`av fix` lists
each call where that changes the order, to be looked at by hand). Default values of fields,
`readonly`, getters and setters, `abstract` and `override` are new and change no old code.

What 0.4 changed from 0.3:

- `for (x in xs)` is deprecated (warning W0012); `av fix` rewrites `in` to `of`.
- A name declared twice in the same block is an error (E0323); `av fix` lists each place.
- With static typing, loop variables and the parts of a pattern need their types written
  (E0390); `av fix` lists each place.
- `==` and `!=` compare `define` objects and arrays by their content (before: whether they are
  the same object), and `includes` / `indexOf` agree; `av fix` lists each comparison to be
  looked at.
- A type's `toString()` method is what `print`, template strings and `string(x)` show; `av fix`
  lists each place where that changes the output.
- New, changing no old code: whole numbers where a `number` is expected, `defer`, `operator`
  methods, `T || Error` results with `?` and `else`, the settings `overflow`, `warnings`,
  `[build]` and `[format]`.

Until `av fix` has run, a project recorded as 0.3 or older keeps the old rules: no E0323, no new
E0390, and `==` on objects and arrays still means "the same one".

What 0.5 changed from 0.4:

- A type's `toString()` is also what is shown for its objects inside printed arrays, maps,
  sets, tuples, other objects, enum cases and `T || null`, for interface values and type
  parameters whose interface declares it, and for objects of a child class held as the parent;
  `av fix` lists each place where that changes the output.
- A method of a `value class` type that changes its value cannot be called on a constant (a
  `const`, a parameter, a loop variable) (E0441; before, the constant changed); `av fix` lists
  each place.
- `for (ref x of ...)` needs an array that is kept somewhere: an array made for the loop, such as
  `m.values()`, is error E0431 (the changes were lost); `av fix` lists each place. New, changing
  no old code: `for (ref v of m)` over the values of a map.
- With static typing, a `comptime const` needs its type written, like any `const` (E0390); `av
  fix` lists each place.
- New, changing no old code: a block with `defer` gives its last expression as its value.

A project recorded as 0.4 keeps the 0.4 rules until `av fix`: none of the errors above, and
`toString()` only for an object printed on its own.

What 0.6 changed from 0.5:

- `channel.tryReceive()` never waits: `null` when nothing is there right now (before, it waited
  while the channel was open); `av fix` lists each call.
- A range whose start and end are numbers written out and whose start is above its end, without
  `step` (`10..0`), is error E0961 (before, it ran zero times); `av fix` lists each place.
- New, changing no old code: plain object literals where the type is known (`{ x: 1, y: 2 }`),
  `protected`, `...rest` in object patterns, enums in JSON, and the setting `full_ranges`.

A project recorded as 0.5 keeps the 0.5 behaviour of both until `av fix`.

```text
$ av fix --check
Checking how `demo` would be updated from language 0.1 to 0.9 (nothing is written):

language 0.1 -> 0.2: control/package.avm + control/config.avc replace aevium.toml; settings go under [language] (typing, strict, division, float, memory); the built-in library is imported as `internal.` (`std.` still works); raw memory, placed objects, assembly and outside code need "use manual memory"
    aevium.toml -> control/package.avm (what the project is) + control/config.avc (how its code is read)
    control/package.avm: language = "0.2"

language 0.2 -> 0.3: `private` and `public` are keywords (members of a class or `define` can be `private`); named arguments are evaluated in the order they are written, no longer in the order of the parameters
    control/package.avm: language = "0.3"

language 0.3 -> 0.4: `for (x of xs)` is the one spelling of a loop over items (`in` still works, with a warning); a name declared twice in the same block is an error; `==` compares `define` objects and arrays by their content; with static typing, loop variables and the parts of a pattern need their types written; `defer`, `operator`, `to_string()` and the `T or Error` results are new
    src/main.av: `in` -> `of` (line 4)
    control/package.avm: language = "0.4"

language 0.4 -> 0.5: `to_string()` gives the text of objects inside printed arrays, maps, tuples, objects and `T | null` too, and of interface values; a method that changes its object cannot be called on a `const` value of a value type; `for (ref x of ...)` needs an array that is kept somewhere (and works on maps); with static typing, a `comptime const` needs its type written like any `const`
    control/package.avm: language = "0.5"

language 0.5 -> 0.6: `try_receive()` never waits (`null` when nothing is there right now); a range whose constant start is above its constant end needs `step -1`; plain object literals, `protected`, `...rest` in object patterns, enums in JSON and the `full_ranges` setting are new
    control/package.avm: language = "0.6"

language 0.6 -> 0.7: one spelling for each thing: `from internal.x` (not `std.` / `module.`), `npm.` / `py.` (not `js.` / `python.`), `&&` `||` `!` (not `and` `or` `not`), the parts of a type joined with `||` (`integer || Error`, `string || null`), the type names `integer number boolean string any u8` and the conversions `integer()` `number()` `string()` (not `int i64 float f64 double bool str dyn byte`), `function` (not `fn`), `x == null` (not `x is null`), `for (x of xs)` (not `in`), `!(x is T)` (not `x is not T`), arrows `(x) => { ... }` (not `function (x) { ... }`), a function's name where a `fnptr` is expected (not `fnptr(f)`), `===` only between values of one type, `Math.sqrt(x)` (not `sqrt(x)`), `print(x)` (not `console.log(x)`), no `async` / `await` in web scripts; `class` with `declare { }` for the fields (and `value` / `raw` / `packed` / `union class`) instead of `define` / `create`, methods written with `function`, `switch` / `case` instead of `match`, `T extends Named` (not `T: Named`), `sizeOf(T)` (not `T.sizeOf()`), `new Error(..)` only (no `Error(..)` call, no `Error { }` literal), no explicit `self` parameter, only the documented firmware handler names (`systick_handler`, `pendsv_handler`, `irq<N>_handler`), browser names in web scripts, `/** */` doc comments (not `///`), built names written as source names in web pages, `internal.http` (replacing `internal.httpClient`: `get` / `post` give `Response || Error`), and camelCase library names (`fs.readFile`, `toString()`; `av fix --names` also renames a program's own)
    control/package.avm: language = "0.7"

language 0.7 -> 0.8: TypeScript's names for the built-in kinds: `x.length` (strings and arrays) and `m.size` (`Map`, `Set`) as properties instead of `len()`, `toUpperCase()` / `toLowerCase()` (not `upper` / `lower`), `includes` (not `contains`), `replaceAll` (not `replace`), `codePointAt` (not `codeAt`), `forEach` / `some` / `every` (not `each` / `any` / `all`), and `length` / `size` of the library's collections (`internal.collections`, `asn1`, `pack`)
    control/package.avm: language = "0.8"

language 0.8 -> 0.9: `internal.` names the libraries that come with Aevium and nothing else; a library that is made or installed is imported as `library.<name>`: another project this one depends on (before: `pkg.<name>`) and a module of the library folders (before: `internal.<name>`)
    control/package.avm: language = "0.9"

To do by hand:
    src/main.av:9:11: `==` / `!=` (or `contains`, `index_of`) here compares `define` objects or arrays: since language 0.4 by their content, before by identity (the same object); check that the code does not depend on the old meaning

4 files would change, 0 skipped, 1 place to do by hand.
Run `av fix` to make these changes.
```

## Settings the compiler cannot follow

A setting with an unknown value, or an unknown setting under `[language]`, `[build]`, `[format]`
or `[packages]`, is never ignored silently: it is reported as warning W0010, and the default is
used. An unknown key under `[firmware]` stops a firmware build with an error that lists the keys.
Unknown keys in `[package]` and `[app]` are ignored.

```text
warning[W0010]: project setting `division = "half"` is not followed: expected "whole" or "exact"
 = note: in `control/config.avc`
```

## The older `aevium.toml`

Projects made before `control/` existed have a single `aevium.toml` in the project folder with
the same sections (`[package]`, `[dependencies]`, and `[compiler] strict = true`). It is still
read when there is no `control/` folder; `av fix` turns it into the two control files.

See also: [tools](tools.md), [modules](modules-and-imports.md), [numbers](numbers.md),
[low-level](low-level.md).
