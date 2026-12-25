# What's new in Aevium 0.7

This page is for programmers who know TypeScript and wrote Aevium 0.6. Language 0.7 was released
on 2026-11-25. Its theme is **one spelling for each thing**: many older spellings were removed, and
a lot of TypeScript-like features arrived.

Language 0.8 renames more names: see [what's new in 0.8](whats-new-0.8.md).

For a table of the TypeScript forms that are spelled differently in Aevium, see
[coming from TypeScript](coming-from-typescript.md).

The examples are short excerpts from the language's own tests, not complete programs, so they are
shown as plain `text` blocks. The full rules are in the [language reference](../LANGUAGE.md)
(see the version table and "Names and style").

## 1. Moving a project

Run this in your project folder:

```text
av fix
```

`av fix` rewrites your code to the 0.7 spellings and records `language = "0.7"` in the project
file. Until you run it, a project recorded as 0.6 or older is read as it was written, with warning
W0011. In a 0.7 project the removed spellings are error E0131 (an old library name is E0138).

Other forms:

```text
av fix --step 0.7 <folder>    run the 0.7 code changes on any folder, without recording a version
av fix --names                also rename your own snake_case names, and every use of them
```

What `av fix` rewrites: `fn`, `and` / `or` / `not`, `match`, `define` / `create`, `is null`,
`for (x in xs)`, `function (x) { }` values, `console.log`, `std.` / `module.` / `js.` / `python.`
imports, bare `sqrt` / `abs` / `min`, the old library names (`fs.read_file` is `fs.readFile`), and
the other spellings in the table below.

What it only points at (it cannot know your intent, so you change these by hand):

- **http imports.** `internal.httpClient` is now `internal.http`, and `get` / `post` return
  `Response || Error` (a status such as 404 is no longer an error). Check your error handling.
- **Your own classes that implement a library interface or override a library method** under the
  old name: rename the method yourself (the library's names are camelCase now).
- **`to_string` to `toString`.** After a plain `av fix`, a class's own `to_string()` is no longer
  what `print` uses: warning W0018 points at it. `av fix --names` renames it.

## 2. Removed spellings

| 0.6 | 0.7 |
| --- | --- |
| `int`, `float`, `str`, `bool`, `dyn` | `integer`, `number`, `string`, `boolean`, `any` |
| `fn f()` | `function f()` |
| `a and b`, `a or b`, `not a` | `a && b`, `a \|\| b`, `!a` |
| `\|` or `or` in types | `\|\|` |
| `x is null`, `x is not T` | `x == null`, `!(x is T)` |
| `for (x in xs)` | `for (const x of xs)` |
| `function (x) { }` as a value | `(x) => ...` |
| `match` | `switch` / `case` |
| `define` / `create` | `class` with `declare { }` |
| `T: Named` | `T extends Named` |
| `T.sizeOf()` | `sizeOf(T)` |
| `console.log`, bare `sqrt` | `print`, `Math.sqrt` |
| `Error("x")`, `Error { }` | `new Error("x")` |
| `fs.read_file`, `static_assert` | `fs.readFile`, `staticAssert` |
| `to_string()` | `toString()` |
| `internal.httpClient` | `internal.http` |
| `///` doc comments | `/** */` |
| `web.Document.find_all` | `querySelectorAll` |

## 3. What is new

### Unions and literal types, `switch` exhaustiveness

`||` joins types. A literal can be a type. A `switch` over a union or literal type with no
`default` must name every member.

```text
type Dir = "up" || "down" || "left" || "right"
type Small = 1 || 2 || 3

function turn(d: Dir): Dir {
    switch (d) {
        case "up": return "right"
        case "right": return "down"
        case "down": return "left"
        case "left": return "up"
    }
}

function width(w: "auto" || integer): integer {
    switch (w) {
        case "auto":
            return 100
        case n: integer:
            return n
    }
}
```

### Optional `?` fields and parameters

```text
class Point {
    declare {
        x: number = 0.0
        y?: number
        label?: string
    }
    function describe(scale?: number): string {
        const s = scale ?? 1.0
        return `${this.x * s} ${this.y ?? -1.0}`
    }
}

function greet(name: string, greeting?: string, times: integer = 1): string {
    return `${greeting ?? "Hello"} ${name} x${times}`
}
```

### `class` + `declare`

A class lists its fields in a `declare { }` block. Fields can have defaults and `readonly`.
You can build one without a constructor: `Point { y: 3.5 }`, or `new Point()`.

```text
class Options {
    declare {
        verbose: boolean = false
        level: integer = 3
        name?: string
    }
}
```

### Generators and `for of` on your own types

`function*` and `yield` work as in TypeScript. A class with `next(): T || null` is an iterator
(here it implements an interface that asks for `next`). A `yield` may stand in a `try` block and
after `defer` / `using`; a `for of` left early (`break`, `return`, an error) calls the iterator's
`close()`, which runs those cleanups ([generators](../reference/functions.md#generators-function-and-yield)).

```text
function* upTo(n: integer): Iterator<integer> {
    let i = 0
    while (i < n) {
        yield i
        i += 1
    }
}

class Twice implements Ints {
    declare {
        left: integer
    }
    function next(): integer || null {
        if (this.left == 0) {
            return null
        }
        this.left -= 1
        return 2
    }
}
```

### `using`

`using name = value` is `const name = value` plus a call to `name.close()` when the block is
left (end, `return`, `break`, or an error). The last one declared closes first.

```text
class Res {
    declare {
        name: string
    }
    function close() {
        log.push(`close ${this.name}`)
    }
}

function work(fail: boolean): integer {
    using a = Res { name: "a" }
    using b = Res { name: "b" }
    ...
}
```

### `as` and `typeof`

`as` is a checked cast. `typeof` gives the type name as a string.

```text
const v: any = 42
const n = v as integer
print(n + 1)
const w: any = "text"
print((w as string).upper())
print(typeof 3, typeof "x", typeof false)
```

### Map literals and spreads

```text
const byNumber: Map<integer, string> = {1: "one", 2: "two"}
const pairs = new Map([["x", 10], ["y", 20]])

const q = Point { ...p, x: 5 }
const a: Map<string, integer> = { "a": 1, "b": 2 }
```

### `T extends` and generic interfaces

```text
interface Comparable<T> {
    function compareTo(other: T): integer
}

class Money implements Comparable<Money> {
    declare {
        cents: integer
    }
    function compareTo(other: Money): integer => this.cents - other.cents
}

function maxOf<T extends Comparable<T>>(xs: T[]): T { ... }
```

A limit can combine interfaces: `T extends A & B`.

### Const generics: `const N`

`N` is a whole number known when the program is compiled. It can be used as a constant in code,
as a size in types, and in `staticAssert`.

```text
function sumAll<const N>(a: integer[N]): integer {
    staticAssert(N > 0)
    let s = 0
    for (const i of 0..N) {
        s += a[i]
    }
    return s
}
```

### `keyof`, `Partial`, `fieldsOf` and `comptime for`

The type operators `keyof`, `Partial`, `Pick`, `Omit`, `Record`, `NonNullable` and `Readonly`
work as in TypeScript. `fieldsOf<T>()` lists the fields of a class, and `comptime for` unrolls a
loop over them at build time.

```text
type Key = keyof Point
const patch: Partial<Point> = { y: 9.0 }
const onlyX: Pick<Point, "x" || "label"> = { x: 1.0, label: "a" }

for (const f of fieldsOf<Item>()) {
    print(f.name, f.type, f.kind, f.optional, f.readonly)
}
comptime for (const f of fieldsOf<Item>()) {
    parts.push(`${f.name}=${it[f.name]}`)
}
```

### Layout and low level: `sizeOf`, `offsetOf`, `volatile`, `atomic<T>`

```text
packed class Tight {
    declare {
        a: u8
        b: u32
        data: u8[N]
        c: u16
    }
}
staticAssert(sizeOf(Tight) == 13, "packed: no gaps")
staticAssert(offsetOf(Tight, c) == 11)

const hits = atomic<u32>(5)
print(hits.load(), hits.add(3), hits.exchange(7), hits.cas(7, 9))
```

`volatile` goes before a field type in a `raw` class (`status: volatile u32`), or inside
`ptr<volatile u32>(addr)`, so that every access really reaches the hardware register.

### BigInt and `toFixed`

```text
const a = 123456789012345678901234567890n
const b: bigint = 987654321n
print(a + b, 2n ** 100n, (-7n) / 2n)
```

`x.toFixed(digits)` gives the digits of JavaScript's `toFixed` on every target.

### The `http` module

```text
import * as http from internal.http

function line(r: http.Response || Error): string {
    switch (r) {
        case ok: http.Response:
            return `${ok.status} ${ok.reason} ${ok.ok()}`
        ...
    }
}
print(line(http.get(`${base}/a`)))
```

`get` and `post` return `Response || Error`. A 404 is a `Response` with a status, not an `Error`.
`post`'s third argument is a map of headers.

## 4. Stricter than TypeScript

- **Values inside values keep one type.** A `Dog[]` is not an `Animal[]` (TypeScript allows it,
  and then lets you push a `Cat` into it). Write a generic function instead:
  `function feed<T extends Animal>(xs: T[])`.
- **No decorators.**
- **One way per task.** One function spelling, one loop form for iteration, one way to write a
  union, one name style (camelCase), one error constructor (`new Error(..)`). The old alternates
  are errors, not warnings.
- **`===` between different types is refused.**
- **`async` / `await` are refused in web scripts.** Aevium works out which functions wait.

## 5. Differences between targets

Aevium runs on the interpreter, JavaScript, WebAssembly and native code, and results match
except in a few places that are written down. The best-known one: a whole number held in an
`any` prints as `2` on the JavaScript-hosted targets (JavaScript has one kind of number), and as
`2.0` elsewhere. Give the value a real type (`number` or `integer`) instead of `any` when the
output must be the same everywhere.

Back to the [guide index](README.md).
