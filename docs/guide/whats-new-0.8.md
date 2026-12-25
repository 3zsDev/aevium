# What's new in Aevium 0.8

This page is for programmers who know TypeScript and wrote Aevium 0.7. Language 0.8 has one
theme: **TypeScript's names for everyday calls**. A TypeScript programmer writes `xs.length`
and `s.toUpperCase()`, so those are the names now. The old Aevium names are gone.

For the TypeScript forms that are still spelled differently, see
[coming from TypeScript](coming-from-typescript.md). What changed in 0.7 is on
[its own page](whats-new-0.7.md).

## 1. The new names

| Kind | 0.7 | 0.8 |
| --- | --- | --- |
| string, array (also a fixed-size one) | `x.len()` | `x.length` |
| `Map`, `Set` | `m.len()` | `m.size` |
| string | `s.upper()`, `s.lower()` | `s.toUpperCase()`, `s.toLowerCase()` |
| string, array | `x.contains(v)` | `x.includes(v)` |
| string | `s.replace(a, b)` | `s.replaceAll(a, b)` |
| string | `s.codeAt(i)` | `s.codePointAt(i)` |
| array | `xs.each(f)` | `xs.forEach(f)` |
| array | `xs.any(f)`, `xs.all(f)` | `xs.some(f)`, `xs.every(f)` |
| `Stack`, `Queue`, `Deque`, `Heap`, `asn1.Node`, `pack.Writer` | `q.len()` | `q.length` |
| `Counter` | `c.len()` | `c.size` |

```aevium
const name = "Ada Lovelace"
const xs = [3, 1, 2]
const m = new Map<string, integer>()
m.set("a", 1)
const seen = new Set([1, 1, 2])
print(name.length, xs.length, m.size, seen.size)
print(name.toUpperCase(), name.toLowerCase())
print(name.includes("Love"), xs.includes(2))
print(name.replaceAll("a", "4"), name.codePointAt(0))
xs.forEach(x => print(x))
print(xs.some(x => x > 2), xs.every(x => x > 2))
```

```text
12 3 1 2
ADA LOVELACE ada lovelace
true true
Ad4 Lovel4ce 65
3
1
2
true false
```

`replaceAll` is what `replace` always did: it changes every match. There is no `replace` that
changes only the first one. `codePointAt` gives the code point, so `"😀".codePointAt(0)` is
`128512`; there is no `charCodeAt`.

## 2. `length` and `size` are properties

`xs.length` and `m.size` are read without `()`, as in TypeScript, and they are read-only.

```text
xs.length()      error E0317: `length` is a property, not a method: write `xs.length`
xs.length = 0    error E0321: cannot assign to `xs.length`
```

To empty an array, call `xs.clear()`. To keep the first `n` items, write `xs = xs.slice(0, n)`.
A string's `length` counts characters (code points), not UTF-16 units: `"😀".length` is `1`.

## 3. Moving a project

A project recorded as 0.7 still compiles: its old names are read as before. Run this in the
project folder to look first, and then to change it:

```text
av fix --check
av fix
```

`av fix` rewrites the old names in your code (`xs.len()` becomes `xs.length`, `s.upper()`
becomes `s.toUpperCase()`, and so on) and records `language = "0.8"` in the project file. In a
0.8 project an old name is error E0138, which says what to write instead:

```text
error[E0138]: `len()` was renamed in language 0.8: write `s.length`
```

For code outside a project, run `av fix --step 0.8 <folder>`.

## 4. Calls on an `any` value

When the compiler knows the type, it knows which name you mean. A value of type `any` (for
example, what `json.parse` gives without a type) is looked up when the program runs. The new
names work there:

```aevium
import * as json from internal.json

const data = json.parse("{\"tags\": [\"a\", \"b\"], \"name\": \"Ada\"}")
const tags = data.get("tags")
const name = data.get("name")
print(tags.length, name.toUpperCase(), name.includes("d"))
```

```text
2 ADA true
```

An old name on an `any` stops the program with a message that names the new one:

```text
has no method `len` (now `length`)
```

`av fix` cannot know what an `any` holds (it may be an object of your own class, which has its
own `len()`), so it does not change these calls. It lists them under "To do by hand", and you
write `length`, `size`, `includes` and so on yourself.

## 5. A class of your own keeps its names

Only the built-in kinds and the library's collections were renamed. A method of your own class
named `len()` or `contains()` is yours, and it stays:

```aevium
class Bag {
    declare {
        items: integer[]
    }
    function len(): integer => this.items.length
    function contains(x: integer): boolean => this.items.includes(x)
}

const b = Bag { items: [1, 2] }
print(b.len(), b.contains(2))
```

```text
2 true
```

## 6. What did not change

- `slice` (TypeScript has it too; there is no `substring`), `isEmpty()`, `first()`, `last()`,
  `count`, `sum`, `min`, `max`.
- `insert`, `remove` and `clear`. TypeScript's `splice` and `xs.length = 0` do not mean one
  thing, so Aevium has these three instead.
- The functions of modules: `fs.readFile`, `Math.sqrt`, `json.parse`, `regex.replace` and the
  `text` functions keep their names.
- A DOM element's `contains` and `classList.contains` (they are the browser's), and `length()`
  in shader code (it is GLSL's).
- A program's own methods, as in section 5.

## 7. What else came with version 0.8

The language stayed as described above; the tools around it grew:

- **`av build` needs no C compiler.** Aevium's own backends make programs for Windows, Linux and macOS, on x86-64 and
  64-bit ARM, from any of these systems: `av build app.av --os linux --arch arm64`
  ([targets](../reference/targets.md)). `-t native` still goes through C.
- **Pages, styles and web scripts** (`.avp`, `.avs`, `.avw`) become a web site (`av build --web`) or a desktop app
  without a browser inside (`av build --app`): [web pages](../reference/web.md), [apps](../reference/apps.md).
- **`av debug`** steps through interpreted and compiled programs, **`av profile`** shows where the time goes
  ([debugging](../reference/debugging.md), [tools](../reference/tools.md#av-profile)).
- **`av install`** takes packages from git hosts, npm and PyPI and writes down their exact contents
  ([sharing code](sharing-code.md)).
- **Firmware** without a C compiler: `-t thumb` and `-t riscv` ([firmware](../reference/firmware.md)); Python for
  CircuitPython boards: `-t circuitpython` ([CircuitPython](../reference/circuitpython.md)).
- **The library** gained TLS 1.3, a web server, HTTP/2, WebSockets, databases, images, audio and graphics: the
  [index](../reference/README.md) lists every module.
- **Types are filled in from what you write**: `const m: Map<string, integer[]> = new Map()` needs no second
  `<string, integer[]>`, and an empty `[]` or an arrow function takes its type from the place it is given to.

Back to the [guide index](README.md).
