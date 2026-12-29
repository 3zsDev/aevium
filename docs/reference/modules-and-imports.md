# Modules and imports

> **In short.** Each `.av` file is a *module* with its own names. A file shares a name by marking
> it `export`; another file takes it with `import { name } from "./file.av"` or
> `import * as geo from "./file.av"`. The library that comes with Aevium is imported from
> `internal.` (`import * as fs from internal.fs`), and `internal.` names nothing else. A library
> that you make or install is imported from `library.` (`import { area } from library.shapes`).
> JavaScript libraries are `npm.name` / `node.name`, and Python libraries `py.name`.

**On this page**

- [Exporting](#exporting)
- [Importing from a file](#importing-from-a-file)
- [Import forms](#import-forms) (and [types of a namespace import](#types-of-a-namespace-import))
- [The built-in library: `internal.`](#the-built-in-library-internal)
- [Libraries you make or install: `library.`](#libraries-you-make-or-install-library)
- [Packages: other Aevium projects](#packages-other-aevium-projects)
- [npm, Node and Python](#npm-node-and-python)
- [Files that import each other](#files-that-import-each-other)
- [Rules and limits](#rules-and-limits)
- [Common mistakes](#common-mistakes)

## Exporting

`export` before a top-level declaration makes it usable from other files. Everything else stays
private to its file.

```aevium file=geometry.av
/**
 * The area of a rectangle.
 */
export function area(w: number, h: number): number => w * h
export const UNIT = "cm"
export class Box { declare { w: number, h: number } }
export class Shape { declare { name: string } }
export enum Kind { Flat, Solid }
export let created = 0

function helper(): integer => 1          // private to this file
```

What can be exported: `function`, `const`, `let`, `class`, `enum`, `interface`, and a
type alias (`export type Meters = number`, see [types](types.md#type-aliases-type-name--)). A
method of a class or enum needs no `export`: it belongs to the type and comes along with it.
`export` on anything else (a statement, an expression) is error E0117.

## Importing from a file

The path is in quotes, relative to the file that imports, and must name the `.av` file. `./`
means "the same folder", `../` "the folder above".

```aevium
import { area, UNIT, Box } from "./geometry.av"
import * as geo from "./geometry.av"

print(area(2.0, 3.0), UNIT, Box { w: 1.0, h: 2.0 })
print(geo.area(1.0, 1.0), geo.Kind.Solid, geo.UNIT)
```

```text
6.0 cm Box { w: 1.0, h: 2.0 }
1.0 Kind.Solid cm
```

- An imported file runs its top-level statements once, before the importing file, however many
  files import it.
- Paths may go into subfolders and back up: `"./shapes/circle.av"`, `"../util.av"`. A path
  without `./` (`"geometry.av"`) is also read relative to the importing file.
- `{arch}` and `{os}` in a path are what the program is built for (`target.arch`, `target.os`):
  `import * as pages from "./{arch}/pages.av"` reads `x86_64/pages.av` or `arm64/pages.av`, and the other file is not
  part of the program at all. Both files export what the program uses.
- A file that is run directly can have a `main`; an imported file cannot (error E0407).

## Import forms

| Form | Gives |
|---|---|
| `import { area, UNIT } from "./geometry.av"` | the names `area` and `UNIT` |
| `import { area as rect_area } from "./geometry.av"` | `area` under another name |
| `import * as geo from "./geometry.av"` | every export as `geo.area`, `geo.UNIT`, ... |
| `import _ from npm.lodash` | the default export of a JS module |

Imports are written at the top level of a file, usually at its top. An imported name cannot also
be declared in the same file (error E0409; import it under another name with `as`).

An exported `let` can be assigned by a file that imports it, and the change is seen everywhere.
This is rarely a good idea: export functions that change it instead.

### Types of a namespace import

With `import * as geo`, the types of the module are written `geo.Name` everywhere a type name is
used: `new geo.Shape(...)`, a field literal `geo.Box { w: 1.0, h: 2.0 }`, a type `geo.Box`, a test
`x is geo.Shape`, and `class Square extends geo.Shape`.

```aevium
import * as geo from "./geometry.av"

class Labeled extends geo.Shape {
    declare {
        label: string = "none"
    }
}

const b: geo.Box = geo.Box { w: 2.0, h: 3.0 }
const s = Labeled { name: "square" }
print(geo.area(b.w, b.h), s, s is geo.Shape)
```

```text
6.0 Labeled { name: "square", label: "none" } true
```

## The built-in library: `internal.`

The library that comes with Aevium has these modules. Import a whole module or single names:

```aevium
import { toHex } from internal.text
import * as path from internal.path

print(Math.PI, Math.sqrt(16.0), toHex([255, 1]), path.extension("a/b.txt"))
```

```text
3.141592653589793 4.0 ff01 .txt
```

| Module | For | Page |
|---|---|---|
| `Math` (a global, nothing to import) | mathematics: `sin`, `log`, `PI`, `gcd`, ... | [Math](internal-math.md) |
| `internal.random` | random numbers, shuffling, UUIDs | [internal.random](internal-random.md) |
| `internal.time` | the clock, dates in ISO form | [internal.time](internal-time.md) |
| `internal.fs` | files and folders | [internal.fs](internal-fs.md) |
| `internal.json` | JSON text to values and back | [internal.json](internal-json.md) |
| `internal.process` | arguments, environment, exit, other programs, input and output | [internal.process](internal-process.md) |
| `internal.bits` | bit operations as functions | [internal.bits](internal-bits.md) |
| `internal.text` | bytes, bases, Base64, number formatting, character tests | [internal.text](internal-text.md) |
| `internal.path` | file paths as text | [internal.path](internal-path.md) |
| `internal.regex` | regular expressions | [internal.regex](internal-regex.md) |
| `internal.http` | web requests | [internal.http](internal-http.md) |
| `internal.test` | assertions for tests | [internal.test](internal-test.md) |
| `internal.mem` | raw memory (native, manual memory only) | [internal.mem](internal-mem.md) |
| `internal.args` | command-line options parsing | [internal.args](internal-args.md) |
| `internal.csv` | CSV files | [internal.csv](internal-csv.md) |
| `internal.log` | logging with levels | [internal.log](internal-log.md) |
| `internal.term` | terminal colors, cursor, progress bar | [internal.term](internal-term.md) |
| `internal.hash` | CRC32, SHA-256, MD5, HMAC | [internal.hash](internal-hash.md) |
| `internal.pack` | binary data: `Writer` and `Reader` for numbers and strings in a `u8[]` | [internal.pack](internal-pack.md) |
| `internal.collections` | `Stack`, `Queue`, `Deque`, `Heap`, `Counter`; `zip`, `enumerate`, `sorted`, `unique`, `groupBy`, ... | [internal.collections](internal-collections.md) |
| `internal.date` | calendar dates: parts, weekdays, adding months, `format` / `parse` with patterns | [internal.date](internal-date.md) |
| `internal.config` | settings files in the `.avc` / `.avm` format | [internal.config](internal-config.md) |
| `internal.strings` | more string helpers | [internal.strings](internal-strings.md) |
| `internal.bigint` | whole numbers of any size | [internal.bigint](internal-bigint.md) |
| `internal.compress` | DEFLATE, gzip and ZIP | [internal.compress](internal-compress.md) |
| `internal.crypto` | hashes, encryption and signatures | [internal.crypto](internal-crypto.md) |
| `internal.net` | TCP and UDP sockets | [internal.net](internal-net.md) |
| `internal.tls` | encrypted connections | [internal.tls](internal-tls.md) |
| `internal.websocket` | WebSockets | [internal.websocket](internal-websocket.md) |
| `internal.webserver` | a small web framework | [internal.webserver](internal-webserver.md) |
| `internal.sqlite` | SQLite databases | [internal.sqlite](internal-sqlite.md) |
| `internal.postgres` | a PostgreSQL client | [internal.postgres](internal-postgres.md) |
| `internal.xml` | reading XML | [internal.xml](internal-xml.md) |
| `internal.image` | reading and writing images | [internal.image](internal-image.md) |
| `internal.audio` | sound and WAV files | [internal.audio](internal-audio.md) |

There are more, for HTML and CSS, graphics, microcontrollers and more.

`av internal` lists the modules, and `av internal fs` (any module name) lists a module's functions with
their types and a line of documentation ([tools](tools.md)). An unknown module is error E0408.

Many modules are themselves written in Aevium (the files in the `lib/` folder of the compiler's
source, such as `csv`, `hash`, `crypto`, `compress`, `image` and `webserver`). They are loaded like your own files: only their exported names can be used, and a
stack trace through them shows lines such as `internal/csv.av:42`. A class of such a module is
made through an imported name (`import { Writer } from internal.pack`, then `new Writer()`) or
through a namespace import (`new pack.Writer()`).

## Libraries you make or install: `library.`

Everything that is not part of Aevium itself is imported from `library.`. So an import says at
a glance where its code comes from: `internal.json` came with the language, `library.shapes`
did not.

`library.<name>` is looked for in two places, in this order:

1. **A module of the library folders.** A library folder holds `.av` files (also in folders of
   its own); the file `shapes.av` is `library.shapes`. The folders are named by the environment
   variable `AEVIUM_LIB_DIR`: one folder, or several with `;` between them (`:` on Linux and
   macOS). Such a module can import the language's libraries and other modules of the library
   folders, not files by their path.
2. **A package**: another project that this one lists under `[dependencies]`, by folder or from
   a git host. That is the next section.

```sh
AEVIUM_LIB_DIR=libraries av run main.av     # libraries/shapes.av is library.shapes
```

`internal.<name>` with the name of a module of the library folders is error E0139, and
`library.<name>` with the name of one of the language's own libraries is the same error:
the two words never stand for the same thing. Before language 0.9 a package was `pkg.<name>` and
a module of the library folders `internal.<name>`; `av fix` rewrites both.

(A file in a library folder with the name of one of the language's own modules takes that
module's place under `internal.`. That is for working on the language's library itself.)

## Packages: other Aevium projects

A project can use another project's code. List it under `[dependencies]` in its
`control/package.avm`, by folder, and import from `library.<name>`:

```text file=shapes/control/package.avm
[package]
name = "shapes"
```

```aevium file=shapes/src/lib.av
export function area(w: number, h: number): number => w * h
```

```text file=app/control/package.avm
[package]
name = "app"
language = "0.6"

[dependencies]
shapes = "../shapes"
```

```aevium name=app/src/main.av
import { area } from library.shapes
print(area(2.0, 4.0))
```

```text
8.0
```

- The folder is relative to the project that lists it.
- A package's code starts at its `src/lib.av` (or `lib.av`, or its `entry`). Its exports are what
  `library.name` offers.
- A package name not listed under `[dependencies]` is error E0411.
- A package can also come from a git host, by version:
  `colors = { git = "https://example.org/someone/colors", version = "1.2" }`. `av install` writes
  the line and fetches it; the lock file and the package store are in
  [projects and settings](projects-and-settings.md#packages-from-git-the-lock-file-and-the-store).
  There is no registry of names yet: a package is named by its address.

See [projects and settings](projects-and-settings.md) for the project files.

<a id="npm-node-and-python"></a>

## npm, Node and Python

```text
import _ from npm.lodash                        // an npm package (run `av install npm:lodash` first)
import { readFile } from node.fs                // a module built into Node
import * as np from py.numpy                    // a Python module
import x from npm "@scope/package-name"         // a name that is not a plain word
```

- Values from these libraries have the type [`any`](types.md#any-a-value-of-any-type): they are checked while the
  program runs.
- Programs that use them run on the JS target (and the wasm target, whose JS part makes the
  calls); `av file.av` switches to the JS target by itself. The native and x86 targets cannot use
  them. Node and Python come from the computer, or from `av` when there is none (a standalone Python
  or Node, downloaded once and checked: [environments](projects-and-settings.md#environments-npm-and-python-packages)).
- `av install npm:<package>` installs npm packages (into `node_modules/` of the project), and a missing
  one is error E0401. `av install pylib:<package>` installs a Python package into the project's
  environment (a venv in `.aevium/env/python`), which `av run` then uses. `--global` puts either into
  the shared environment in your home folder; a program looks in the project's first. (A bare name, `av install colors`, is an Aevium package looked up in your
  [package index](projects-and-settings.md#packages-from-git-the-lock-file-and-the-store).)
- `await` waits for a promise from these libraries ([functions](functions.md#await)).
- `npm.`, `js.` and `node.` all name JS modules; `py.` and `python.` Python ones.

## Files that import each other

Two files may import each other, directly or through others (an import *cycle*). Everything a file
exports is usable in every file of its cycle, as for any import: types, classes (a class may extend
a class of the other file), interfaces, enums, functions and constants.

```aevium file=team.av
import { Player } from "./main.av"

export class Team {
    declare {
        color: string,
        players: Player[],
    }
    constructor(color: string) {
        this.color = color
        this.players = []
    }
    function join(name: string) {
        this.players.push(Player { name: name, team: this })
    }
}
```

```aevium
import { Team } from "./team.av"

export class Player {
    declare {
        name: string,
        team: Team,
    }
}

const red = new Team("red")
red.join("ada")
print(red.players.length, red.players[0].team.color)
```

```text
1 red
```

**The order top-level code runs in.** Depth first from the file you run, the imports of a file in
the order they are written, each file after its imports. An import that leads back to a file
still being set up does not wait for it (as ES modules): above, `team.av` runs first, then
`main.av`. The functions of a file can be called before its own top-level code has run; its
top-level variables cannot be read yet:

- a top-level statement that reads a top-level variable of a file of its cycle that runs later
  is error E0412;
- a read inside a function that is called too early stops the program with `read before its
  module was set up` and the place of the read. (Only top-level variables of files in a cycle
  pay for this check.)

```aevium file=limits.av
import { base } from "./settings.av"

export let limit = base * 2
```

```aevium fails name=settings.av
import { limit } from "./limits.av"

export let base = 10
print(limit)
```

```text
error[E0412]: `base` is read before `settings.av` has run its top-level code
  --> limits.av:3:20
   |
 3 | export let limit = base * 2
   |                    ^^^^ `settings.av` is set up after this file
   |
   = note: these files import each other; their top-level code runs in this order: limits.av, settings.av
   = help: read it inside a function that runs later, or move the variable into a file that both import
```

## Rules and limits

- Names are not re-exported: a file cannot pass on what it imported (`export { x } from ...`
  does not exist yet).
- A file cannot import from a folder, only from a file.
- Settings such as exact division belong to the file the code is written in, not to the file
  that calls it ([projects and settings](projects-and-settings.md)).

## Common mistakes

**Importing a name that is not exported.**

```aevium fails name=uses_helper.av
import { helper } from "./geometry.av"
```

```text
error[E0405]: `helper` is not exported from `geometry.av`
  --> uses_helper.av:1:10
   |
 1 | import { helper } from "./geometry.av"
   |          ^^^^^^ not exported
   |
   = help: add `export` before its declaration in `geometry.av`
```

**Leaving out `.av`.**

```aevium fails
import { area } from "./geometry"
```

```text
error[E0402]: imports of local files must name an `.av` file
  --> main.av:1:22
   |
 1 | import { area } from "./geometry"
   |                      ^^^^^^^^^^^^ expected a path like "./geometry.av"
   |
   = help: external libraries are imported like `from npm.lodash` or `from py.numpy`
```

**A file that does not exist.**

```aevium fails
import { area } from "./geometri.av"
```

```text
error[E0402]: cannot find `geometri.av`
  --> main.av:1:22
   |
 1 | import { area } from "./geometri.av"
   |                      ^^^^^^^^^^^^^^^ no file at this path
   |
   = note: paths are relative to the file containing the `import`
```

**A module name that does not exist.**

```text
import * as m from internal.maths
```

```text
error[E0408]: there is no built-in library module `internal.maths`
  --> main.av:1:20
   |
 1 | import * as m from internal.maths
   |                    ^^^^^^^^^^^^^^ unknown module
   |
   = note: modules: internal.random, internal.time, internal.fs, internal.json, internal.process, ... (every module)
   = help: `Math` is a global, there is nothing to import: write `Math.sqrt(x)`
```

(The note lists every module; it is shortened here.)

See also: [projects and settings](projects-and-settings.md), [tools](tools.md), [types](types.md#any-a-value-of-any-type).
