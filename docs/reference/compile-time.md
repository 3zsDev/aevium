# Compile time: `comptime`, `staticAssert`, `embed`

> **In short.** `comptime const NAME = expression` is worked out by the compiler, once, while it
> compiles; the program contains only the result, as a literal. Any function can be called there
> as long as what runs only computes (no output, files, clock, randomness, ...). `comptime
> function` is a promise that a function only computes, checked even where it is not used yet.
> `staticAssert(condition, message)` stops the build when the condition is false. A constant
> made of literals and operators (`const SIZE = 64 * 2`) is known at compile time without the
> word, so it can be the size of a fixed-size array: `u8[SIZE]`. `embed("file.txt")` stores a
> file's text in the program.

**On this page**

- [`comptime const`](#comptime-const)
- [Which values can be stored](#which-values-can-be-stored)
- [Which functions can run at compile time](#which-functions-can-run-at-compile-time)
- [`comptime function`](#comptime-function)
- [Constants known without `comptime`](#constants-known-without-comptime)
- [`staticAssert`](#staticassert)
- [Constants as array sizes](#constants-as-array-sizes)
- [Reading files: `embed` and `embedBytes`](#reading-files-embed-and-embedbytes)
- [When something goes wrong](#when-something-goes-wrong)
- [Targets and settings](#targets-and-settings)
- [Code from a type's fields: `fieldsOf` and `comptime for`](#code-from-a-types-fields-fieldsof-and-comptime-for)
- [The words are names elsewhere](#the-words-are-names-elsewhere)
- [Limits](#limits)

## `comptime const`

Write `comptime` before `const`. The compiler runs the expression with its built-in interpreter
and writes the value into the program: the program that runs never calls the function again.

```aevium
function squares(n: integer): integer[] {
    const out: integer[] = []
    for (let i = 0; i < n; i++) {
        out.push(i * i)
    }
    return out
}

comptime const SQUARES = squares(8)
print(SQUARES)
print(squares(3))          // the same function, called while the program runs
```

```text
[0, 1, 4, 9, 16, 25, 36, 49]
[0, 1, 4]
```

- The value can use literals, other compile-time constants declared before it, and functions.
- A `comptime const` can also be declared inside a function. It is worked out once, while
  compiling, and cannot use the function's variables or parameters; it can use the `comptime
  const`s declared before it in that function.
- Without a written type, the constant has the type of the expression (`integer[]` above); with
  one (`comptime const T: u8[] = ...`), the value is checked against it as usual. With static
  typing a `comptime const` needs its type written, like any `const` (E0390, since language
  0.5).
- A stored array, map or set is an ordinary one: the program may change it.
- In an editor, the hover of a `comptime const` shows its value.

```aevium
comptime function buildTable(): u8[256] {
    const table: u8[] = []
    for (let i = 0; i < 256; i++) {
        let c = i
        for (let k = 0; k < 8; k++) {
            c = if ((c & 1) == 1) { (c >> 1) ^ 0x8C } else { c >> 1 }
        }
        table.push(u8(c))
    }
    return table
}

comptime const TABLE = buildTable()

function crc8(text: string): u8 {
    let c: u8 = 0
    for (const ch of text.chars()) {
        c = TABLE[integer(c ^ u8(ch.codePointAt(0)))]
    }
    return c
}

function main() {
    comptime const CHECK = crc8("123456789")      // also worked out while compiling
    print(TABLE.length, CHECK, crc8("hello"))
}
```

```text
256 161 19
```

## Which values can be stored

A compile-time value is stored as literals, so it must be data:

| Value | Stored as |
|---|---|
| numbers (`integer`, `number`, `i8` ... `u64`, `f32`), including not-a-number and the infinities | a literal of that type |
| `boolean`, `string`, `null` | a literal |
| arrays, tuples | an array / tuple literal of the parts |
| objects of `class` and `value class` types (also generic ones) | a field literal |
| enum values | `Shape.Circle(1.0)`, `Color.Red` |
| `Map<K, V>`, `Set<T>` | a new map or set with the entries, in order |

Everything nests: an array of maps of tuples is fine. These cannot be stored (error E0472):

- a function or lambda;
- an object of a type with `private` fields (only the type's own code may set them);
- a value that contains itself (an array that holds itself);
- a map or set whose type is not written where it is stored (`any`): write the type;
- more than 1,000,000 values or 16 MiB of text in all.

```aevium
class Rule {
    declare {
        name: string
        limit: integer
    }
}

enum Level {
    Low,
    High(by: integer),
}

function rules(): Map<string, Rule> {
    const m: Map<string, Rule> = new Map()
    m.set("speed", Rule { name: "speed", limit: 120 })
    m.set("noise", Rule { name: "noise", limit: 65 })
    return m
}

comptime const RULES = rules()
comptime const LEVELS = [Level.Low, Level.High(3)]
comptime const PAIR = (1.5, [true, false])
comptime const TAGS: Set<string> = new Set(["b", "a", "b"])
print(RULES.get("noise"), LEVELS.length, PAIR, TAGS.values())
```

```text
Rule { name: "noise", limit: 65 } 2 (1.5, [true, false]) ["b", "a"]
```

## Which functions can run at compile time

The code that runs while compiling may only compute. Any function may be called, with or
without `comptime`, as long as what it does (and what the functions it calls do) stays within
these rules:

- the whole language: numbers, text, arrays, maps, sets, `class` types, enums, classes used
  inside the computation, lambdas, `switch`, `try` / `catch`, `throw`;
- the methods of strings, arrays, maps and sets;
- the library modules that only compute: `Math` (not `Math.random`), `internal.text`,
  `internal.json`, `internal.bits`, `internal.regex`, `internal.test`, and modules written in
  Aevium that use only these;
- `embed` and `embedBytes`, which read files on purpose.

Not allowed (error E0470): `print` and `input`; `internal.fs`, `time`, `random`, `process`,
`http`, `mem`, `path` (its results depend on the system the program runs on); tasks and channels
(`spawn`, `Channel`, `parallel`, `sleep`); `extern` functions; `asm`; raw memory (`Type.at`,
`.address()`); `await`; JavaScript and Python values.
Reading a variable of the running program (a `let`, a parameter of the function around, a
`const` computed by a call without `comptime`) is error E0474.

The compiler checks the code a site reaches before running it, and the interpreter checks again
while it runs (a method called through an interface is only known then).

## `comptime function`

`comptime` before `function` is a promise: the function only computes. The compiler checks the
function and every function it calls, even when nothing calls it at compile time yet, so the
error appears where the function is written. A `comptime function` can be called at run time
like any other.

Calling a function without the word at compile time is allowed too: the rules are then checked
where it is used. Use the word for functions written to build compile-time values, so that a
later change that prints or reads a file is reported at once.

```aevium fails
comptime function scale(xs: integer[]): integer[] {
    print("scaling")
    return xs.map(x => x * 10)
}

print(scale([1, 2]))
```

```text
error[E0470]: `comptime function scale` cannot use `print`
  --> main.av:2:5
   |
 1 | comptime function scale(xs: integer[]): integer[] {
   |                   ----- declared `comptime` here
 2 |     print("scaling")
   |     ^^^^^^^^^^^^^^^^ used here
   |
   = note: a `comptime function` may only do what a compile-time value may: compute from its arguments and from constants, with pure library functions
   = help: remove `comptime` if the function is meant to run only in the program
```

## Constants known without `comptime`

A top-level `const` whose value is made only of literals, operators and other such constants is
known at compile time without the word: it can be used by compile-time values, `staticAssert`
and array sizes. (Its value is computed when the program runs too; nothing changes for the
program.)

```aevium
const ROWS = 4
const COLS = ROWS * 2
const TITLE = `grid ${ROWS}x${COLS}`
comptime const CELLS = ROWS * COLS
staticAssert(CELLS == 32, "the grid has 32 cells")
print(TITLE, CELLS)
```

```text
grid 4x8 32
```

A `const` computed by a call (`const N = count()`) is not: mark it `comptime const` if it can be
worked out while compiling.

## `staticAssert`

`staticAssert(condition, message)` checks the condition while compiling. When it is false, the
build stops with error E0473 and the message; when it is true, nothing is left in the program.
It can be written at the top level and inside functions. The condition may use literals,
compile-time constants and functions, not the variables of the running program. The message is
optional.

```aevium fails
const SIZE = 60
staticAssert(SIZE % 8 == 0, "SIZE must be a multiple of 8")
print(SIZE)
```

```text
error[E0473]: static assertion failed: SIZE must be a multiple of 8
  --> main.av:2:1
   |
 2 | staticAssert(SIZE % 8 == 0, "SIZE must be a multiple of 8")
   | ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ this condition is false
   |
   = note: `staticAssert` checks its condition while the program is compiled
```

## Constants as array sizes

A fixed-size array type `T[N]` takes a number, the name of a compile-time constant (`u8[SIZE]`,
`u8[geometry.SIZE]` for one imported with `import * as geometry`, or a `comptime const` declared
before it in the same function), or an expression of those: `u8[SIZE * 2]`, `u8[(ROWS + 1) *
COLS]`. The compiler works the expression out like a `comptime const`; one that cannot be worked
out while compiling is the error it would be there.

- As the field of a `raw` type, the elements are stored inside the object (see
  [low-level code](low-level.md)).
- As the whole type of a variable, the value is an ordinary array of that many elements: `[]`
  fills it with zeros (`0`, `0.0`, `false`, `""`, `null`), and an array literal or compile-time
  value must have exactly that many elements (error E0475). Any other value is not checked.
- As the type of a parameter or a result, it is an ordinary array (`T[]`); the size documents
  what is expected.

```aevium
const SIZE = 4 * 2
const HALF = SIZE / 4
const buffer: u8[SIZE] = []
const flags: boolean[HALF] = [true, false]
print(buffer, flags)

function table(): integer {
    comptime const COLS: integer = 3
    const cells: integer[COLS * HALF] = []
    return cells.length
}
const twice: u8[SIZE * 2] = []
print(table(), twice.length)
```

```text
[0, 0, 0, 0, 0, 0, 0, 0] [true, false]
6 16
```

## Reading files: `embed` and `embedBytes`

`embed(path)` reads a text file while compiling and gives its text (a `string`); `embedBytes(path)`
gives the bytes of any file (a `u8[]`, up to 128 MiB, stored as one block of data). The path is relative to the folder of the
source file and must be known at compile time (a string literal or a compile-time constant).
The program contains the contents: the file is not needed when it runs. Line ends `\r\n` read
as `\n`, so the text is the same on every system. A missing file, or text that is not UTF-8, is
error E0476.

```aevium file=greeting.txt
Hello from a file
```

```aevium
comptime const GREETING = embed("greeting.txt").trim()
const BYTES = embedBytes("greeting.txt")
print(GREETING, BYTES.length, BYTES[0])
```

```text
Hello from a file 18 72
```

## When something goes wrong

An error while working out a value is a compile error at the compile-time site; a note says
where in the code it happened.

| Error | What happened |
|---|---|
| E0470 | the code does something that cannot run at compile time (`print`, a file, the clock, ...) |
| E0471 | the code stopped: a panic, an uncaught error, a division by zero, more than 10,000,000 steps (loop rounds and calls), which is how an endless loop ends, or too much memory |
| E0472 | the value cannot be stored (a function, an object with `private` fields, ...) |
| E0473 | a `staticAssert` failed |
| E0474 | a value of the running program is used (a variable, a parameter, a constant computed by a call) |
| E0475 | a fixed-size array variable got another number of elements |
| E0476 | `embed` cannot read its file |
| E0477 | `comptime let` |

```aevium fails
function firstEven(xs: integer[]): integer {
    for (const x of xs) {
        if (x % 2 == 0) {
            return x
        }
    }
    panic("no even number")
}

comptime const FIRST = firstEven([3, 5, 7])
print(FIRST)
```

```text
error[E0471]: compile-time evaluation failed: no even number
  --> main.av:10:24
   |
10 | comptime const FIRST = firstEven([3, 5, 7])
   |                        ^^^^^^^^^^^^^^^^^^^^ the value of `FIRST` is worked out while compiling
   |
   = note: it happened at main.av:7:5 (in `firstEven`)
```

## Targets and settings

After compiling, a compile-time value is only a literal, so every target (the interpreter,
JavaScript, WebAssembly, native code and `-t x86`) runs the same value. The compiler works it out
with the settings of the file it is written in (`division`, `float`, `overflow`, see
[projects and settings](projects-and-settings.md)), because it runs the program as the checker
prepared it for those settings: the result is what the compiled program would compute.

```aevium
"use exact division"

comptime const THIRD = 1 / 3
comptime const BYTE: u8 = u8(250) + u8(10)      // sized numbers wrap around
print(THIRD, BYTE)
```

```text
0.3333333333333333 4
```

### What the program is compiled for: `target`

`target` tells, while compiling, what the program is built for: `target.name` (`"interp"`,
`"js"`, `"wasm"`, `"native"`, `"x86"`, `"arm64"`, `"wasi"`, `"thumb"`, `"riscv"`; `"python"` for
Python and CircuitPython), `target.arch` (`"x86"`, `"x86_64"`, `"arm64"`, `"arm"`, `"riscv"`;
`"wasm32"` for WASI; `"js"` and `"wasm"` on those targets), `target.os` (`"windows"`, `"linux"`,
`"macos"`, `"none"` for `--freestanding`; `"js"` / `"wasm"` / `"wasi"`), `target.pointerBits` (32 or 64; 64 on the interpreter,
JS and WebAssembly, which hold a `usize` in 64 bits) and `target.freestanding`; for
[firmware](firmware.md#processors) also `target.cpu` (`"cortex-m3"`; elsewhere the same as
`arch`) and `target.board` (`"lm3s6965evb"`, or `""`). Each is a literal
in the compiled program (`--arch`, `--os` and `--freestanding` count). A variable of your own
named `target` hides it.

`if (comptime condition)` compiles only the side the condition picks: the other side is never
compiled, so it may hold `asm` for another processor:

```aevium
comptime const POINTER_BITS = target.pointerBits

function wordBytes(): integer {
    if (comptime target.pointerBits == 32) {
        return 4
    } else {
        return 8
    }
}
print(target.name, POINTER_BITS, wordBytes())
```

```text
interp 64 8
```

A function called only from the side that is not picked is still checked, but it is left out of
the build like everything else the program does not reach, so it may use `extern` functions or
`internal.mem` in a program built for JavaScript (a library can keep its native-only code next
to the rest). `asm` must still fit the processor wherever it is compiled: keep the 32- and 64-bit
`asm` side by side inside one function, as in `readCr3` here:

```text
"use manual memory"
function readCr3(): integer {
    if (comptime target.pointerBits == 32) {
        return asm("movl %cr3, %eax")
    } else {
        return asm("movq %cr3, %rax")
    }
}
```

## Code from a type's fields: `fieldsOf` and `comptime for`

`fieldsOf<P>()` lists the fields of class `P` while compiling, as an array of `FieldInfo`:

| Field | What it holds |
|---|---|
| `name` | the field's name, `"x"` |
| `type` | its type as written, `"string \|\| null"`, `"Point[]"` |
| `kind` | what sort of type: `"integer"`, `"number"`, `"string"`, `"boolean"`, `"array"`, `"map"`, `"set"`, `"tuple"`, `"class"`, `"enum"`, `"nullable"`, `"union"`, `"any"`, `"function"`, `"interface"` or `"other"` |
| `optional` | it may be left out when an object is made (it has a default value; `x?: T` has `null`) |
| `readonly` | it is `readonly` |

`kindOf<T>()` gives the `kind` of any type. Fields that are `private` are not listed.

`comptime for (const f of fieldsOf<P>()) { ... }` writes its body once for each field, in order.
In each copy, `f.name`, `f.type`, `f.kind`, `f.optional` and `f.readonly` are literals, and
`obj[f.name]` is the field itself: `obj.x` when the copy is for `x`, with that field's type, read
or assigned (on a `Map` it stays the map's key). `if (comptime ...)` whose condition is made of
these, literals, `==`, `!=`, `&&`, `||`, `!` and `kindOf<T>()` keeps only the side it picks before
that side is checked, so each copy has only code that fits its field.

```aevium
class Item {
    declare {
        name: string
        count: integer
        tags: string[]
        note?: string
    }
}

const it = Item { name: "pen", count: 3, tags: ["red", "blue"] }
const parts: string[] = []
comptime for (const f of fieldsOf<Item>()) {
    if (comptime f.kind == "array") {
        parts.push(`${f.name}=${it[f.name].join("|")}`)
    } else if (comptime f.kind == "nullable") {
        parts.push(`${f.name}=${it[f.name] ?? "-"}`)
    } else {
        parts.push(`${f.name}=${it[f.name]}`)
    }
}
print(parts.join(" "))
print(fieldsOf<Item>().map(f => `${f.name}: ${f.type}`).join(", "), kindOf<Item>())
```

```text
name=pen count=3 tags=red|blue note=-
name: string, count: integer, tags: string[], note: string || null class
```

### One function for every class

A generic function that uses `fieldsOf<T>()`, `kindOf<T>()`, `comptime for` or a type operator
(`keyof T`, `T[number]`, ...) on its own type parameter, or that calls such a function, is not
compiled as one piece of generic code: each call uses a copy made for the types it is called with
(once per list of types), and that copy is checked and compiled like a function written for that
type. So JSON, CSV, database rows and forms need no hand-written code per class:

```aevium
class Point {
    declare {
        x: number
        y: number
    }
}

class Person {
    declare {
        name: string
        age: integer
        home: Point
    }
}

// `"x,y"`-style rows, nested classes as their own columns
function csvRow<T>(v: T): string {
    const cells: string[] = []
    comptime for (const f of fieldsOf<T>()) {
        if (comptime f.kind == "class") {
            cells.push(csvRow(v[f.name]))
        } else {
            cells.push(`${v[f.name]}`)
        }
    }
    return cells.join(",")
}

function fromMap<T>(m: Map<string, string>): T {
    let out: T                       // starts as a T of zeros; the loop sets each field
    comptime for (const f of fieldsOf<T>()) {
        const text = m.get(f.name) ?? ""
        if (comptime f.kind == "number") {
            out[f.name] = number(text)
        } else if (comptime f.kind == "integer") {
            out[f.name] = integer(text)
        } else if (comptime f.kind == "string") {
            out[f.name] = text
        }
    }
    return out
}

const ann = Person { name: "Ann", age: 41, home: Point { x: 1.5, y: -2.0 } }
print(csvRow(ann))
const m: Map<string, string> = new Map([["x", "3.0"], ["y", "4.5"]])
const p = fromMap<Point>(m)
print(p.x + p.y, csvRow(p))
```

```text
Ann,41,1.5,-2.0
7.5 3.0,4.5
```

- `let out: T` without a value, set with `out[f.name] = ...` in a `comptime for` over
  `fieldsOf<T>()`: `out` starts as a `T` whose fields hold zeros (`0`, `""`, `false`, `[]`,
  `null`, empty maps and sets, objects of zeros; a field with a default value gets it).
- A function can call itself for a field's type (`csvRow(v[f.name])`): the copy for `Point` is
  made once and used by every caller. `T[number]` names the element type of an array type, and
  `NonNullable<T>` the type inside `T || null`, for the calls that take arrays and nulls apart.
- An error in a copy is reported once, with a note naming the copy (`in csvRow<Person>`).
- A `comptime const` (or `staticAssert`) inside such code is worked out once for all the copies, so
  it may not use `f` or the type parameter (E0479): write a plain `const`, which is a value of its
  own in each copy. `if (comptime ...)` conditions made of `f`'s parts and `kindOf<T>()` are fine.
- A generic function that is never called is checked only when a call makes a copy of it.
- Errors: E0478 (a type operator or `fieldsOf` / `kindOf` on something it cannot work on), E0479
  (`comptime for` over anything else than `fieldsOf<T>()`, or with `break` / `continue`: the body
  is copied, there is no loop to leave), E0485 (such a function used as a value, or called with a
  type parameter of a generic class's method, which is not copied).

## The words are names elsewhere

`comptime` is a word only before `const`, `function` and `for` on the same line, or right after
the `(` of an `if`; `keyof` only at the start of a type; `staticAssert`, `embed`, `embedBytes`,
`fieldsOf` and `kindOf` are built-in functions that a program's own function of the same name
replaces. Code that uses these as names keeps working, and no `av fix` step is needed.

## Limits

- A compile-time value may take 10,000,000 steps (loop rounds and calls), and recursion may go
  20,000 calls deep. While it is worked out, a text may have 16 Mi characters, an array made of others or
  of the parts of a text 4 Mi values, and everything together may take 1 GiB of memory (looked at before a step that may
  need much, so the compiler can hold up to about twice that for a moment).
- A stored value may have 1,000,000 values and 16 MiB of text in all; `embedBytes` reads files of
  up to 128 MiB (a call of its own, `const font = embedBytes("f.ttf")`, is not such a value and
  costs only its bytes; inside another compile-time value it counts one value per byte).
- A `comptime const` inside a function is worked out after all top-level ones, and cannot use the
  function's variables, parameters or type parameters (only its `comptime const`s before it).
- In a file with `typing = "static"`, a `comptime const` needs its type written (since language
  0.5; a project recorded as 0.4 still accepts it without one until `av fix`).
