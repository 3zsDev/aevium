# Aevium

Aevium is a statically typed language for everything from a small script to a desktop app. It reads
like TypeScript, runs directly like Python, and compiles to native programs without a C compiler.
One program, `av`, is the whole toolchain: interpreter, compiler, assembler, linker, package manager,
formatter, test runner, debugger and language server. It is written in Aevium and builds itself.

```av
class Point {
    declare {
        x: number
        y: number
    }

    function distance(other: Point): number => Math.hypot(this.x - other.x, this.y - other.y)
}

function classify(n: integer): string {
    switch (n) {
        case 0: return "zero"
        case 1..=9: return "digit"
        case x if x < 0: return "negative"
        default: return "big"
    }
}

function main() {
    const evens = [1, 2, 3, 4, 5, 6]
        |> filter(n => n % 2 == 0)
        |> map(n => n * n)
    print(`squares: ${evens}`)
    print(`distance: ${Point { x: 3, y: 4 }.distance(Point { x: 0, y: 0 })}`)
    print([0, 7, -2, 40].map(classify))
}
```

```text
$ av app.av
squares: [4, 16, 36]
distance: 5.0
["zero", "digit", "negative", "big"]
```

> **Status:** version 0.10, before 1.0. The language can still change between versions; `av fix`
> updates your code when it does.

## What you can make with it

| | Command | Result |
|---|---|---|
| Scripts | `av app.av` | runs the file at once, in the interpreter |
| Native programs | `av build app.av` | one file for Windows, Linux or macOS (`--os`), made by Aevium's own compiler, assembler and linker |
| ARM programs | `av build app.av -t arm64` | Linux and macOS on 64-bit ARM |
| Native, through C | `av build app.av -t native` | uses the C compiler you have |
| Web sites | `av build --web` | pages (`.avp`), styles (`.avs`) and web scripts (`.avw`) become HTML, CSS and JavaScript |
| Desktop apps | `av build --app index.avp` | the same pages as one program with Aevium's own engine: no browser inside |
| JavaScript, WebAssembly | `av run app.av -t js`, `-t wasm` | Node.js and browsers, with npm packages |
| Python | `av build app.av -t python` | a `.py` file; `-t circuitpython` for boards that run CircuitPython |
| Firmware | `av build app.av -t thumb --board lm3s6965evb`, `-t riscv` | programs for Cortex-M and RISC-V microcontrollers |

This window is [a program of three small files](examples/apps/tasks/src): a page, its styles and its script.

![A window with a list of tasks](docs/images/tasks.png)

The targets are compared with each other before each release: the same program prints the same text and
the same error message. The few differences are
[listed](docs/reference/targets.md#known-differences-between-targets).

## Install

**Download** `av` for your system from the [releases](https://github.com/3zsDev/aevium/releases),
name it `av` (`av.exe` on Windows) and put its folder on your `PATH`.

| System | File |
|---|---|
| Windows, x86-64 | `av-windows-x86_64.exe` |
| Linux, x86-64 | `av-linux-x86_64` |
| Linux, 64-bit ARM (Raspberry Pi and others) | `av-linux-arm64` |
| macOS, Apple Silicon | `av-macos-arm64` |

On Linux and macOS, allow it to run: `chmod +x av`. The file is not signed by a company your system knows: on
Windows choose *More info*, then *Run anyway*; on macOS run `xattr -d com.apple.quarantine av` once.

**Or build it** from this repository:

```sh
sh bootstrap/build.sh                                          # Linux, macOS: bin/av
powershell -ExecutionPolicy Bypass -File bootstrap\build.ps1   # Windows: bin\av.exe
```

`av` is written in Aevium, so building it needs an `av`: the script downloads one (the seed), checks
it against `bootstrap/SHA256SUMS`, and lets it compile `compiler/main.av`. No other compiler takes
part. The build takes a few minutes and about 2 GB of memory (on a Mac about 8 GB). With `--check` (`-Check` on Windows)
the new `av` builds itself once more and the two must be the same, byte for byte. `AV_SEED=/path/to/av`
uses an `av` you already have.

## First steps

```sh
av                            # try things line by line
av examples/hello.av          # run a file
av new hello                  # a new project: control/package.avm, src/main.av, tests/
cd hello
av run                        # run it
av test                       # run its tests
av check                      # look for mistakes, without running
av fmt                        # tidy the code
av explain E0301              # what an error means, with an example
```

New to the language? Read the [guide](docs/guide/README.md). It starts at the beginning and assumes
nothing.

## New in 0.10

### Write every type down: `av fix --static`

Aevium works out the types you leave out. In a large program you may want to see them all in the code.
This command writes them for you and switches the project to static typing, where a missing type is an error:

```sh
av fix --static --dry-run        # list the types it would write, change nothing
av fix --static                  # the project of this folder
av fix --static src/main.av      # one program
```

```av
// before
const names = ["Ada", "Bob"]
for (const name of names) { print(name) }

// after
"use static"

const names: string[] = ["Ada", "Bob"]
for (const name: string of names) { print(name) }
```

It checks the program again afterwards and takes back any type that would change what the code does. The
places it leaves are listed with the reason. Commit your work first, so that you can look at the changes.
[More about it](docs/reference/tools.md#av-fix---static).

### A temporary folder of your own: `fs.makeTempDir`

```av
import * as fs from internal.fs

const dir = fs.makeTempDir("report")      // a new, empty folder only you can use
fs.writeFile(`${dir}/part.txt`, "hello")
fs.removeAll(dir)                         // remove it when you are done
```

`fs.removeAll` now refuses the home folder and the shared temporary folder itself, as it already did for a
root folder and the folder the program runs in. If you do mean one of them, say so with `true`:
`fs.removeAll(path, true)`. Your editor warns about such a call. [More about it](docs/reference/internal-fs.md#fsmaketempdirname).

### Hide an error or a warning in the editor

For code that is wrong on purpose, such as a test that must not compile:

```av
const n: integer = "five"      // av-ignore E0301
```

`// av-ignore-file E0301` in a line of its own hides it in the whole file, and the VS Code setting `aevium.hideProblems`
in a project or everywhere. The light bulb at an error offers all of these. Only the editor hides them: `av run`,
`av build` and `av check` still report every error.
[More about it](docs/reference/tools.md#hiding-errors-and-warnings-in-the-editor).

### Faster programs

Nothing to change for these, in programs for x86-64 and 64-bit ARM:

- A function that returns a tuple makes no object when the caller takes it apart at once, as in
  `const (low, high) = range(xs)`.
- Calls of short functions and methods, and the operations of `atomic<T>`, are written in place (0.10.1).

0.10.1 also repairs reads of device registers on x86-64: two reads right after each other could become one. Build
drivers again with it.

Code for 0.9 needs no update, with one thing to look at: a `=>` function with a plain `return` in it now gives
nothing. [Everything that changed](docs/guide/whats-new-0.10.md).

## Libraries

Aevium comes with its own library, `internal`: files, processes, HTTP and web servers, TLS 1.3,
cryptography, JSON, regular expressions, dates, compression, images, fonts, audio, graphics
(OpenGL, Vulkan, Direct3D, WebGPU), SQLite and PostgreSQL clients, tasks and channels.

```av
import * as http from internal.http
import * as json from internal.json
import * as fs from internal.fs
```

Packages from elsewhere work too:

```sh
av install https://github.com/someone/colors@1.2    # an Aevium package from a git host
av install npm:lodash                               # import _ from npm.lodash
av install pylib:requests                           # import * as requests from py.requests
```

`av internal` lists the modules and `av internal fs` shows one of them with every function. The
[reference](docs/reference/README.md) has a page for each.

## Mistakes are explained

```text
error[E0301]: mismatched types
  --> app.av:2:28
   |
 2 |     const count: integer = "five"
   |                            ^^^^^^ expected `integer`, found `string`
   |                  ------- expected because of this annotation
   |
   = help: parse it with `integer(...)`
```

A program that stops says where:

```text
panic: index out of bounds: the length is 3 but the index is 3
 --> app.av:2:7
   |
 2 | print(xs[3])
   |       ^^

stack trace (most recent call first):
    0: <top level>      at app.av:2:7
```

Programs made by `av build` print the first two of these lines: the message and the place.

## Web pages and desktop apps

A page is HTML, a style is CSS, and the script is Aevium with the browser's own names
(`document`, `fetch`, `Element`):

```html
<!doctype html>
<title>Counter</title>
<link rel="stylesheet" href="counter.avs">
<script src="counter.avw"></script>
<button id="add">Add one</button>
<p>Count: <span id="count">0</span></p>
```

```av
// counter.avw
let count = 0
document.querySelector("#add")?.addEventListener("click", event => {
    count += 1
    document.querySelector("#count")?.textContent = `${count}`
})
```

`av serve` shows the page in your browser and builds it again after every change. `av run --app`
opens the same page as a desktop window, laid out, drawn and scripted by Aevium itself.
See [the web side](docs/reference/web.md) and [apps](docs/reference/apps.md); `examples/web` has a shop, a game
and WebGPU programs.

## Editors

- **VS Code:** the extension in `editors/vscode` has highlighting, errors while you type, hovers,
  completion, rename, formatting, run buttons and a debugger. Install the `.vsix` file of a
  [release](https://github.com/3zsDev/aevium/releases) with *Extensions: Install from VSIX...*.
- **Neovim, Helix, Emacs, Sublime Text:** `editors/` has a folder for each. They use `av lsp`, the
  language server.

## Documentation

- [Guide](docs/guide/README.md): learn the language from the beginning.
- [The language on one page](docs/LANGUAGE.md): compact and complete.
- [Reference](docs/reference/README.md): one page per topic, every method and its edge cases, with an index. Its
  examples are run before each release.
- [Known limits](docs/reference/known-limits.md): what does not work yet.

## The repository

| Folder | Contents |
|---|---|
| `compiler/` | the compiler; `compiler/main.av` is `av` |
| `lib/` | the library modules written in Aevium, a folder per subject, and the app engine in `lib/ui/` |
| `runtime/` | what compiled programs carry with them |
| `tools/` | the assembler, the linker, the register generator, a debugger for programs without an operating system |
| `bootstrap/` | the scripts that build `av` |
| `editors/` | editor support |
| `docs/`, `examples/` | documentation and example programs |

## License

[Apache License 2.0](LICENSE). Code and data that came from other projects keep their own licenses:
[lib/THIRD_PARTY_NOTICES.md](lib/THIRD_PARTY_NOTICES.md).
