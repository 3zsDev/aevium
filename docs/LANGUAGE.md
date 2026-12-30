# The Aevium language

> **Looking for details?** [`docs/reference/`](reference/README.md) is the full reference: one
> page per topic, every method and library function with its edge cases, and an index.
>
> **Know TypeScript?** [Coming from TypeScript](guide/coming-from-typescript.md) lists in one
> table the forms that are spelled differently in Aevium.

This is the reference for the language as the compiler in this repository implements it. Every
code block marked `aevium` is a complete program, and each one is run before a release, so what is
written here is what the compiler does.

The idea of the language: by default you write plain code and the compiler works out the rest
(types, sizes, memory). When you need control, every default can be replaced by an explicit
choice: the exact size and signedness of a number, the bytes of a file, the layout of an object.

## 1. Running code

```text
av app.av                 run with the interpreter (starts instantly; best for development)
av build app.av           make a program for this computer, in dist/ (`--os`, `--arch`: for another)
av run app.av -t js       compile to JavaScript and run with Node
av run app.av -t wasm     compile to WebAssembly (plus a JS module that loads it) and run
av run app.av -t native   compile to C, then to an executable, and run
av check app.av           report errors without running
av debug app.av           step through it in the debugger
av profile app.av         show where its time goes
av test                   run every testX function under tests/ (`av test tests/ word`: only
                          tests with `word` in their name; beforeEach() / afterEach() run
                          around every test of their file)
av bench                  time every benchX function (ns per run)
av fmt, av doc, av internal    format code, print documentation, list the built-in library
```

All ways of running print the same output; the few differences are listed under
[targets](reference/targets.md#known-differences-between-targets). An error report has the source line and a
stack trace, except in programs of Aevium's own backends (what plain `av build` makes), which print the message
and the place.

## 2. Values and types

| Type | What it holds | Size in native code |
|---|---|---|
| `integer` | whole numbers, 64 bits, signed | 8 bytes |
| `number` | floating-point numbers, 64 bits | 8 bytes |
| `i8` `i16` `i32` | signed whole numbers of 8, 16, 32 bits | 1, 2, 4 bytes |
| `u8` `u16` `u32` `u64` | unsigned whole numbers | 1, 2, 4, 8 bytes |
| `f32` | floating-point number, 32 bits | 4 bytes |
| `usize` | unsigned, the size of a pointer: for C declarations (C `uintptr_t`; like a `u64` outside native code) | 8 bytes (4 on 32-bit systems) |
| `boolean` | `true` or `false` | 1 byte |
| `string` | text (UTF-8) | 16 bytes: a pointer and a length |
| `T[]` | an array of `T` | 8 bytes: a reference |
| `T \|\| null` | a `T`, or `null` | 8 bytes |
| `A \|\| B`, `"up" \|\| "down"` | an `A` or a `B` (a union); one of these literals | as `any`; as the literals' type |
| `(A, B)` | a tuple | a reference to an object |
| `(A) => B` | a function taking `A` and returning `B` | a reference |
| `any` | a value of any type, checked while the program runs | a reference |
| `void` | nothing (a function that returns no value) | |

You rarely write types: `const n = 5` is an `integer`, `const x = 1.5` is a `number`. A type is
needed on function parameters, on empty collections, and wherever you want something other than
the default.

```aevium
const count = 3              // integer
const ratio = 0.5            // number
const small: u8 = 200        // an 8-bit unsigned number
const name = "Ada"           // string
const scores: integer[] = [] // an empty array needs its type
print(count, ratio, small, name, scores)
```

Numbers can be written in hexadecimal `0xFF`, binary `0b1010` and octal `0o17`. A `_` between two
digits makes a long number easier to read: `10_000`, `1_000.5`, `0xFF_FF` (`1__0`, `10_` and `0x_FF`
are error E0005).

A whole number can be used where a `number` is expected (language 0.4): a variable or parameter
declared `number`, the items of a `number[]`, next to a `number` in arithmetic. Its value is
converted, exactly up to 2^53. This holds for `integer` and the sized whole numbers of up to 32
bits; the other way (`number` to `integer`) is always written: `integer(x)`, `Math.round(x)`.

```aevium
function area(w: number, h: number): number => w * h
const count = 3
print(count * 2.5, area(count, 2), [1, count, 0.5])
```

### Type aliases

`type Name = Type` gives a type another name, usable wherever a type is written; it stands for
the same type (values of the two mix). Aliases can have type parameters, and `export type`
shares one with other files. They are declared at the top level of a file. (`type` is a word only
at the start of such a line; elsewhere it can be a name.)

```aevium
type UserId = integer
type Pair<T> = (T, T)
type Handler = (string) => void
function nextId(id: UserId): UserId => id + 1
const corners: Pair<integer> = (0, 10)
const shout: Handler = s => print(s.toUpperCase())
shout(`${nextId(41)} ${corners}`)
```

### Unions and literal types

`A || B` is a value that is an `A` or a `B` (`string || number`, `Circle || Square`,
`integer || string || null`). A value of each part goes into it. To use it as one of its parts,
find out which one it is: with `is` (§9; in the `else` branch the other parts are left), or with a
`switch` that has a type case for each part. `==` and `print` see the value inside.

A literal is a type too: `"up"`, `3`, `-1`, `true`. `type Dir = "up" || "down"` holds only those
two strings. Such a value is stored as its base type (a `Dir` is a `string`, and goes where a
`string` is wanted, with the methods of a `string`); only a literal written where the type is
wanted becomes one (a `string` variable does not, even with the right text). Parts mix:
`"auto" || integer`.

```aevium
type Dir = "up" || "down" || "left" || "right"

function turn(d: Dir): Dir {
    switch (d) {
        case "up": return "right"
        case "right": return "down"
        case "down": return "left"
        case "left": return "up"
    }
}

function describe(v: integer || string || null): string {
    if (v == null) { return "nothing" }
    if (v is string) { return `text ${v.toUpperCase()}` }
    return `the number ${v + 1}`                      // only `integer` is left
}

function width(w: "auto" || integer): integer {
    switch (w) {
        case "auto": return 100
        case n: integer: return n
    }
}

print(turn("up"), describe("hi"), describe(41), describe(null), width("auto"), width(30))
```

- A `switch` on a union or a literal type without `default:` names every part (error E0322
  lists the missing ones), as for an enum. A case that can never match (`case "sideways":` on a
  `Dir`) is error E0378.
- The parts can be `integer`, `number`, `boolean`, `string`, classes, enums, literals and
  `null`, all of which `is` can test (§9). Arrays, functions, interfaces, maps and sized numbers
  cannot be a part, nor `integer` together with `number` (JavaScript cannot tell `2.0` from `2`):
  E0118. For those, use an `enum` with data. A whole `number` held in an `any` or a union prints
  with its point (`2.0`), as a `number` does (a whole number read from JSON prints `2`).
- A union goes into a wider union, never into one of its parts: `const n: integer = u` is an
  error until `u` is known to be an `integer`. Arithmetic on a union is an error for the same
  reason. A union of literals of one type goes where that type is wanted.
- `integer || string || Error` is a result or an error (§11) whose value is `integer || string`:
  a last part that is an error class makes a `T || Error`.
- Stored as an `any` on every target (§16), except a union of literals of one type, which is that
  type.

### Types made from other types: `keyof`, `P["x"]`, `Partial`, `Pick`, `Omit`, `Record`, `Readonly`

As in TypeScript, a type can be made from a class's fields. The compiler works these out; nothing
is left of them when the program runs.

| Written | Is |
|---|---|
| `keyof P` | the names of P's fields, as literal types: `"x" \|\| "y"` |
| `P["x"]` | the type of field `x` |
| `T[number]` | the element type of an array type: `string[][number]` is `string` |
| `NonNullable<T>` | `T` without `\|\| null` |
| `Partial<P>` | a class with P's fields, each one optional (`x?: T`) |
| `Pick<P, "x" \|\| "y">` / `Omit<P, "z">` | a class with only those fields / without them |
| `Record<"a" \|\| "b", V>` | a class with fields `a` and `b` of type `V` (for keys known only while the program runs, `Map<string, V>`) |
| `Readonly<P>` | P itself, but fields cannot be assigned through this variable, parameter, field or result (E0382) |

```aevium
class Point {
    declare {
        x: number
        y: number
    }
}

function axis(k: keyof Point): string => `axis ${k}`

function moved(p: Readonly<Point>, by: Partial<Point>): Point {
    return Point { x: p.x + (by.x ?? 0.0), y: p.y + (by.y ?? 0.0) }
}

const onlyX: Pick<Point, "x"> = { x: 1.5 }
const totals: Record<"red" || "blue", integer> = { red: 1, blue: 2 }
const p = moved(Point { x: 1.0, y: 1.0 }, { y: 2.0 })
print(axis("y"), p.x, p.y, onlyX.x, totals.red + totals.blue)
```

`Partial`, `Pick`, `Omit` and `Record` take a class written by name (not a type parameter); they
leave out `private` fields, as `keyof` does. Details: [types](reference/types.md#types-made-from-other-types).

### Sized numbers

`integer` and `number` are the defaults. The sized types exist for when the exact size matters:
file formats, network packets, hardware, large arrays.

- **Arithmetic wraps around** at the type's size, as it does on the machine: `u8` 250 + 10 is 4.
- **A value of a sized type is always in its range.** A literal that does not fit is a compile
  error. (One exception: `u64` accepts any 64-bit pattern, so `0xFFFF_FFFF_FFFF_FFFF` can be
  written; a hex or binary literal that large is a negative number when used as an `integer`.)
- **Nothing converts on its own** (except a whole number of up to 32 bits used as a `number`).
  `a + b` needs both sides to have the same type. Convert with the type's name: `u8(x)`,
  `i32(x)`, `integer(x)`, `number(x)`, `f32(x)`. Converting keeps the low bits (`u8(300)` is
  44); a float loses its fraction first.
- **Overflow can be checked**: with `overflow = "check"` (or `"use checked overflow"`), a result
  that does not fit stops the program instead of wrapping around (section 17).
- **A literal takes the type it is used as**: in `x + 1` with `x: u8`, the `1` is a `u8`.

```aevium
const a: u8 = 250
print(a + 10)                    // 4: wrapped around at 256
let c: i8 = 127
c += 1
print(c)                         // -128
print(u8(300), i8(200), u8(-1))  // 44 -56 255: the low 8 bits
const zero: u64 = 0
print(zero - 1)                  // 18446744073709551615: the largest u64
const third: f32 = 1.0
print(third / 3.0)               // 0.33333334: 32 bits of precision
print(integer(a) * 1000)         // convert to do wider arithmetic
```

On the JS and wasm targets a `u64` is held as a BigInt so that it stays exact. `integer` on
those two targets is exact up to 2^53 (a JavaScript number).

`integer` itself also wraps around when a result does not fit in 64 bits:
`9223372036854775807 + 1` is `-9223372036854775808` on the interpreter and native targets
(on the JS and wasm targets such values are not exact anyway). The `sum()` of an array of sized
whole numbers is an `integer`, so adding up `u8` bytes does not wrap at 256.

Limits of the sized types today: they cannot be `Map` keys or be filled in by a typed
`json.parse` (both are compile errors), and `**` needs `integer` or `number` (convert first).
One known difference between targets: on JS and wasm, an `f32`
printed from inside generic code or through an `any` shows all the digits of the value it holds
(`0.10000000149011612`) where the other targets print `0.1`, because JavaScript has only one
number type.

### Big integers: `bigint` and `123n`

A whole number followed by `n` (`123n`, `0xFFn`, `1_000n`) is a `bigint`, a whole number of any
size, as in TypeScript. The operators are `+ - * / %`, `**`, the comparisons and unary `-`;
`/` rounds towards zero. A `bigint` and a number do not mix (E0301): `bigint(x)` makes one from an
`integer`, `integer(b)` and `number(b)` go back (an error above 2^53). No import is needed;
`internal.bigint` has the rest (hex text, bytes, `modPow`, primes). See
[numbers](reference/numbers.md) and [internal.bigint](reference/internal-bigint.md).

```aevium
const big: bigint = 2n ** 80n + 1n
print(big, big % 1000n, bigint(5) * 3n, integer(big % 100n))
// 1208925819614629174706177 177 15 77
```

## 3. Variables

`const` cannot be assigned again; `let` can. Semicolons are optional: a statement ends at the
end of the line. A name can be declared only once in a block (E0323, language 0.4); an inner
block may declare a name of an outer one.

```aevium
const limit = 10
let total = 0
total += limit
total++
print(total)
```

A block `{ ... }` is an expression whose value is its last line, so `if` and blocks produce
values:

```aevium
const n = 7
const kind = if (n % 2 == 0) { "even" } else { "odd" }
const area = {
    const w = 3
    const h = 4
    w * h
}
print(kind, area)
```

### Taking values apart

A pattern after `const` / `let` makes one variable per part: `(a, b)` for a tuple, `[a, b]` and
`[first, ...rest]` for an array (a missing item stops the program like `xs[i]`), `{ x, y }` and
`{ x: px }` for the fields of an object (`{ x, ...rest }`: `rest` is a `Map<string, any>` of the
other fields, language 0.6); `_` skips a part, and patterns nest. The same patterns
work for function parameters and in `for` loops. A tuple or array of variables (or fields, or
items) on the left of `=` sets them all, after the right side is computed: `(a, b) = (b, a)`
swaps.

```aevium
class Point { declare { x: integer, y: integer } }
const [first, ...rest] = [1, 2, 3]
const { x, y: height } = Point { x: 3, y: 4 }
const (name, (left, right)) = ("pair", (5, 6))
function norm({ x, y }: Point): integer => x * x + y * y
let a = 1
let b = 2
(a, b) = (b, a)
print(first, rest, x, height, name, left + right, norm(Point { x: 1, y: 2 }), a, b)
```

### Names and style

A name is letters, digits and `_`, and does not start with a digit. The style is one for the
whole language, the library included (language 0.7):

| What | Spelling | Examples |
|---|---|---|
| functions, methods, variables, parameters, fields, modules | `camelCase` | `readFile`, `firstName`, `glyphRaster` (`internal.glyphRaster`) |
| classes, interfaces, enums, type parameters | `PascalCase` | `Point`, `HttpResponse` |
| constants (`const` at the top of a file, enum members) | `UPPER_SNAKE_CASE` | `MAX_SIZE`, `Color.DARK_RED` |

Acronyms are words in your own names (`readJson`, `parseUrl`). A name that copies a browser API
keeps the browser's spelling (`innerHTML`, `getElementById`). A name that starts with `_` keeps
the `_` (`_unused`). The names of `extern` functions, of `--shared` exports and of the handlers a
target expects (`main`, `systick_handler`) are the names of the other side, as they are there.
The compiler does not rename your code, but a declaration in snake_case warns (W0018);
`av fix` renames the library names you use, and `av fix --names` also
renames your own snake_case declarations and every use of them (W0018 lists what it would change).

## 4. Operators

| | |
|---|---|
| Arithmetic | `+ - * / %`, `**` (power). `/` on whole numbers drops the fraction: `7 / 2` is `3` (a project or file can choose exact division instead, see section 17). `div(a, b)` is whole-number division everywhere |
| Comparison | `== != < <= > >=` (`==` compares numbers of different types by value; `===` and `!==` want one type on both sides). `<` and `<=` (or `>` and `>=`) can be chained: `0 <= x < 10` means `0 <= x && x < 10`, with `x` written once (in TypeScript it compares a boolean with `10`). The middle must be safe to work out twice (a name, field, element, literal or arithmetic of those: E0324), and a chain does not mix directions or use `==` (E0304) |
| Logic | `&& \|\| !` |
| Bits | `& \| ^ ~ << >> >>>`, on any whole-number type |
| Assignment | `= += -= *= /= %=`, `&= \|= ^= <<= >>= >>>=`, `++`, `--` |
| Null | `a ?? b` (b when a is null), `a?.b` (null when a is null), `a!` (a, which must not be null) |
| Spread | `[...xs, 4]`, `f(...args)` (to a rest parameter), `Point { ...p, x: 5 }` |
| Type test | `x is Type`, `!(x is Type)`; `x is Enum.Variant` (one variant), `x is Enum.Variant(a, b)` in an `if` / `while` condition (names its values) (see section 9) |
| Other | `cond ? a : b`, `x \|> f(y)` (means `f(x, y)`), ranges `0..5` and `0..=5` |

Operands are evaluated left to right, on every target: the two sides of an operator, the
arguments of a call (after the function or object it is called on) in the order they are
written, also when they are given by name (`f(b: g(), a: h())` runs `g()` first), then the
default values of the parameters left out, in parameter order; the elements of an array, the
fields of `Point { ... }` in the order they are written (not the order of the class; the default
values of the fields left out come after them), and the parts of a `${...}` string. `&&`, `||`,
`??`, `?.` and `?:` evaluate their right side or branch only when it is needed. (One exception:
the named arguments of `a?.m(...)`, which runs only when `a` is not null, are evaluated in
parameter order. Before language 0.3, all named arguments were.)

- *Assignment.* In `x = v` and `x += v`, the parts of the target come first, each once: in
  `xs[i()] += f()` that is `xs`, then `i()`, then `f()`; only then is the element read (for
  `+=`), combined and written. So in `x += f()`, `f()` runs first and `x` is read after it, and
  an index that is out of range is reported when the element is read or written, after the value
  was computed.
- *`print`.* All arguments are evaluated, in order, and then printed: an array or object shows
  as it is when `print` runs. `print(xs, xs.pop())` with `xs = [1, 2, 3]` prints `[1, 2] 3`, as
  a function of your own that receives the same array would see it. A `${...}` string is
  different: each part is turned into text when it is evaluated, so `` `${xs} ${xs.pop()}` ``
  is `"[1, 2, 3] 3"`.

```aevium
let log: integer[] = []
function mark(n: integer): integer {
    log.push(n)
    return n
}
class P { declare { a: integer, b: integer } }
function f(a: integer, b: integer, c: integer = mark(10)): integer => a + b + c
const xs = [10, 20, 30]
xs[mark(1)] += mark(2)
const p = P { b: mark(3), a: mark(4) }
print(mark(5) + mark(6) * mark(7), xs, p.a, f(b: mark(8), a: mark(9)), log)
const ys = [1, 2, 3]
print(ys, ys.pop())
const zs = [1, 2, 3]
print(`${zs} ${zs.pop()}`)
```

```text
47 [10, 22, 30] 4 27 [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
[1, 2] 3
[1, 2, 3] 3
```

Dividing a whole number by zero stops the program with an error (it can be caught).
`div(a, b)` takes two whole numbers of the same type and drops the fraction, rounding toward
zero: `div(7, 2)` is `3`, `div(-7, 2)` is `-3`. To divide two whole numbers and keep the
fraction, convert them: `number(a) / number(b)`. There is no
"truthiness": conditions must be `boolean`, so write `if (n != 0)`.

Bit operators work on every whole-number type, with both sides of the same type. `>>` keeps the
sign of signed types; `>>>` always fills with zeros. A shift count uses only the low bits the
type's width needs (a `u8` shifts by 0 to 7, an `integer` by 0 to 63). Precedence, from tightest:
`* / %`, `+ -`, `<< >> >>>`, `&`, `^`, `|`, then comparisons. So `x & 1 == 0` means
`(x & 1) == 0` (in C and JavaScript it would mean `x & (1 == 0)`).

```aevium
const flags: u8 = 0b1100_1010
print(flags & 0x0F, flags | 1, flags ^ 0xFF, ~flags, flags << 1, flags >> 3)
print(1 << 40, -16 >> 2, -16 >>> 60, 0xFF00 >> 8)
let mask = 1
mask <<= 4
mask |= 3
print(mask, (mask & 16) != 0)
```

## 5. Strings

```aevium
const name = "Ada"
const greeting = `Hello ${name}, you have ${1 + 2} messages`
print(greeting)
print(name.length, name.toUpperCase(), name[0], name.includes("d"))
print("a,b,c".split(","), "  padded ".trim(), "ab".repeat(3))
for (const ch of "hé") {
    print(ch)
}
```

Strings are immutable. Indexing and `length` count characters, not bytes. `length` is a property (no `()`); the
methods are `toUpperCase`, `toLowerCase`, `trim`, `trimStart`, `trimEnd`, `includes`, `startsWith`,
`endsWith`, `split`, `replaceAll`, `repeat`, `chars`, `lines`, `indexOf`, `lastIndexOf`, `isEmpty`,
`slice`, `padStart`, `padEnd`, `codePointAt`, `at` (`s.at(-1)` counts from the end). `s[1..3]` is
`s.slice(1, 3)`.

A number is written with a fixed number of decimals by `x.toFixed(2)` (`(3.14159).toFixed(2)` is
`"3.14"`, with JavaScript's rounding on every target), and lined up with `padStart`:
`x.toFixed(2).padStart(8)`.

Escapes: `\n \t \r \0 \\ \" \' \` \$`, `\u{1F600}`, and by number `\x41` (two hex digits) and
`\u0041` (four). A raw string `r"C:\path"` (or `r'...'`) keeps every backslash as it is.

```aevium
print("\x41\u0042\u{43}", r"C:\new\temp", "héllo".at(-1), "abcdef"[2..4])
```

To build a very large string, collect the pieces in a `string[]` and `join("")` them. `s += x`
in a loop is fast in compiled code but copies the string each time in the interpreter.

## 6. Control flow

```aevium
let out = ""
for (const i of 0..5) {            // 0, 1, 2, 3, 4
    if (i == 1) { continue }
    if (i == 4) { break }
    out += `${i} `
}
for (let i = 10; i > 7; i--) {
    out += `${i} `
}
let n = 3
while (n > 0) {
    n -= 1
}
for (const word of ["x", "y"]) {
    out += word
}
print(out, n)
```

`do { ... } while (cond)` tests after the body, so it runs at least once. A label before a loop
(`outer: for (...)`) lets `break outer` / `continue outer` reach it from inner loops. A counting
`for` can declare several variables and run several updates. A `for ... of` goes through arrays,
strings, ranges and maps (each entry a `(key, value)` tuple), and its variable can be a pattern.

```aevium
let tries = 0
do {
    tries += 1
} while (tries < 3)
outer: for (const i of 0..3) {
    for (const j of 0..3) {
        if (j > i) { continue outer }
        if (i == 2) { break outer }
        print(i, j)
    }
}
for (let lo = 0, hi = 6; lo < hi; lo += 2, hi -= 2) {
    print(lo, hi)
}
const ages: Map<string, integer> = new Map()
ages["ann"] = 31
for (const (who, age) of ages) {
    print(who, age, tries)
}
```

A range used as a value is the array of its numbers (`0..5` is `[0, 1, 2, 3, 4]`); `step` counts
in steps, and a negative step counts down (`10..0 step -3` is `[10, 7, 4, 1]`; `10..0` without a
step is an error, E0961, since language 0.6). Inside `[ ]`
after an array or string, a range is a slice: `xs[1..3]`, `xs[2..]`, `xs[..=1]`.

```aevium
const xs = [10, 20, 30, 40]
print(1..4, 0..=10 step 5, 3..0 step -1, xs[1..3], xs[2..], xs.at(-1))
for (const i of 0..10 step 4) {
    print(i)
}
```

`defer call` (language 0.4) runs the call when the block it is written in is left, however it is
left (its end, `return`, `break`, `continue`, an error); several run the other way round. The
loop variable can have its type written: `for (const x: integer of xs)`. `for (x in xs)` is
refused since language 0.7 (E0131; `av fix` writes `of`).

```aevium
function work(n: integer): integer {
    defer print("cleanup")
    if (n > 5) { return n * 2 }
    n + 1
}
for (const x: integer of [1, 9]) {
    print(work(x))
}
```

`using name = value` (language 0.7) is `const name = value` and `defer name.close()`: the value's
`close()` runs when the block is left, also by an error, and several close in reverse order. A
type without a `close()` method is an error (E0310); `using` at the top of a file is E0129.

```aevium
class Res {
    declare { name: string }
    function close() { print(`close ${this.name}`) }
}
function demo() {
    using a = Res { name: "a" }
    using b = Res { name: "b" }
    print("body")
}
demo()
```

## 7. Functions

```aevium
function add(a: integer, b: integer): integer {
    return a + b
}
// One-liners use `=>`.
function double(n: integer): integer => n * 2
// Default values, and arguments passed by name.
function greet(name: string, greeting: string = "Hello"): string => `${greeting}, ${name}!`

const square = (x: integer) => x * x          // a lambda (function value)
const numbers = [1, 2, 3].map(x => x * 10)    // types of lambda parameters are worked out

print(add(1, 2), double(4), greet("Ada"), greet("Bob", greeting: "Hi"), square(5), numbers)
```

A function's return type is written after the parameters; a function without one returns nothing
(lambdas are different: their return type is worked out). Functions are values: they can be
stored, passed and returned. A lambda can use and change the
variables around it (a closure). A function named `main` runs automatically after the top-level
statements; it may take `args: string[]` (the command-line arguments) and return an `integer`
(the exit code).

`...name: T[]` as the last parameter takes the remaining arguments as an array; `...xs` passes
an array's items to it. A function declared inside a function holds a lambda: it sees the
variables around it, and can call itself when its parameter and result types are written (so can
a lambda stored in a `const` or `let`: `const fact = (n: integer): integer => ... fact(n - 1)`).
Parameters can be patterns (`({ x, y }: Point)`), with defaults for missing parts
(`([a, b = 0]: integer[])`).

**Optional parameters.** `b?: integer` is `b: integer || null = null` (a trailing parameter; a
parameter after it needs a default too, E0135). A lambda has defaults and `?` parameters as
well: `const add = (a: integer, b = 2) => a + b`. The call may leave those arguments out when it
names the `const` that holds the lambda (`add(1)`); a lambda reached through a function-typed
value has the full type `(integer, integer) => integer`, and a call through that type gives
every argument (E0315 otherwise). An interface method has no defaults (E0135).

**Optional fields.** `declare { y?: number }` is `y: number || null = null`.

```aevium
function log(level: string, ...parts: string[]) {
    print(level, parts.length, parts.join(" "))
}
log("info", "a", "b")
log("warn")
const words = ["x", "y"]
log("error", ...words, "z")
function outer(n: integer): integer {
    function twice(k: integer): integer => k * 2 + n
    return twice(1)
}
print(outer(10))
```

### Generators and iterators: `function*`, `yield`, `next()`

An *iterator* is any object with a method `next()` that takes nothing and gives `T || null`:
`for (const x of it)` calls it until it gives `null`. A *generator* `function* name(): Iterator<T>`
makes one: each `yield value` gives a value, and the body goes on from there at the next
`next()`; its end (or `return`) gives `null`. `yield* xs` gives every value of another iterator,
an array, a range or a string. Generator methods give a class a loop: `for (const x of
list.items())`. A `yield` stands as a statement in blocks, `if`/`else`, `while` and `for` loops,
and in a `try` block. Inside `catch`, `finally` or `switch` it is error E0492, and it cannot be
part of an expression.
Values cannot be `null` (it ends the loop), so `Iterator<T || null>` is refused (E0491).

```aevium
function* evens(limit: integer): Iterator<integer> {
    for (let n = 0; n < limit; n += 2) {
        yield n
    }
    yield* [100, 200]
}
class Span {
    declare { lo: integer, hi: integer }
    function next(): integer || null {
        if (this.lo >= this.hi) { return null }
        this.lo += 1
        return this.lo - 1
    }
}
const got: integer[] = []
for (const n of evens(5)) { got.push(n) }
for (const n of Span { lo: 7, hi: 9 }) { got.push(n) }
print(got)
```

### Compile time: `comptime`, `staticAssert`, `embed`

`comptime const NAME = expression` is worked out by the compiler, once, while it compiles; the
program contains only the result, as a literal (numbers, text, arrays, tuples, class objects,
enums, maps and sets, nested), so every target runs the same value. Any function may be called
there as long as what runs only computes: no output, input, files, clock, random numbers,
processes, network, `extern`, `asm` or raw memory (error E0470). `comptime function` is a promise
that a function only computes, checked where it is written even before it is used. A `const`
made of literals and operators (`const SIZE = 64 * 2`) is known at compile time without the
word, so it can be an array size (`u8[SIZE]`; `[]` gives that many zeros).
`staticAssert(condition, message)` stops the build when the condition is false (E0473).
`embed("file.txt")` / `embedBytes("file.bin")` read a file next to the source while compiling.
An error while working out a value is a compile error at that place, with a note saying where in
the code it happened. The words are names everywhere else. Details:
[compile time](reference/compile-time.md).

```aevium
comptime function powersOfTwo(n: integer): integer[] {
    const out: integer[] = []
    for (let i = 0; i < n; i++) {
        out.push(1 << i)
    }
    return out
}

comptime const POWERS = powersOfTwo(10)
const SIZE = 4 * 2
const buffer: u8[SIZE] = []
staticAssert(SIZE % 8 == 0, "SIZE must be a multiple of 8")
print(POWERS, buffer.length)
```

### Code from a type's fields: `fieldsOf`, `comptime for`

`fieldsOf<P>()` lists the fields of class `P` while compiling: an array of `FieldInfo` (`name`,
`type` as text, `kind`, `optional`, `readonly`). `comptime for (const f of fieldsOf<P>()) { ... }`
writes the body once per field: there `f.name` and the others are literals, `obj[f.name]` is the
field itself (read or assigned, with its own type), and `if (comptime f.kind == "string")` keeps
only the side it picks. `kindOf<T>()` gives the kind of any type (`"integer"`, `"number"`,
`"string"`, `"boolean"`, `"array"`, `"map"`, `"class"`, `"enum"`, `"nullable"`, ...). A generic
function that does this with its own type parameter is copied by the compiler for each type it is
called with, so one function serves every class: JSON, CSV, database rows and forms need no
hand-written code per type.

```aevium
class Point {
    declare {
        x: number
        y: number
        label: string
    }
}

function toMap<P>(p: P): Map<string, string> {
    const m: Map<string, string> = new Map()
    comptime for (const f of fieldsOf<P>()) {
        m.set(f.name, `${p[f.name]}`)
    }
    return m
}

function fromMap<P>(m: Map<string, string>): P {
    let p: P                                // starts as a P of zeros, set field by field
    comptime for (const f of fieldsOf<P>()) {
        const text = m.get(f.name) ?? ""
        if (comptime f.kind == "number") {
            p[f.name] = number(text)
        } else if (comptime f.kind == "string") {
            p[f.name] = text
        }
    }
    return p
}

const m = toMap(Point { x: 1.5, y: 2.0, label: "a" })
const back = fromMap<Point>(m)
print(m.get("x"), back.y, back.label, fieldsOf<Point>().map(f => f.name))
```

Details: [compile time](reference/compile-time.md#code-from-a-types-fields-fieldsof-and-comptime-for).

### Doing several things at once: `spawn`, `Channel`, `parallel`

`spawn { ... }` starts a **task**: the block runs while the rest of the program goes on. Tasks
do not share data. A task gets its own copies of the `const` values it uses, and values go from
task to task through a **channel** or come back as the task's result. So two tasks can never
change the same object at the same moment, and there is nothing to lock.

```aevium
function sizeOf(word: string): integer {
    return word.length * 10
}

// A task and its result.
const answer = spawn { 6 * 7 }
print(answer.wait())

// Several tasks send to one channel.
const words = ["task", "channel", "parallel"]
const sizes = Channel<integer>()
for (const word of words) {
    spawn { sizes.send(sizeOf(word)) }
}
let total = 0
for (const _ of words) {
    total += sizes.receive()
}
print(total)

// The common case in one line: one call per item, results in the order of the items.
print(parallel(words, sizeOf))
print(parallel([1, 2, 3], n => n * n))

// A channel that is closed ends the loop over it.
const lines = Channel<string>(2)        // room for 2: `send` waits while it is full
spawn {
    for (const word of words) {
        lines.send(word.toUpperCase())
    }
    lines.close()
}
for (const line of lines) {
    print(line)
}
```

```text
42
190
[40, 70, 80]
[1, 4, 9]
TASK
CHANNEL
PARALLEL
```

- **`spawn { ... }`** gives a `Task<T>`; `task.wait()` waits for it and gives the block's value.
  The block may use `const` values from outside (it gets copies), not `let` variables, `this`
  or a `ref`.
- **`Channel<T>()`**: `send(value)` puts a copy in, `receive()` waits for the next value,
  `close()` says that nothing more comes, `tryReceive()` never waits (`null` when nothing is
  there right now; language 0.6), `receiveWithin(ms)` gives `null` when nothing came in time. `for (const x of
  channel)` takes every value until the channel is closed.
- **`parallel(items, f)`** calls `f` (a lambda or the name of a function) for every item at the
  same time. **`sleep(ms)`** pauses one task.
- **`select { x from ch => ..., after ms => ..., closed => ... }`** waits until one of several
  channels has a value and runs that arm (the first ready one in the order written); `after`
  runs when nothing came in time, `closed` when every channel is closed and empty. `break`,
  `continue` and `return` in an arm work as in an `if`.
- **`task.waitWithin(ms)`** gives the result, or `null` when the time ran out (a `Task<void>`:
  whether it ended). **`task.cancel()`** asks a task to stop: its next wait raises a
  `Cancelled` error, which it may catch to clean up (`defer` runs); `cancelled()` tells a task
  whether it was asked.
- **Errors.** An error in a task is raised by `wait()` in the task that waits; `parallel` raises
  the error of the first item that failed. An error nobody waited for is reported when the
  program ends. A program waits for its tasks before it ends; when every task waits and none
  can go on, it stops with `error: all tasks are waiting` instead of hanging.
- **Top-level variables belong to the main task**: a function that a task calls can read a
  top-level `const` number, boolean, string or channel, and no other top-level variable.
- In **native code** every task is a thread, and tasks run on several processor cores. On the
  interpreter, JS and WebAssembly they take turns. A program that does not depend on which
  task is faster prints the same everywhere.

The words are ordinary names (a program's own `parallel` or `Channel` keeps working;
`select`, `from`, `after` and `closed` are words only inside `select { ... }`). The
reference page [Concurrency](reference/concurrency.md) has the details.

## 8. Data types and classes

`class` declares every type of object: its fields in one `declare { }` block at the top, then a
constructor and methods. A class with only `declare` is plain data, made with `Point { x: 1.0, y: 2.0 }`
(language 0.7 removed `define` and `create`).

```aevium
class Point {
    declare {
        x: number
        y: number
    }
}

class Account {
    declare {
        owner: string
        balance: number
        static count: integer = 0
    }

    constructor(owner: string) {
        self.owner = owner
        self.balance = 0.0
        Account.count += 1
    }
    function deposit(amount: number) {
        self.balance += amount
    }
    function describe(): string => `${self.owner}: ${self.balance}`
    static function open(owner: string): Account => new Account(owner)
}

class Savings extends Account {
    declare {
        rate: number
    }

    constructor(owner: string, rate: number) {
        super(owner)
        self.rate = rate
    }
    function describe(): string => `${super.describe()} at ${self.rate}`
}

const p = Point { x: 1.0, y: 2.0 }          // build from fields
const acct = Account.open("Ada")
acct.deposit(50.0)
const s = new Savings("Bob", 0.02)
print(p, p.x + p.y, acct.describe(), s.describe(), Account.count)
```

Objects are references: assigning one to another variable does not copy it. `==` compares
arrays by their content (item by item), and objects by identity unless the class has
`operator ==`, which is then used everywhere they are compared (`!=`, `T || null`, arrays,
`includes`, `indexOf`); a `value class` compares by content. `Point { ...p, x: 5.0 }` makes a new object with the fields of `p`, except those written
after it (`...` comes first).

```aevium
class Point {
    declare {
        x: number
        y: number
    }

    operator ==(other: Point): boolean => self.x == other.x && self.y == other.y
}
const p = Point { x: 1.0, y: 2.0 }
const moved = Point { ...p, x: 5.0 }
print(p, moved, p == Point { x: 1.0, y: 2.0 }, [1, 2] == [1, 2])
```

Where the type is already known (an argument, a variable or field with a written type, a
`return`, an element of an array of a known type), the name can be left out (language 0.6):
`{ x: 1.0, y: 2.0 }` is then a `Point`, checked like `Point { ... }`. The braces are an object
only when they start with `name:` or `...` (`{}` and `{ x }` are blocks); with no known type it
is error E0960 ([objects](reference/objects-and-define.md#without-the-type-name)).

```aevium
class Point { declare { x: number, y: number } }
function len2(p: Point): number => p.x * p.x + p.y * p.y
const ps: Point[] = [{ x: 3.0, y: 4.0 }]
print(len2({ x: 1.0, y: 2.0 }), len2(ps[0]))
```

### Operators and `toString()`

Methods may be written inside a `class` (also `enum`). `operator +(other: T): R` gives a
type its own `+` (also `-`, `*`, `/`, `%`, `**`, `==`, `<`, `[]`, and `operator -()` for `-a`); `!=`,
`>`, `<=` and `>=` come from `==` and `<`. `toString(): string` is what `print`, `${...}` and
`string(x)` show, also for objects inside printed arrays, maps, tuples and other objects
(language 0.5).

```aevium
class Vec {
    declare {
        x: number
        y: number
    }

    operator +(other: Vec): Vec => Vec { x: self.x + other.x, y: self.y + other.y }
    operator <(other: Vec): boolean => self.x + self.y < other.x + other.y
    function toString(): string => `(${self.x}, ${self.y})`
}
const a = Vec { x: 1.0, y: 2.0 }
print(a + a, a < a + a, a >= a, `${a}`)
```

### Members: defaults, `private`, `readonly`, `get` / `set`, `abstract`, `override`

```aevium
abstract class Shape {
    declare {
        readonly name: string // set only when the object is made
        private made: integer = 0 // a default value: used when not given
        static readonly SIDES_UNKNOWN: integer = -1
    }

    constructor(name: string) {
        self.name = name
        self.made = 1
    }
    abstract function area(): number // no body: each class that extends Shape writes it
    get label(): string => `${self.name} (${self.area()})`
}

class Square extends Shape {
    declare {
        side: number = 1.0
    }

    constructor(side: number) {
        super("square")
        self.side = side
    }
    override function area(): number => self.side * self.side
    set size(s: number) {
        self.side = s
    }
}

const sq = new Square(2.0)
sq.size = 3.0                              // calls the setter
const shapes: Shape[] = [sq]
print(shapes[0].label, Shape.SIDES_UNKNOWN)
```

- **`new A()` without a constructor.** A class with no `constructor` can be made with
  `new A()` (the same as `A { }`): every field takes its default (`y?: T` is `null`). A field
  with no default that is not optional is error E0311, naming the field. `new A(1)` with
  arguments is still E0360.
- **Default values.** `field: Type = value` in a `class`. A field literal or
  constructor that does not give the field gets the value, worked out anew for each object (two
  objects never share a default `[]`). In a constructor, the defaults are set first (after a
  `super(...)` that starts it, so the parent's fields come first).
- **`private`.** Only the code of the type itself (what is written inside its
  `class` and `enum` bodies) may use a private field, method, getter, setter, static
  member or constructor; a class that extends it may not (error E0381), and cannot replace a
  private method. `public` may be written and changes nothing: members are public unless private.
  A private member does not count for fitting an interface. `print` and `json.stringify` still
  show private fields.
- **`protected`** (language 0.6). Like `private`, but the code of the types that extend it may
  use the member too (and replace a protected method); other code gets error E0962. It comes
  where `private` does in the order of the words; `protected` is a word only there.
- **`readonly`.** The field gets its value in a constructor of its class, from its default or in
  a field literal, and cannot be assigned afterwards (E0382). `static readonly` keeps the value
  it is declared with. The array or object a readonly field holds can still change.
- **`get name(): Type` / `set name(value: Type)`.** Methods used like a field: `obj.name` calls
  the getter, `obj.name = v` the setter, `obj.name += v` both (with `obj` worked out once). A
  property is either a field or a getter/setter pair, not both (E0386 for wrong use). Both can
  be `static`.
- **`abstract class` and `abstract` methods.** An abstract class has no objects of its own
  (E0383); an abstract method has no body, and every class that is not abstract must write each
  one it inherits (E0384).
- **`override`.** Optional. Written before a method, it asks the compiler to check that the
  method replaces one of the parent's (E0385 when there is none, or when that one is private).
- **Order of the words:** `private` / `public`, `static`, `abstract` / `override`, `readonly`,
  `get` / `set`, as in `private static readonly LIMIT: integer = 3` (E0122 otherwise).
  `private` and `public` are keywords; the others are words only in this place and can still be
  names elsewhere.
- **Types of another module:** `new geo.Circle(1.0)`, `geo.Point { x: 1, y: 2 }` and
  `class Ring extends geo.Circle` work with `import * as geo from "./geo.av"`.

### References (`ref`)

A `ref` is another name for a place: a `let` variable, an element of an array, a field of an
object, a field inside a value (`points[0].x`), or another `ref`. Assigning to it changes that
place. `ref` is written at the parameter and at the call, so a call shows what it may change.

```aevium
function addOne(ref n: integer) {
    n += 1
}
function swap<T>(ref a: T, ref b: T) {
    const t = a
    a = b
    b = t
}

let k = 5
addOne(ref k)                      // k is 6
const xs = [1, 2, 3]
swap(ref xs[0], ref xs[2])          // an element of an array
ref first = xs[0]                   // another name for that element
first *= 10
for (ref x of xs) {                 // each element itself: the loop changes the array
    x += 1
}
print(k, xs)                        // 6 [31, 3, 2]
```

- **What can be named.** Not a `const`, an ordinary parameter, the variable of
  `for (const x of xs)`, a temporary, a getter, a map entry, a part of a tuple or a character of a
  string (E0431). `for (ref x of xs)` needs an array; `for (ref v of m)` changes the values of
  a map.
- **Exact types.** No conversion happens through a `ref`: an `integer` variable cannot be passed
  for `ref x: number` (E0433). `ref total: integer = k` may write the type; it must be the
  place's.
- **At the call.** A `ref` parameter needs `ref` at the call, and `ref` at the call needs a `ref`
  parameter (E0432).
- **Not a value.** There is no reference type: a `ref` cannot be stored, returned (`ref` where a
  value is expected, as in `print(ref k)` or `return ref k`, is E0430), or used inside a lambda
  (E0434). Lambdas, constructors, getters and
  setters, interface methods and `extern` functions cannot take a `ref`; a function with a `ref`
  parameter cannot be used as a value, and a `ref` parameter has no default value (E0434).
- **What it keeps.** A `ref` to `xs[i]` keeps the array and the index, worked out once. The
  element is looked up at each use with the usual bounds check: the array may grow meanwhile, and
  if the element is gone, using the `ref` stops with `index out of bounds` (catchable). A `ref`
  never points at freed memory.
- `ref` is a word only in these places; elsewhere it is an ordinary name. Details:
  [references](reference/references.md).

### Value types (`value class`)

`value class` declares a type whose values are copied, not shared: on assignment, when passed or
returned, and when stored into or read out of a field, an array, a map, a tuple or an enum value.
`==` compares the fields. In native code a value is stored in place with no header: the `Point`
below is 8 bytes, and a `Point[]` holds the points themselves side by side.

```aevium
value class Point {
    declare {
        x: i32
        y: i32
    }

    function moveBy(dx: i32, dy: i32) {   // a method works on the value itself
        self.x += dx
        self.y += dy
    }
}

const a = Point { x: 1, y: 2 }
let b = a                           // a copy
b.x = 9
print(a, b, a == Point { x: 1, y: 2 })

const points: Point[] = [a, b]
points[0].x = 100                   // changes the element itself
points[1].moveBy(1, 1)
let copy = points[0]                // a copy
copy.y = -1
for (ref p of points) {
    p.y += 10
}
print(points, copy)
```

- **`const` covers the whole value.** A field of a `const` value, a parameter, the variable of
  `for (const p of points)` or a temporary cannot be assigned (E0441). Use a `let`, an array
  element, a field of an object, or a `ref`.
- **Fields** can be numbers, booleans, strings, other value types (stored in place) and
  references to arrays, maps, objects and functions (those are shared between copies).
- **Array methods hand out copies:** `first()`, `find`, `slice`, `map`, `pop`, `m.get(k)`, and
  the functions passed to `map`, `filter`, `forEach` receive copies.
- **Not allowed:** type parameters, a type that contains itself, `extends`, interfaces, a
  constructor (E0440); a value as `any` (E0442); `is` (E0379); `Type.at`, `sizeOf` and
  `address()`, which are for `raw` types. `Point || null` is allowed, and so are fixed-size
  array fields (`a: u8[4]`), which are copied with the value.
- **`value` or `raw`?** `value class` is for ordinary data that is copied and packed tightly, on
  every target. `raw` / `packed` / `union` (§19) are for layouts dictated from outside; their
  objects are still references and can sit at an address.
- The x86 target compiles value classes as small blocks of memory, not stored in place; a few
  corners in `raw` types (such as `?.` on a value stored in a `raw` object) are E0914. Details:
  [value types](reference/value-types.md).

## 9. Enums and `switch`

An enum is a value that is one of several variants, each of which can carry data. `switch`
handles each case, and the compiler checks that none is forgotten.

```aevium
enum Shape {
    Circle(radius: number),
    Rect(w: number, h: number),
    Empty,
}

function area(s: Shape): number {
    switch (s) {
        case Shape.Circle(r): return 3.14159 * r * r
        case Shape.Rect(w, h): return w * h
        case Shape.Empty: return 0.0
    }
}

function describe(n: integer): string {
    switch (n) {
        case 0: return "zero"
        case 1: case 2: case 3: return "small"
        case 4..10: return "medium"
        case x if x < 0: return "negative"
        default: return "large"
    }
}

print(area(Shape.Circle(1.0)), area(Shape.Rect(2.0, 3.0)), describe(2), describe(7), describe(-5))
```

A *plain* enum (no variant carries data) can give its variants values, integers or strings
(without them, the value is the position: 0, 1, ...), and has `x.value()`, `x.name()`,
`Enum.fromValue(v)` and `Enum.fromName(text)` (both `Enum || null`) and `Enum.variants()`:

```aevium
enum Status { Ok = 200, NotFound = 404 }
print(Status.NotFound.value(), Status.Ok.name(), Status.fromValue(404), Status.fromName("Teapot"), Status.variants())
```

Patterns can be nested: a pattern can stand where a name would.

```aevium
enum Expr {
    Num(value: integer),
    Add(left: Expr, right: Expr),
}

function simplify(e: Expr): string {
    switch (e) {
        case Expr.Add(Expr.Num(0), _): return "zero plus something"
        case Expr.Add(Expr.Num(a), Expr.Num(b)): return `the number ${a + b}`
        case Expr.Num(n): return `the number ${n}`
        default: return "something else"
    }
}

print(simplify(Expr.Add(Expr.Num(0), Expr.Num(9))), simplify(Expr.Add(Expr.Num(2), Expr.Num(3))))
```

(A case with a nested pattern counts like a case with an `if`: add a `default:` case after them.)

Tuples, arrays and objects can be taken apart in a pattern too: `(0, y)`, `[]`, `[first, ...rest]`
(an array of at least one item), `Point { x: 0, y }` (an object of that type whose `x` is 0),
with any pattern inside. A pattern of names only (`case (a, b):`) matches everything; array
patterns test the length, so a `switch` on an array that must handle every value ends with `default:`.

```aevium
class Point { declare { x: integer, y: integer } }
function whereIs(p: Point): string {
    switch (p) {
        case Point { x: 0, y: 0 }: return "origin"
        case Point { x: 0, y }: return `on the y axis at ${y}`
        case Point { x, y }: return `at ${x}, ${y}`
    }
}
function firstTwo(xs: integer[]): string {
    switch (xs) {
        case []: return "empty"
        case [a]: return `${a}`
        case [a, b, ...rest]: return `${a}, ${b} and ${rest.length} more`
        default: return "?"
    }
}
let second: string
switch ((1, "x")) {
    case (1, s): second = s; break
    default: second = "?"
}
print(whereIs(Point { x: 0, y: 3 }), firstTwo([7]), firstTwo([1, 2, 3, 4]), second)
```

A name in a pattern normally makes a new variable that holds the value (`x if x < 0` above).
When the name is a constant declared at the top of a file (or imported), the arm instead compares
with that constant's value, which is how named numbers are matched:

```aevium
const KEY_ENTER = 13
const KEY_ESCAPE = 27

function describe(key: integer): string {
    switch (key) {
        case KEY_ENTER: return "enter"
        case KEY_ESCAPE: return "escape"
        case other: return `key ${other}`
    }
}

print(describe(13), describe(27), describe(65))
```

### Asking what a value is: `is`

`value is Type` is `true` when the value, as it is while the program runs, has that type. It
answers questions the compiler cannot: which class an object of a parent class really is, and
what an `any` holds. Inside `if (x is Circle) { ... }` the variable `x` is a `Circle` (as `x` is
not null inside `if (x != null)`); the same holds after `&&`, and after an `if (!(x is Circle))`
that returns.

```aevium
class Shape { declare { name: string } }
class Circle extends Shape { declare { r: number } }
class Square extends Shape { declare { side: number } }

function area(s: Shape): number {
    if (s is Circle) { return 3.14159 * s.r * s.r }    // `s` is a Circle here
    if (!(s is Square)) { return 0.0 }
    return s.side * s.side                             // and a Square here
}

function describe(v: any): string {
    switch (v) {
        case null: return "nothing"
        case n: integer: return `the whole number ${n}`
        case x: number: return `the number ${x}`
        case s: string: return `the text ${s.toUpperCase()}`
        case c: Circle if c.r > 10.0: return "a big circle"
        case c: Circle: return `a circle of radius ${c.r}`
        case _: Shape: return "another shape"
        default: return "something else"
    }
}

print(area(Circle { name: "c", r: 1.0 }), area(Square { name: "s", side: 2.0 }), area(Shape { name: "x" }))
print(describe(3), describe(2.5), describe("hi"), describe(Circle { name: "c", r: 2.0 }), describe(null))
```

- **In `switch`,** a name with a type, `case c: Circle:`, is a case for values of that type, with
  the value under that name; `_: Circle` tests without naming it. Arms are tried from top to
  bottom, so a class goes before the class it extends. One case can name several types
  (`case v: integer || string:`). Such a `switch` ends with a `default:` case when it must
  handle every value.
- **What can be tested:** a class (true for the classes that extend it as well), an interface
  (true for any object that fits it), an enum, `integer`, `number`, `string` and `boolean`. A
  whole number is an `integer` however it was written (`2.0` in an `any` is one too, because
  JavaScript cannot tell them apart), and every number is a `number`; so test `integer` first.
  Arrays, generic types (generic interfaces too), sized numbers and `raw` types cannot be tested
  (a compile error says why).
- **`null` is never a type's value:** `x is Circle` is false when `x` is null. A null test is
  `x == null`.
- A test that can never be true (`n is string` for an `n: integer`) is a compile error.
- **One variant of an enum:** `x is Shape.Circle` is `true` when `x` is that variant (with or
  without values). In the condition of an `if` or `while`, alone or as a link of an `&&` chain,
  `x is Shape.Circle(r)` also names the variant's values for the rest of the chain and the block
  (`_` skips one). The names are new (E0209); under `!` or `||`, or in a value, names are E0147.
  See [type tests](reference/type-tests.md#one-variant-of-an-enum).

```aevium
enum Shape {
    Circle(r: number),
    Rect(w: number, h: number),
    Point,
}

function size(s: Shape): number {
    if (s is Shape.Circle(r) && r > 1.0) {
        return r * 2.0
    } else if (s is Shape.Rect(w, h)) {
        return w * h
    }
    return 0.0
}

print(size(Shape.Circle(2.0)), size(Shape.Rect(2.0, 3.0)), Shape.Point is Shape.Point)
```

### `as` and `typeof`

`x as T` is `x` as a `T`, checked while the program runs: when `x` is not a `T` the program
stops with the error ``as `T` failed: the value is not a T``. It is the `is` test plus the stop,
so it has the same types (`any`, `T || null`, a parent class as a child class). It is not a
conversion: numbers convert with `integer(x)` / `number(x)`. `typeof x` is a text, the names of
JavaScript: `"number"` (every number type), `"string"`, `"boolean"`, `"function"` (a value of a
function type) and `"object"` (everything else, `null` too). An `any`, a union and a `T || null` are
asked while the program runs; a function stored in an `any` is an `"object"`. There is no
`"undefined"`.

## 10. Null

A type only allows `null` when it says so: `string || null`. An `if` whose branches
give a value in some cases and `null` in others has that type too: `if (found) { name } else
{ null }` is a `string || null`. After a check, the compiler knows
the value is not null.

```aevium
function find(names: string[], prefix: string): string || null {
    for (const n of names) {
        if (n.startsWith(prefix)) { return n }
    }
    return null
}

const hit = find(["Ada", "Bob"], "B")
if (hit != null) {
    print(hit.toUpperCase())          // here `hit` is a plain string
}
print(find(["Ada"], "Z") ?? "nobody", find(["Ada"], "Z")?.length)
```

A check of a field holds too, until something is assigned to it (or to what it belongs to):
`if (node.next != null) { node.next.value }`. Assignment narrows as in TypeScript: after
`x = 5` (or `let x: integer || null = 5`) `x` is an `integer` until a value that may be null is
assigned; a loop that may assign one, a lambda or `ref` that assigns `x`, and the end of the block
undo it ([details](reference/null.md#narrowing-by-assignment)). `x!` is the value of `x` when you
know it is not null; the program stops at the `!` if it is.

```aevium
class Node {
    declare {
        value: integer
        next: Node || null
    }
}
const list = Node { value: 1, next: Node { value: 2, next: null } }
if (list.next != null) {
    print(list.next.value)
}
print(list.next!.value, ["a"].first()!.toUpperCase())
```

## 11. Errors

```aevium
function parseAge(text: string): integer {
    const n = integer(text)                 // fails on text that is not a number
    if (n < 0) { throw new Error("age cannot be negative") }
    return n
}

for (const input of ["42", "-1", "abc"]) {
    try {
        print(parseAge(input))
    } catch (e) {
        print("problem:", e.message)
    } finally {
        print("checked", input)
    }
}
```

Any value can be thrown. An error nobody catches stops the program and prints the message, the
source line and a stack trace (a program of `av build`: the message and the place). `finally` always runs, including on the way out of a `return`,
`break` or `continue`. In `catch (e)`, `e` is an `any`: the thrown value, or, for a mistake the
program made while running (dividing by zero, an index past the end), an `Error` with its message.

`try` also gives a value: the last line of the block that ran (the `catch` blocks must give the
same type). Its blocks run as a function of their own, so `return`, `break` and `continue` cannot
be used in them.

```aevium
const n = try { integer("12x") } catch (e) { -1 }
const m = try { integer("34") } catch (e) { -1 }
print(n, m)
```

**Errors as values** (language 0.4). A function can give back an error instead of throwing it;
its result type says so: `integer || Error`. `x?` passes the error up (the function must return
`... || Error` too), `x else fallback` gives a fallback, and a `switch` with a type in each case takes
the two cases apart. Using the result as an `integer` without one of these is error E0328.
`integer(text)` and `number(text)` give the error as a value where `?` or `else` follows them
(elsewhere they stop the program, as before); `new Error("...")` makes an error object.

```aevium
function parsePort(text: string): integer || Error {
    const n = integer(text)?
    if (n < 1 || n > 65535) { return new Error("port out of range") }
    return n
}
switch (parsePort("80")) {
    case n: integer:
        print("port", n)
        break
    case e: Error:
        print("bad:", e.message)
}
print(parsePort("99999") else 8080, parsePort("x") else 8080)
```

### Error types and `catch` with a type

`Error` is a class with two fields, `message: string` and `cause: any` (what led to the error,
or null), and the constructor `new Error(message, cause: ...)`. Extend it to make errors that
carry more, and give `catch` a type to handle only those:

```aevium
class NotFound extends Error {
    declare {
        path: string
    }

    constructor(path: string) {
        super(`no such file: ${path}`)
        self.path = path
    }
}
class SaveFailed extends Error {}

function open(name: string): string {
    if (name == "") { throw new Error("no name given") }
    if (name != "notes.txt") { throw new NotFound(name) }
    return "the notes"
}

function save(name: string) {
    try {
        print("saving", open(name))
    } catch (e: NotFound) {
        throw new SaveFailed("could not save", cause: e)      // `e` is a NotFound here
    }
}

for (const name of ["notes.txt", "draft.txt", ""]) {
    try {
        save(name)
    } catch (e: SaveFailed) {
        const why: any = e.cause
        print(e.message, "because:", why.message)
    } catch (e: Error) {
        print("another error:", e.message)
    } catch (e) {
        print("not an error at all:", e)
    }
}
```

- The clauses are tried from top to bottom and the first whose type fits runs, with `e` of that
  type. A `catch (e)` without a type takes everything and must be last.
- An error that fits no clause carries on outward as if the `try` were not there: an uncaught
  one is still reported where it was thrown, with its whole stack trace.
- The type can be anything `is` can test (section 9): `catch (e: string)`, `catch (e: MyEnum)`.
- A class that adds no constructor of its own gets `Error`'s: `new SaveFailed("message")`.
- Printing an error shows its cause when it has one: `SaveFailed { message: "could not save",
  cause: NotFound { ... } }`.
- `Error` has no `stack` field. The stack trace is printed when an error is not caught; reading
  a field an object does not have is a compile error, or, through an `any`, stops the program
  with ``"`Error` has no field `stack`"``.

## 12. Interfaces

An interface lists methods (and fields). Any type that has them fits; no declaration is needed.

```aevium
interface HasArea {
    function area(): number
}

class Square {
    declare {
        side: number
    }

    function area(): number => self.side * self.side
}
class Circle {
    declare {
        r: number
    }

    function area(): number => 3.14159 * self.r * self.r
}

function total(shapes: HasArea[]): number {
    let sum = 0.0
    for (const s of shapes) { sum += s.area() }
    return sum
}

print(total([Square { side: 2.0 }, Circle { r: 1.0 }]))
```

`interface Pet extends Named, Aged { ... }` includes the members (and default methods) of the
interfaces it extends; whatever fits `Pet` fits `Named`.

```aevium
interface Named {
    function name(): string
}
interface Pet extends Named {
    function sound(): string
}
class Dog implements Pet {
    constructor() {}
    function name(): string => "Rex"
    function sound(): string => "woof"
}
const n: Named = new Dog()
print(n.name())
```

An interface may ask for operators, with `Self` for the type that fits it (language 0.6). A type
parameter limited to it uses them; the number types have `+ - * / %`, unary `-` and the
comparisons, so they fit by themselves. This works in generic functions, generic methods and the
methods of a generic class (the object carries its type's operators; a static method has none,
E0964). The built-in `Numeric` asks for all of them, is fitted by the number types only, and makes
whole-number literals a `T` (`let sum: T = 0`):

```aevium
interface Addable {
    operator +(other: Self): Self
}
function sum<T extends Addable>(xs: T[], zero: T): T {
    let total = zero
    for (const x of xs) {
        total += x
    }
    total
}
print(sum([1, 2, 3], 0), sum([0.5, 0.25], 0.0))
```

## 13. Generics

```aevium
function last<T>(xs: T[], fallback: T): T => if (xs.length > 0) { xs[xs.length - 1] } else { fallback }

class Pair<A, B> {
    declare {
        first: A
        second: B
    }
}

enum Maybe<T> {
    Some(value: T),
    Nothing,
}

const p = Pair { first: 1, second: "one" }
const m = Maybe.Some(3)
print(last([1, 2, 3], 0), last(["a"], ""), p.first, p.second, m)
```

Type arguments are worked out from the values, or written at the call: `last<integer>(xs, 0)`,
`new Box<string>(...)`, `new Map<string, integer>()`. A parameter can be limited to types that
fit an interface: `function biggest<T extends HasArea>(xs: T[])`, `class Shelf<T extends Named>`.

A class can extend a generic class, as in TypeScript: `class Labeled<T> extends Box<T>`,
`class Counter extends Box<integer>`. The child gets the parent's fields and methods with those
type arguments in, a `Labeled<integer>` or a `Counter` goes where a `Box<integer>` is expected
(not a `Box<string>`), and a call through the `Box<integer>` runs the child's own method
([generic parents](reference/classes.md#generic-parents)).

```aevium
function emptyList<T>(): T[] => []
const names = emptyList<string>()
const counts = new Map<string, integer>()
names.push("x")
counts.set("x", 1)
print(names, counts)
```

## 14. Tuples

```aevium
function minMax(xs: integer[]): (integer, integer) {
    let lo = xs[0]
    let hi = xs[0]
    for (const x of xs) {
        if (x < lo) { lo = x }
        if (x > hi) { hi = x }
    }
    return (lo, hi)
}

const (lo, hi) = minMax([3, 9, 1])
const pair = ("Ada", 36)
const names = [("a", 1), ("b", 2)].map(((name, n)) => `${name}${n}`)
print(lo, hi, pair.0, pair.1, names, pair == ("Ada", 36))
const nested = ((1, 2), 3)
print(nested.0.1)
```

## 15. Collections

```aevium
const xs = [5, 3, 8]
xs.push(1)
xs.sort()
print(xs, xs.length, xs[0], xs.includes(8), xs.slice(1, 3), xs.sum())
print(xs.map(x => x * 2), xs.filter(x => x > 2), xs.reduce((acc, x) => acc + x, 0))

const ages: Map<string, integer> = new Map()
ages.set("ada", 36)
ages.set("bob", 25)
print(ages.get("ada"), ages.has("cy"), ages.keys(), ages.size)

const seen: Set<string> = new Set()
seen.add("x")
seen.add("x")
print(seen.size, seen.has("x"))
```

- **Arrays:** `length` (a property), `push`, `pop`, `first`, `last`, `at` (`xs.at(-1)` is the last item),
  `insert`, `remove`, `clear`, `copy`, `concat`, `slice`, `reverse`, `sort`, `includes`,
  `indexOf`, `join`, `isEmpty`, `sum`, `min`, `max`, `map`, `filter`, `forEach`, `find`,
  `findIndex`, `some`, `every`, `count`, `reduce`. `[...xs, 4]` spreads an array into a new one;
  `xs[1..3]` is a slice.
- **Map:** `get` (gives `null` when missing), `set`, `has`, `delete`, `keys`, `values`, `size` (a property),
  `isEmpty`, `clear`. Where the type is known a map can be written with its entries:
  `const m: Map<string, integer> = { "a": 1, "b": 2 }` (keys are text or whole numbers),
  `{ ...a, "c": 3, ...b }` puts in the entries of other maps too (a later entry wins; `{ ...a }` is a copy),
  `new Map([["a", 1]])`; `new Set([1, 2])` is the same for sets; the empty map is `new Map()`. Keys keep the order they were added in. `m[key]` reads (stopping the
  program when the key is missing) and `m[key] = value` writes; `for (const (k, v) of m)` (or
  TypeScript's `for (const [k, v] of m)`) goes through the entries; `{}` is an empty map where a
  `Map` is expected.
- **Set:** `add`, `has`, `delete`, `values`, `size` (a property), `isEmpty`, `clear`.

Reading past the end of an array stops the program with an error naming the length and index.

## 16. `any`

`any` holds a value of any type. Using it checks the value while the program runs. It is what
`json.parse` returns when no type is asked for, and what values from npm and Python are.

```aevium
import * as json from internal.json

const data = json.parse("{\"name\": \"Aevium\", \"tags\": [\"fast\", 2]}")
const name: string = data.get("name")      // checked: must be a string
const tags = data.get("tags")
print(name, tags.length, tags[1] + 1, data.has("version"))

class Config {
    declare {
        name: string
        tags: any[]
    }
}
const cfg: Config = json.parse("{\"name\": \"x\", \"tags\": []}")   // parsed straight into a type
print(cfg.name)
```

Enum values go into JSON as their case's name (`"Red"`) or, with data, as an object with `type`
(`{"type": "Circle", "radius": 2}`), and `json.parse<Shape>` reads both back (language 0.6).

An `any` gives its value back as the type the program says it is: where it goes into a typed
variable, a parameter, a field or a `return`. That is checked while the program runs, the same
way on every target, for `integer`, `number`, `string`, `boolean`, classes, enums and `T || null`
of these: the wrong kind of value stops the program with a message such as `expected a Point,
found a string`. To ask first instead of stopping, use `is` (section 9):

```aevium
class Point { declare { x: integer } }

function xOf(v: any): integer {
    if (v is Point) { return v.x }          // `v` is a Point here
    if (v is integer) { return v }
    return 0
}

const boxed: any = Point { x: 3 }
const p: Point = boxed                       // checked: it is a Point
print(p.x, xOf(boxed), xOf(7), xOf("seven"))
try {
    const n: integer = boxed                 // checked: it is not an integer
    print(n)
} catch (e) {
    print(e.message)
}
```

Reading a field through an `any` (`value.name`) works for objects of the program's classes and
stops the program with ``"`Point` has no field `name`"`` when the object has no such field.

## 17. Files, modules and packages

Each file has its own names. A file shares a name by marking it `export`; another file takes it
with `import`.

```text
// geometry.av
export function area(w: number, h: number): number => w * h

// main.av
import { area } from "./geometry.av"
import * as geo from "./geometry.av"       // or everything, as geo.area(...)
```

A project is a folder laid out like this (`av new name` creates it):

```text
name/
    control/
        package.avm     what the project is: its name, version, entry file, dependencies
        config.avc      how its code is read: the language settings below
    src/                the code (the program starts in src/main.av)
    tests/              files with testX functions
```

Both control files are plain text made of `[section]` lines and `key = value` lines; `//` starts
a comment. Other projects can be used as packages: list them in `package.avm` under
`[dependencies]` as `name = "../path"` and write `import { thing } from library.name`. A package
from a git host is `name = { git = "https://...", version = "1.2" }`: `av install <address>` writes
that line, fetches it and records the exact version and a hash of its files in
`control/package.lock`; `av fetch`, `av update` and `av remove` do the rest
([sharing code](guide/sharing-code.md)). (A single `aevium.toml` in the project folder, with the
same sections, is the older form and is still read.)

`package.avm` also says which version of the language the code is written for:

```text
[package]
name = "hello"
version = "0.1.0"           // the version of this project
language = "0.9"            // the version of the Aevium language its code is written in
entry = "src/main.av"
```

The language version is not the version of `av` (`av version` shows both). `av new` writes the
current one. A project without the key, or one that still uses `aevium.toml`, is read as `"0.1"`.
See "When the language changes" at the end of this section.

**Language settings** go under `[language]` in `control/config.avc`:

| Setting | Values | Meaning |
|---|---|---|
| `typing` | `"dynamic"` (default), `"static"` | With `"static"`, every `let` and `const` must say its type: `const n: integer = 5`. With `"dynamic"`, the compiler works the type out, so `const n = 5` is enough. Either way every type is known and checked before the program runs. |
| `memory` | `"safe"` (default), `"manual"` | With `"safe"`, a file cannot use `internal.mem`, `Type.at(address)`, `asm(...)` or `extern function` (error E0393), so a mistake cannot damage memory. `"manual"` allows them. One file: `"use manual memory"`. |
| `strict` | `false` (default), `true` | A class must name its interfaces with `implements`. |
| `division` | `"whole"` (default), `"exact"` | What `/` gives for two whole numbers. `"whole"`: the fraction is dropped, `7 / 2` is `3`. `"exact"`: the result is a `number`, `7 / 2` is `3.5`. |
| `float` | `"double"` (default), `"single"` | What a number written with a fraction, like `1.5`, is when nothing else says: a 64-bit `number`, or with `"single"` a 32-bit `f32`. |
| `overflow` | `"wrap"` (default), `"check"` | What sized whole numbers (`u8`, `i32`, ...) do when a result of `+ - * /` or unary `-` does not fit: wrap around, or stop the program (`integer overflow: 250 + 10 does not fit in u8`, the same on every target). One file: `"use checked overflow"` / `"use wrapping overflow"`. |
| `warnings` | `"show"` (default), `"error"`, `"hide"` | Warnings are printed; stop `av run` / `av build` / `av check` like errors; or are not printed. |
| `full_ranges` | `false` (default), `true` | With `true`, an `a..=b` loop that ends at the largest `integer` ends properly in compiled native code too, but `..=` loops are slower (warning W0013). |

Under `[build]`: `target` (what `av run` / `av build` use without `-t`), `output` (the folder of
`av build` without `-o`, default `"dist"`) and `mode` (`"debug"` or `"release"`: native code
optimized harder, every check still on; `--release` / `--debug` for one command). Under
`[format]`: `indent` (spaces per level for `av fmt`, or `"tab"`) and `line_width` (`av fmt`
lists longer lines; it never splits them) and `number_separators` (`true`: `av fmt` writes `10_000`
for `10000`). `[build] kind = "app"` makes a page an app with a window. Every setting, also those of
`[app]`, `[firmware]` and `[packages]`, is in
[Projects and settings](reference/projects-and-settings.md#configavc-the-language-settings).

A setting the compiler cannot follow is reported as a warning; it is never ignored silently.
One file can choose for itself with lines at its top; each has an opposite, so a file can also
turn a project setting off:

| First line | Same as |
|---|---|
| `"use static"` / `"use dynamic"` | `typing = "static"` / `"dynamic"` |
| `"use strict"` | `strict = true` |
| `"use exact division"` / `"use whole division"` | `division = "exact"` / `"whole"` |
| `"use single floats"` / `"use double floats"` | `float = "single"` / `"double"` |
| `"use checked overflow"` / `"use wrapping overflow"` | `overflow = "check"` / `"wrap"` |
| `"use full ranges"` / `"use fast ranges"` | `full_ranges = true` / `false` |
| `"use manual memory"` / `"use safe memory"` | `memory = "manual"` / `"safe"` |

The settings belong to the file the code is written in: a function imported from a file with
exact division still divides exactly when a file with whole division calls it.

```aevium
"use static"

const limit: integer = 10
let ratio: number = 0.5         // `number` is 64 bits
let small: single = 0.5         // `single` is another name for `f32` (32 bits)
print(limit, ratio, small)
```

With static typing the parameters of a `=>` function are written out too:
`xs.map((x: integer) => x * 2)` (E0392 names the type when one is missing), and since language
0.4 so are loop variables and the parts of patterns (E0390):

```aevium
"use static"

const pair: (integer, string) = (7, "seven")
const (n: integer, word: string) = pair
for (const x: integer of [1, 2]) {
    print(x * n, word)
}
```

`av fix --static` writes all of these types into code that has none.

**Exact division.** With `division = "exact"`, `/` on two whole numbers gives a `number`, so
no fraction is lost by accident. This holds for the sized whole numbers too (`u8`, `i32`, ...).
Whole-number division is then asked for by name, with `div`, which works the same with either
setting. `%` does not change.

```aevium
"use exact division"

print(7 / 2, -7 / 2, 6 / 3)        // 3.5 -3.5 2.0
print(div(7, 2), div(-7, 2))       // 3 -3: the fraction is dropped (toward zero)
print(7 % 2)                       // 1
const pages: u8 = 200
print(pages / 16, div(pages, 16))  // 12.5 12
let total = 9
total = div(total, 2)              // `total /= 2` is an error here: 4.5 does not fit an integer
print(total)
```

- **Dividing by zero still stops the program** ("attempt to divide by zero"), although the
  result is a `number`: two whole numbers never quietly give infinity. (Dividing numbers that
  have a fraction, `1.0 / 0.0`, gives `inf` as always.)
- **Very large values lose precision.** A `number` holds every whole number only up to 2^53
  (9007199254740992). Above that, each side is rounded to the nearest `number` before the
  division: `9007199254740993 / 2` is `4503599627370496.0`, not `...496.5`. `div` stays exact.
- `x /= n` on a whole-number variable is an error (E0391), because the result would not fit.
  Write `x = div(x, n)`.
- A value of type `any` is divided by what it holds while the program runs; the setting does
  not reach it. Give it a type first (`const n: integer = value`).
- The direct x86 target follows the setting like every other target.

**Single floats.** With `float = "single"`, a number written with a fraction is an `f32` where
nothing else decides its type. The rule "a literal takes the type it is used as" (section 2)
comes first: next to a `number`, as an argument for a `number` parameter, or in a variable
declared `number`, the literal is still a `number`.

```aevium
"use single floats"

const x = 0.1                      // f32
const y: number = 0.1              // number (64 bits)
print(x + 0.2, y + 0.2)            // 0.3 0.30000000000000004
print(1.0 / 3.0)                   // 0.33333334: about 7 digits
// f32 and number never mix on their own; the math functions take and give `number`:
const root = f32(Math.sqrt(number(x)))
print(root, Math.sqrt(2.0), Math.abs(-1.5))
```

A variable that starts from a bare literal is an `f32` too: write `let sum: number = 0.0` when
it will add up `number`s. As everywhere, nothing converts on its own: `Math.sqrt(x)` with an `f32` is an error, and
`number(x)` / `f32(result)` say where precision changes. `Math.abs`, `Math.min`, `Math.max`,
`Math.sqrt`, `Math.floor`, `Math.ceil`, `Math.round`, `Math.pow` and the operator `**` work on `number` (and `integer`),
so a literal given to them is a `number`. On the JS and wasm targets the one known difference for `f32` from
section 2 applies (printed through `any` or generic code, it shows all its digits).

### When the language changes

Each version of the language that changes how code is written comes with the steps to update
code written for the version before. `av run`, `av build`, `av check` and `av test` compare the
project's `language` with the version `av` reads, once per command:

- **Older:** a warning (W0011) that lists what changed since and points to `av fix`. The code
  still compiles while the old spellings are accepted; when a change makes the old form an error,
  the warning becomes error E0422 until the project is updated.
- **Newer than this `av` knows:** error E0420; update `av`. The code is never compiled as if it
  were written for an older language.
- **Not a version** (`language = "two"`): error E0421.

`av fix` updates the project, one version at a time, and records each version it reaches:

```text
av fix --check      list what would change; write nothing (fails if something would change)
av fix              make the changes (also: av fix --dry-run, the same as --check)
av fix code/ --from 0.1    the same for files outside any project
```

It changes only the code itself: never the text of strings or comments, and never a name of the
program's own that happens to be spelled like a changed word. A file it cannot update safely (a
syntax error, or code that does not compile where the change depends on what a name means) is
left as it was and listed with the reason; the project then keeps its older version, and
`av fix` continues where it stopped when run again. Changes that need a person (where only the
intent of the code decides) are listed as "to do by hand", with file, line and column.

| Version | What changed |
|---|---|
| `0.1` | The first form: one `aevium.toml`, `[compiler] strict`, the library imported as `std.`. |
| `0.2` | `control/package.avm` + `control/config.avc` replace `aevium.toml`; the settings go under `[language]`; the library is imported as `internal.` (`std.` went away in 0.7); raw memory, placed objects, assembly and outside code need `"use manual memory"` (or `memory = "manual"`). `av fix` moves the files (the settings read exactly as before), rewrites `from std.x` to `from internal.x`, and adds `"use manual memory"` at the top of each file the compiler reports E0393 for. |
| `0.3` | `private` and `public` are keywords (members can be `private`; also new: field defaults, `readonly`, `get` / `set`, `abstract`, `override`, `new ns.Class(...)`); named arguments are evaluated in the order they are written instead of the order of the parameters. Code of a project recorded as older still reads `private` and `public` as names. `av fix` renames names spelled `private` / `public` to `private_` / `public_`, and lists each call whose named arguments now run in another order, to be looked at by hand. |
| `0.4` | `for (x in xs)` is deprecated (W0012); a name declared twice in one block is an error (E0323); with static typing, loop variables and the parts of patterns need their types (E0390); `==` compares `define` objects and arrays by content (and `contains` / `index_of` agree); `to_string()` is what `print` shows. New, changing no old code: whole numbers where a `number` is expected, `defer`, `operator` methods and methods inside `define`, `T \|\| Error` with `?` and `else`, and the settings `overflow`, `warnings`, `[build]`, `[format]`. A project recorded as older keeps the old rules (no E0323, no new E0390, `==` by identity, the fields printed) until `av fix`, which rewrites `in` to `of` and lists the declarations, comparisons and printed values to look at by hand. |
| `0.5` | `to_string()` is also used for objects inside printed arrays, maps, sets, tuples, other objects and `T \|\| null`, for interface values and type parameters whose interface declares it, and for child-class objects held as their parent; a method of a value type that changes its value cannot be called on a constant (E0441); `for (ref x of ...)` needs an array that is kept somewhere (E0431); with static typing, a `comptime const` needs its type (E0390). New, changing no old code: `for (ref v of m)` over a map's values, a block with `defer` gives its value. A project recorded as 0.4 keeps the 0.4 rules until `av fix`, which lists each place to look at by hand. |
| `0.6` | `try_receive()` never waits: `null` when nothing is in the channel right now (before, it waited while the channel was open); a range whose start and end are numbers written out and that would count down without `step` (`10..0`) is an error (E0961). New, changing no old code: plain object literals `{ name: value }` where the type is known (E0960 elsewhere), `protected` members (E0962), `{ a, ...rest }` in object patterns (a `Map<string, any>`), enums in JSON, and the setting `full_ranges` (W0013). Added later in 0.6, changing no old code either: `operator` lines in interfaces with `Self`, used on type parameters (E0964, E0965), and the type `usize`. A project recorded as 0.5 keeps the 0.5 behaviour until `av fix`, which lists each `try_receive()` call and each such range to look at by hand. |
| `0.7` | Released 2026-11-25. One spelling for each thing. Removed (E0131 in a 0.7 project; `av fix` rewrites them): `std.` / `module.` imports (`internal.`), `js.` / `python.` (`npm.` / `py.`), `and` `or` `not`, `\|` and `or` in types (`\|\|`), `int float str bool dyn byte` and friends, `fn`, `x is null`, `x is not T`, `for (x in xs)`, `function (x) { }` as a value (arrows), `fnptr(f)`, `===` between different types, `async` / `await` in web scripts, `console.log`, bare `sqrt` / `abs` / `min` (`Math.`), `define` / `create` (now `class` with `declare { }`, and `value` / `raw` / `packed` / `union class`), `match` (`switch` / `case`), methods without `function`, `T: Named` (`T extends Named`), `T.sizeOf()` (`sizeOf(T)`), `Error(..)` without `new` and the `Error { }` literal, an explicit `self` parameter, firmware handler aliases (only the documented names), short web names beside the browser names, `///` doc comments (`/** */`), and built names (`app.js`) in web pages. `internal.http` replaces `internal.httpClient`: `get` and `post` now return `Response \|\| Error` (no error for a status such as 404; `post`'s third argument is a map of headers). Library and language names are camelCase: `fs.read_file` is `fs.readFile`, `text.to_base` is `text.toBase`, `internal.glyph_raster` is `internal.glyphRaster` (module files too: `lib/graphics/glyphRaster.av`), `target.pointer_bits` is `target.pointerBits`, `static_assert` is `staticAssert`, `embed_bytes` is `embedBytes`, and a type's text hook `to_string()` is `toString()` (after `av fix` without `--names`, a class's own `to_string()` is no longer what `print` uses: W0018 points at it, and `av fix --names` renames it). The fields and methods of library classes changed with them, so the JSON keys and printed fields of library classes changed too (`sample_rate` is `sampleRate`, `content_type` is `contentType`). `web.Document.find_all` is gone: `querySelectorAll`. Values inside values must have one type: a `Dog[]` is not an `Animal[]` (write `function feed<T extends Animal>(xs: T[])`). Old names keep working in projects below 0.7: a project recorded as 0.6 or older is read as it was written (old library names, `fn`, `and`, `match`, ...) with warning W0011 until you run `av fix`; at 0.7 an old library name is error E0138, and a snake_case declaration of your own warns (W0018). `av fix` moves a project to 0.7 (`av fix --step 0.7` runs the code changes on any folder without recording a version); `av fix --names` also renames your own snake_case names and every use of them. A class of yours that implements a library interface, or overrides a library method, with the old name must be renamed by hand. |
| `0.8` | Released 2026-11-26. TypeScript's names for the built-in kinds: `x.length` (strings, arrays) and `m.size` (`Map`, `Set`) are properties and replace `len()`; `toUpperCase()` / `toLowerCase()` replace `upper()` / `lower()`, `includes` replaces `contains`, `replaceAll` replaces `replace`, `codePointAt` replaces `codeAt`, `forEach` / `some` / `every` replace `each` / `any` / `all`; the library's collections have `length` / `size` too. An old name is error E0138 in a 0.8 project (`av fix` rewrites it; a project recorded as 0.7 still reads the old names). On a value held in an `any` the name is looked up when the program runs: an old name stops there with "cannot call `len` (now `length`) ...", and `av fix` lists those places. A program's own methods keep their names. See [what's new in 0.8](guide/whats-new-0.8.md). |
| `0.9` | Released 2026-12-28. `internal.` names the libraries that come with Aevium and nothing else. A library that is made or installed is imported as `library.<name>`: another project listed under `[dependencies]` (before: `pkg.<name>`, removed: E0131 in a 0.9 project) and a module of the library folders (before: `internal.<name>`, now E0139). `av fix` rewrites both. |

## 18. Built-in library

Import a module with `import * as fs from internal.fs` or single functions with
`import { readFile } from internal.fs`. `Math` (`Math.PI`, `Math.sin(x)`, ...) is a global, not a module: there is nothing to import.
`av internal` lists everything with documentation.

| Module | Functions |
|---|---|
| `Math` (a global) | `sin cos tan asin acos atan atan2 exp log log2 log10 sqrt cbrt hypot floor ceil round trunc sign clamp abs pow min max random isNan isFinite sinh cosh tanh asinh acosh atanh`, on integers `gcd(a, b)` `lcm(a, b)` `powMod(base, exponent, modulus)`, constants `PI E TAU INFINITY NAN` (`Math.abs`, `Math.min`, `Math.max` and `Math.pow` of whole numbers give whole numbers) |
| `internal.random` | from the operating system's secure generator: `int(min, max)`, `random()`, `choice(items)`, `shuffle(items)`, `sample(items, count)`, `normal(mean?, deviation?)`, `bytes(count)`, `bits(count)`, `bigBelow(bound)`, `string(length, alphabet)`, `tokenHex(count)`, `tokenUrl(count)`, `uuid()`; repeatable numbers: `seeded(n)`, a generator object with `int`, `random`, `choice`, `shuffle`, `sample`, `normal` |
| `internal.time` | `now()` (ms since 1970), `clock()`, `sleep(ms)`, `iso(ms)`, `parseIso(text)` (`2026-01-31`, `2026-01-31T12:00:00Z`, `...+02:00`; a date that doesn't exist is an error) |
| `internal.fs` | `readFile`, `writeFile`, `appendFile`, `readBytes`, `writeBytes`, `readLines`, `exists`, `isFile`, `isDir`, `size`, `modified`, `readDir`, `walk`, `mkdir`, `copy(from, to)`, `rename(from, to)`, `remove`, `removeAll(path, force?)` (a whole folder: no undo), `tempDir()`, `makeTempDir(name?)` |
| `internal.json` | `stringify(value)`, `parse(text)` |
| `internal.process` | `args()`, `env(name)`, `exit(code)`, `cwd()`, `platform()`, `arch()`, `chdir(path)`, `pid()`, `setEnv(name, value)`, `envList()`, `run(command, args)`, `exec(command, args, input?, folder?, env?)` with `lastOutput()` and `lastError()`, `readLine()`, `readBytes(count, ms?)`, `readAll()`, `write(text)`, `writeErr(text)`, `printErr(text)`, `flush()`, `isTerminal(stream?)`, `allocCount()`, `allocBytes()` (and `spawn` with its calls: [internal.process](reference/internal-process.md)) |
| `internal.bits` | `band bor bxor bnot shl shr ushr popcount leadingZeros trailingZeros rotateLeft rotateRight`, `floatBytes(x)`, `floatFromBytes(data)` |
| `internal.text` | `toBytes(s)`, `fromBytes(data)`, `fromCode(code)`, `format(x, digits)`, `toBase(n, base, digits?)`, `fromBase(text, base)`, `toHex`, `fromHex`, `toBase64`, `fromBase64`, `toUtf16`, `fromUtf16`, `isDigit isLetter isAlphanumeric isSpace isUpper isLower` |
| `internal.path` | `join`, `joinAll(parts)`, `dirname`, `basename`, `stem`, `extension`, `isAbsolute`, `normalize`, `absolute`, `relative(from, to)` |
| `internal.regex` | `test`, `find`, `findAll`, `groups`, `replace`, `split` |
| `internal.http` | `send(url, options)`, `get`, `head`, `post`, `put`, `patch`, `delete`: any method, headers, `https://`, redirects, a time limit; the answer (`Response`: status, headers, body) or an `Error`; `serve(listener, handler)` |
| `internal.test` | `assertEq(actual, expected)`, `assertNe(actual, other)`, `assertNear(actual, expected, tolerance?)`, `assertThrows(action)`, `assertThrowsWith(action, text)` |
| `internal.args` | `new Parser(program, about?)` with `flag(name, short?, help?)`, `option(name, short?, help?, default?, required?, many?, choices?, valueName?)`, `positional(name, help?, required?, many?)`; `parse(argv)` (throws `UsageError`) or `parseOrExit(process.args())` (prints `--help` / mistakes and exits) give a `Parsed`: `flag`, `count`, `has`, `get`, `string`, `integer`, `number`, `list`, `helpRequested`; `help()`, `usage()` |
| `internal.csv` | `parse(text, separator?)` (rows of fields), `parseRecords(text, separator?)` (one `Map<string, string>` per row, keyed by the first row), `stringify(rows, separator?, lineEnd?)`, `stringifyRecords(records, columns?, separator?, lineEnd?)`, `quote(field)`, `columns(text)`; `CsvError` with `line` |
| `internal.log` | levels `DEBUG INFO WARN ERROR OFF`; `debug info warn error(message)` on the default logger, `setLevel`, `defaultLogger()`, `setDefaultLogger`; `new Logger(name?, level?, timestamps?, file?)` with `log(level, message)`, `enabled(level)`, `format`, `startCapture()` / `stopCapture()`, a replaceable `clock`; `levelName`, `parseLevel` |
| `internal.term` | `red green yellow blue magenta cyan white black gray bold dim italic underline inverse(text)`, `color(text, name)`, `background(text, name)`, `rgb(text, r, g, b)`, `style`; `colorEnabled(stream?)` (`NO_COLOR`, `FORCE_COLOR`, a terminal), `setColor(on)`, `detectColor()`; `strip`, `visibleLen`; `clearScreen clearLine cursorUp cursorDown cursorLeft cursorRight moveTo hideCursor showCursor`; `new ProgressBar(total, width?, label?)` with `render`, `update`, `finish` |
| `internal.hash` | `crc32`, `crc32c`, `fnv1a32`, `fnv1a64`, `sha256`, `sha1`, `md5`, `hmacSha256(key, data)` over `u8[]` (and `crc32Text(s)`, `sha256Text(s)`, ... over a string's UTF-8 bytes); `sha256Hex`, `sha1Hex`, `md5Hex`, `hmacSha256Hex`, `hex(bytes)`, `hex32`, `hex64`, `utf8(s)` |
| `internal.pack` | `new Writer(bigEndian?)` with `u8 i8 u16 i16 u32 i32 u64 i64 f32 f64 boolean(x)`, `raw(bytes)`, `string(s, prefix?)`, `bytes`, `length`; `new Reader(data, bigEndian?)` with the same methods for reading, `raw(count)`, `string(prefix?)`, `pos`, `seek`, `skip`, `remaining`, `atEnd`; `PackError` |
| `internal.collections` | `Stack<T>`, `Queue<T>` (`push`, `pop`, `peek`: null when empty), `Deque<T>` (`pushFront`, `pushBack`, `popFront`, `popBack`, `get`), `Heap<T>(before)`, `Counter` (`add`, `get`, `mostCommon`); `zip`, `enumerate`, `flatMap`, `flatten`, `unique`, `groupBy`, `chunk`, `window`, `take`, `skip`, `sorted(xs, compare)`, `reversed`, `repeatValue(x, n)`, `rangeList(start, end, step?)`, `binarySearch`, `lowerBound` |
| `internal.date` | `date(year, month, day, hour?, minute?, second?, millisecond?)`, `fromMs`, `now()`, `parse(text, pattern?)`, `daysBetween`, `isLeapYear`, `daysInMonth`; a `DateTime` has the parts, `ms()`, `weekday()`, `weekdayName()`, `dayOfYear()`, `addDays/hours/minutes/seconds/ms/months/years`, `compare`, `format(pattern?)` (`YYYY-MM-DD HH:mm:ss.SSS`, `MMMM`, `dddd`, `[text]`); UTC only; `DateError` |
| `internal.config` | `parse(text)` of `control/config.avc` / `package.avm`-style text into a `Section` (`entries`, `get(path)`, `getString/integer/number/boolean(path, fallback?)`, `getStrings`, `getSection`, `set(path, value)`), `stringify(section)`; `ConfigError` with `line` |

The `internal.` modules at the end of the table are written in Aevium itself (`lib/*/*.av`, built
into `av`): they work the same on every target, and their classes are imported by name
(`import { Parser } from internal.args`), or used through the module (`new pack.Writer()`). 

There are more modules than the table shows, among them `internal.net` (sockets),
`internal.strings`, `internal.xml`, `internal.compress`, `internal.crypto`, `internal.sqlite`,
`internal.image` and `internal.webserver`. `av internal` lists them all, and the
[reference](reference/README.md) has a page for each module a program uses.

`Math.abs`, `Math.min`, `Math.max` and `Math.pow` keep whole numbers whole (`Math.max(3, 9)` is `9`); the
other `Math` functions take and give `number`s.

`print` ends the line; `process.write` does not, and `process.writeErr` / `process.printErr`
write to the error output. `process.run` gives what a program printed and fails if it reports a
failure; `process.exec` gives the exit code instead. Both start the program directly, so each
argument arrives exactly as written (no shell reads it on the way):

```aevium
import * as process from internal.process
import * as text from internal.text
import * as path from internal.path
import { assertNear, assertThrows } from internal.test

const shell = process.platform() == "windows" ? ["cmd", "/c"] : ["sh", "-c"]
const code = process.exec(shell[0], [shell[1], "echo hello && exit 3"])
process.write("exit code: ")
print(code, process.lastOutput().trim())
print(text.toBase(255, 16), text.fromBase("ff", 16), text.toBase64(text.toBytes("Hi")))
print(path.normalize("notes/../data//2026/./log.txt"), path.relative("data", "data/2026/log.txt"))
assertNear(0.1 + 0.2, 0.3)
assertThrows(() => { text.fromHex("xyz") })
```

Built-in functions that need no import: `print`, `warn` and `error` (the last two write to
standard error), `input`, `assert`, `panic`, `string`, `integer`, `number`, `bigint`, the sized conversions
(`u8`, `i32`, ...), `div` (whole-number division, section 4), and for tasks `Channel`,
`parallel` and `sleep` (section 7). `Math` is a global too: `Math.sqrt`, `Math.floor`,
`Math.ceil`, `Math.round`, `Math.abs`, `Math.min`, `Math.max`, `Math.pow`, `Math.PI`, ... (there
is no `internal.math` to import).

## 19. Working at a low level

**Bytes.** A `u8[]` is a buffer of raw bytes (one byte per element in native code).

```aevium
import * as bits from internal.bits
import * as text from internal.text

const header: u8[] = [0, 97, 115, 109]            // the first bytes of a .wasm file
header.push(u8(1))
const packed = integer(header[1]) << 8 | integer(header[2])
print(header, packed, text.toBytes("hé"), text.fromBytes([104, 105]))
print(bits.floatBytes(1.0))
```

`fs.readBytes` / `fs.writeBytes` read and write binary files; `process.readBytes` and
`process.readLine` read standard input exactly.

**Sizes and layout.** In native code a class is laid out like a C struct: an 8-byte header that
identifies the type, then the fields in the order you wrote them, each at the next offset that
suits its size. Choosing field types chooses the layout:

```aevium
class Pixel {
    declare {
        r: u8
        g: u8
        b: u8
        alpha: f32
    }
}
const p = Pixel { r: 255, g: 128, b: 0, alpha: 0.5 }
p.r += 1               // wraps to 0
print(p)
```

Here `r`, `g`, `b` sit at offsets 8, 9, 10 and `alpha` at 12; one `Pixel` is 16 bytes. The
editor shows these numbers when you hover a type, a variable or a parameter, and the native
backend checks them against the C compiler on every build.

The rest of this section is for native programs and the own backends (`-t x86`, `-t thumb`,
`-t riscv`), and most of it needs **manual memory**:
the line `"use manual memory"` at the top of the file, or `memory = "manual"` in the project's
`control/config.avc` (§17). The examples below leave that line out to stay short.

The interpreter, JS and wasm targets refuse these features
with an error that says so; `av check` and the editor accept them on any file.

**Exact layouts.** `raw` before `class` removes the header: the object is exactly
its fields, laid out as C would. `packed` also removes the gaps between fields. Such a type
cannot be inherited from or used through an interface (an object no longer records what it
is). A third layout, `union`, is described below. `sizeOf(Type)` is the size in bytes and `offsetOf(Type, field)` where a field starts (constants, worked out for the target), and `Type.at(address)` is the object that lives at
an address, which is how a table handed over by hardware or a boot loader is read:

```text
packed class Header {
    declare {
        magic: u8       // offset 0
        size: u32       // offset 1: no gap
        tag: u16        // offset 5
    }
}                       // 7 bytes

const h = Header.at(0x9000)        // the Header stored at address 0x9000
if (h.magic == 0x7F) { print(h.size) }
h.tag = 2                          // writes straight to that memory
```

A field of a `raw` or `packed` type can be a **fixed-size array**, `name: u8[16]`, whose
elements are stored inside the object itself (an ordinary `u8[]` field holds a reference to an
array stored elsewhere). It always has exactly that many elements: a struct literal may leave it
out (it starts as zeros) or give all of them, `x.name[i]` reads and writes one element in place,
`x.name = [...]` copies a whole array of the same length in, and using `x.name` as a value gives a
copy. Methods that would change the length (`push`, `pop`, ...) are compile errors.

```text
raw class DirEntry {
    declare {
        name: u8[11]        // offsets 0..10
        attributes: u8      // offset 11
        size: u32           // offset 12
    }
}

const e = DirEntry.at(address)
e.name[0] = 0xE5        // marks the entry as deleted, in place
```

**Unions.** `union` before `class` makes every field start at offset 0, so all
fields share the same bytes. Writing one field changes what the others read. The object is as
big as its largest field. Use it to look at the same bytes in two ways:

```text
union class Word {
    declare {
        value: u32          // offset 0, 4 bytes
        bytes: u8[4]        // offset 0, the same 4 bytes
    }
}                           // 4 bytes

const w = Word { value: 0x11223344 }
print(w.bytes)          // [68, 51, 34, 17]: the lowest byte comes first
w.bytes[0] = 0
print(w.value)          // 287453952, which is 0x11223300
```

- A literal gives exactly one field (`Word { value: 1 }`). The bytes it does not cover are zero.
- Fields can be numbers, booleans and fixed-size arrays of them. Strings, arrays and objects are
  not allowed: they are references, and other bytes read as a reference would point nowhere.
- Everything else works as for `raw` types: `sizeOf(Word)`, `Word.at(address)`, methods (with
  `union class`), printing. `print(w)` shows every field.
- Nothing records which field was written last. Keep that in a field of another type next to
  the union if you need it.

**Bitfields and big-endian fields.** A field of a `raw` or `packed` type can be some bits of a
whole number (`mode: u32 : 3`), and a field of a `raw`, `packed` or `union` type can be stored
with its highest byte first (`length: u16be`; also `u32be`, `u64be`, `i16be`, `i32be`, `i64be`),
as network packets and many device structures are. Both are read and written as ordinary
numbers, on every target:

```aevium
raw class Control {
    declare {
        enable: u32 : 1 // bit 0
        mode: u32 : 3 // bits 1 to 3
        level: i32 : 4 // bits 4 to 7, signed
        reserved: u32 : 24 // the bits of a group add up to the size of its type
        length: u16be // stored as two bytes, the higher one first
        tag: u16
    }
}

const c = Control { enable: 1, mode: 5, length: 258, tag: 1 }
c.mode += 1
c.level = -2
c.length += 1
print(c.mode, c.level, c.length)        // 6 -2 259
print(c)
```

- Bitfields of the same size that follow each other share one number of that size, the first
  in its lowest bits. A group may leave bits over: its number still takes its whole size, the
  next field comes after it, and every write leaves the unnamed bits 0. A group must start right
  where the field before it ends (E0387): then every C compiler lays the type out the same way.
- A value that does not fit a bitfield keeps its lowest bits; a signed bitfield keeps its sign.
  A literal of a `raw` or `packed` type may leave out any number, boolean, bitfield or
  big-endian field (0).
- The big-endian types are field types only (E0389 for a variable: use `u16`).
- A bitfield can hold a plain enum (`mode: Mode : 2`, read as `Mode || null`), and a field can be
  `readonly` (writing it is E0382) or `writeonly` (reading it is E0400), for device registers.
- A top-level `const` of a whole number written out (`const FAST = 2`) adapts to a sized type
  where one is wanted, as the number itself does.

**Objects inside objects, alignment and typed pointers** (native code and the x86, thumb and
riscv targets):

```text
"use manual memory"
packed class Header { declare { kind: u8, length: u16be } }

raw class Packet align(16) {       // objects start at a multiple of 16 bytes
    declare {
        id: u32
        header: inline Header       // the Header itself, not a reference to one
        parts: inline Header[4]     // four of them, one after the other
        crc: u32 align(8)           // this field starts at a multiple of 8
        next: ptr<Packet>           // the address of another Packet
    }
}

const p = Packet { id: 1, header: Header { kind: 2, length: 20 }, crc: 0, next: ptr<Packet>(0) }
p.header.length += 1                // changes the bytes inside `p`
p.parts[1].kind = 9                 // `p.parts` is a `ptr<Header>` to the first of the four

const screen = ptr<u16>(0xB8000)    // an address with the type of what is there
screen[0] = 0x0F41                  // the first u16; screen[1] is 2 bytes further
const second = screen + 1           // pointer arithmetic counts in elements
print(second[0], usize(second) - usize(screen), p.next.isNull())
```

- `inline` stores another `raw` / `packed` / `union` object inside this one, as a nested struct
  is in C. `p.header` is that object, not a copy (a reference into `p`: reading it needs manual
  memory, and `p` must stay in use meanwhile); `p.header = other` copies `other` in.
- `align(N)` (a power of two) after a type's name or a field's type raises its alignment;
  objects made with a literal are placed accordingly.
- `ptr<T>` points at a number, a boolean, a `raw` type or another pointer: `ptr<T>(address)`
  makes one, `p[i]` reads and writes the i-th `T` (for a `raw` type: the object there), `p + n`
  and `p - n` move by whole elements, `p.isNull()` tests for 0, `usize(p)` gives the address.
  Nothing is checked, so pointers need manual memory (E0393 otherwise).
- `volatile` before a type (`status: volatile u32` in a `raw` class, `ptr<volatile u32>(addr)`):
  every read and write is one access, in order, never left out or merged (E0342 elsewhere).
- `atomic<u32>` (also `i32`, `u64`, `integer`, `usize`): `load`, `store`, `add`, `sub`,
  `exchange`, `cas(expected, v)`, `bitAnd`/`bitOr`/`bitXor`, each one indivisible step for
  interrupt handlers, other cores and C threads; `atomic<u32>(0)` makes one, and in a `raw` class
  the field is stored in place.

See [low-level](reference/low-level.md#bitfields) for the details.

**The address of an object.** `object.address()` is where an object of a `raw`, `packed` or
`union` type is in memory, as an `integer`. It is the opposite of `Type.at(address)`:

```text
import * as mem from internal.mem

raw class Entry {
    declare {
        kind: u8
        length: u16
    }
}

const e = Entry { kind: 1, length: 20 }
const where = e.address()
const same = Entry.at(where)        // the same object, not a copy
same.length = 21
print(e.length)                     // 21
print(mem.readU16(where + 2))      // 21: `length` is at offset 2
```

An object never moves, so its address stays the same. The address is good for as long as the
program still uses the object itself: keep `e` in a variable, a field or an array while the
address is in use (for example while a device or a C function holds it). The number alone does
not keep the object alive. Memory from `mem.alloc` stays until `mem.free`.

If the type has its own method called `address`, that method is called instead. A field may be
called `address` (`e.address` is the field, `e.address()` is where the object is).

**Raw memory.** `internal.mem` works on addresses, which are plain `integer`s:

| | |
|---|---|
| `alloc(size)`, `free(address)` | a block of memory outside the garbage collector |
| `readU8` `readU16` `readU32` `readU64` `(address)` | the value stored at an address |
| `writeU8` ... `writeU64` `(address, value)` | store a value at an address |
| `copy(to, from, count)`, `fill(address, value, count)` | move or set bytes |
| `data(array)` | the address of an array's elements |
| `textData(text)`, `textSize(text)` | the address of a text's bytes and how many there are |
| `bytesAt(address, count)`, `stringAt(address, length)` | copy memory into a `u8[]` or a `string` |

```text
import * as mem from internal.mem

mem.writeU16(0xB8000, 0x0F41)      // a white "A" in the top-left corner of a PC text screen
const p = mem.alloc(16)
mem.writeU32(p, 0xDEADBEEF)
print(mem.readU8(p))               // 239: the lowest byte comes first
mem.free(p)
```

Reads and writes through `internal.mem` happen exactly as written (the compiler does not remove or
reorder them), so use them for device registers. Fields of an object from `Type.at(address)`
are ordinary memory accesses, which the compiler may combine: fine for tables in memory. For
registers, write the field as `volatile` (`status: volatile u32`, above) or use `internal.mem`.

**Code written in assembly or C.** `extern function` declares a routine that is linked in from
another object file. Its parameters and result should be numbers or booleans.

```text
extern function outb(port: u16, value: u8)
extern function inb(port: u16): u8

outb(0x3F8, 65)                     // send "A" to the first serial port
```

**Inline assembly.** `asm("instructions", a: x, d: y)` runs x86 instructions (AT&T syntax, as
GNU `as` writes them) in the middle of Aevium code. The named values go into registers first —
`a`, `b`, `c`, `d`, `si`, `di` are the accumulator, base, count, data, source and destination
registers at the machine's word size — and the result is what register `a` holds afterwards.
The compiler assumes the instructions may read and write any memory.

```text
function outb(port: u16, value: u8) {
    asm("outb %al, %dx", a: value, d: port)
}
function swapBytes(x: u32): integer => asm("bswap %eax", a: x)
asm("cli")                          // no result needed
```

Registers have different names at each word size (`%eax` is the 32-bit accumulator, `%rax` the
64-bit one), so write the names of the processor you build for. On the native target inline
assembly needs clang or gcc as the C compiler (set `AEVIUM_CC`, or build with `--freestanding`);
with MSVC it is a compile error. The own backends always have it, for the processor they build for.

**The Aevium assembler and linker.** Two tools written in Aevium itself (`tools/` in the
repository) are part of `av`:

- `av asm boot.S -o boot.o` assembles x86 assembly in AT&T syntax into an ELF object file:
  labels (also `1:` with `1b` / `1f`), expressions, the usual directives (`.section`, `.long`,
  `.quad`, `.ascii`, `.align`, `.skip`, `.org`, `.fill`, `.set`, `.global`, ...), the
  integer, system, string and port instructions (also `cmovCC`, `shld`/`shrd`, `bt*`,
  `bsf`/`bsr`, `popcnt`/`lzcnt`/`tzcnt`, `cmpxchg`, `xadd`, `movbe`, and the prefixes `rep`,
  `lock`, `data16`, `data32`, `addr16`, `addr32`), x87 floating point (`flds`/`fldl`/`fldt`,
  `fadd`, `fsubrp`, `fcomip`, `fnstsw`, ... with `%st` and `%st(i)`) and SSE/SSE2 (`movss`,
  `movsd`, `addsd`, `cvtsi2sd`, `cvttsd2si`, `ucomisd`, `xorps`, `pxor`, `movd`/`movq`,
  `ldmxcsr`, ... with `%xmm0` ... `%xmm15`). A distance `name - .` to a name in another section
  or file becomes a PC-relative relocation. The source says which kind of code follows:
  `.code16` (16-bit real mode, as in a boot sector), `.code32` (32-bit protected mode, what a
  file starts with) or `.code64` (64-bit long mode, with `%rax` ... `%r15`, `name(%rip)`,
  `movabs`, `syscall`, ...). A file may switch between them, as boot code does on its way up.
  A file that contains `.code64`, or is assembled with `--64`, becomes a 64-bit object file and
  starts in 64-bit code; any other becomes a 32-bit one. `--listing` prints the bytes each line
  became. Its output is the same as clang's, byte for byte. `--thumb`, `--arm64` and `--riscv`
  assemble code for those processors.
- `av link -o image.elf a.o b.o` joins x86 object files (all 32-bit, or all 64-bit) into an
  image at a fixed address (`--base`, default 1 MiB), with the entry point `--entry` (default
  `_start`) and the sections named by `--first` (default `.multiboot`) at the very start. It
  checks that a Multiboot boot header is where boot loaders look for it, names every undefined
  symbol, and reports an address that does not fit where the code wants to store it.
  `--format` picks the file: `elf` (the default: 32- or 64-bit like the object files), `elf32`
  (a 32-bit ELF file also around 64-bit code, the form Multiboot boot loaders take), `elf64`,
  or `binary`.
- `av link --format binary --base 0x7C00 -o boot.bin boot.o` writes only the program's bytes,
  from the base address up, with no header: a boot sector or a ROM image.
- `av link --format efi -o hello.efi hello.o` writes a 64-bit UEFI program (the kind of file
  today's PC firmware starts), with the entry point `efi_main`. The firmware loads such a
  program wherever it has room, so its code must reach data as `name(%rip)` and store addresses
  with `.quad`; the linker lists those for the firmware and refuses anything else.
  (A UEFI program written in Aevium: `av build --uefi`, in the
  [targets](reference/targets.md) page.)
- `av link --format pe -o app.exe a.o` writes a Windows program instead. Windows functions are
  called as `call *__imp_Name`; they are looked up in kernel32.dll unless
  `--import user32.dll:MessageBoxA,...` names another library.

**Machine code without a C compiler.** Aevium's own backends turn a program straight into machine
code: the compiler writes assembly, and `av asm` and `av link` (both written in Aevium) turn that
into the program. Nothing from outside Aevium is used. `av build` takes them without being asked;
`-t` names one (§21):

```text
av build app.av                         a program for this computer
av build app.av --os linux              the same for another system
av run app.av -t x86                    built and started at once
av build kernel.av -t x86 --freestanding --boot boot.S
                                        no operating system: an image a boot loader can start
```

They compile the whole language and the built-in library, and follow the same rules as the other
targets, the order of evaluation (§4) included. The few things a backend cannot do are errors that
name them when you build (E0914, E0915, E0954, ...), never wrong code:

- npm, Node and Python libraries (they need JavaScript);
- a C library in a program without an operating system;
- fibers in a program that also has tasks;
- a few rare forms of `raw` types ([targets](reference/targets.md#x86) lists them).

A panic prints the message and the place (`file:line:column`) and ends the program with code 101.
`**`, `sin`, `exp`, `log` and their relatives can differ from another target's in the last digit, in
rare cases, because each system rounds these a little differently. A freestanding program that uses
`number` or `f32` must turn SSE on in its boot code.

Memory: strings, arrays and objects live in a heap that grows as needed (a freestanding program has
one fixed block, 1 MiB or `--heap`). A collector gives back what the program can no longer reach. It
looks at every word on the stack and in the top-level variables and keeps whatever such a word could be
the address of, so now and then a value is kept longer than needed, never given back too early. It
does not see an address that is kept only as a number in memory from `mem.alloc` or in a `raw` object.
Memory from `mem.alloc` stays until `mem.free` (freeing something twice, or something `mem.alloc` did not
return, is a panic).

**Programs with no operating system.** `av build app.av -t native --freestanding` builds an
object file that needs nothing underneath it: no C library and no operating system. Add
`--arch` to choose the processor (`x86`, `x86_64`, `arm64` for 64-bit ARM, `arm` for 32-bit
ARM), and `--boot boot.S` to have the boot code assembled and everything linked into `app.elf`:

```text
av build kernel.av -t native --freestanding --arch x86 --boot boot.S -o build
av build kernel.av -t native --freestanding --arch arm64 --boot boot.S -o build
```

This way goes through C (`-t native`) and needs a C compiler. The own backends do the same without one:
`-t x86` (also `--arch x86_64`) and `-t arm64` for kernels, `-t thumb` and `-t riscv` for
microcontrollers ([firmware](reference/firmware.md)). For `x86` and `x86_64` the boot code is
assembled and the image linked by `av asm` and `av link`. For `arm64` and `arm` on the C route the C
compiler does both steps, and reads where the parts of the image go from the file `linker.ld` next to
the boot file.

- Execution starts in the function named `kernel_main` (`--entry name` picks another name),
  after the top-level statements have run.
- Everything `print` writes is passed, byte by byte, to `function aevium_putc(c: u8)`, which
  you write (a screen or serial-port driver). `function aevium_halt()` is called when the
  program ends or stops on an error nobody caught.
- Memory comes from a fixed block inside the program (1 MiB; `--heap 64M` or `"use heap 64M"`
  changes it). The garbage collector runs here too and gives back what is no
  longer used, so programs can allocate far more than the block holds over their lifetime.
- The whole language works: classes, arrays, maps, closures, `try`/`catch`, strings. Of the
  built-in library, `internal.mem` and `internal.bits` are available; modules that need an operating
  system (`fs`, `process`, `time`, ...) are compile errors.
- Functions that take and return numbers get plain C names, so assembly can call them.
- Turning the generated C into machine code needs clang or gcc (`AEVIUM_CC`, else `clang` or
  `gcc` on the PATH, else a Zig toolchain under `~/.aevium/zig`); assembling and linking do not
  on x86. For ARM the compiler must be one that can build for ARM: `zig cc` can, and so can a
  clang or a gcc made for ARM that `AEVIUM_CC` names.
- The pieces the runtime needs from the processor itself (jumping out of nested calls for
  `try`/`catch`, and dividing 64-bit numbers on 32-bit processors) are written out for x86,
  x86_64, 32- and 64-bit ARM and 64-bit RISC-V.

`examples/firmware` has programs for microcontrollers written this way.

## 20. JavaScript and Python libraries

```text
import _ from npm.lodash
import { readFile } from node.fs
import * as np from py.numpy
```

Values from these libraries are `any`. Programs that use them run on the JS target (and the wasm
target, whose JS module does the calls); `av file.av` switches to it automatically.

### Web pages: `.avp`, `.avs`, `.avw`

A web site is written in three kinds of files: [`docs/reference/web.md`](reference/web.md)
describes them, and `examples/web/shop` is a small site. `av build page.avp` writes the site to
`dist/`, `av serve` shows it at `http://localhost:8080` and builds it again after a change,
`av new name --web` starts one.

A **page** (`.avp`) is an HTML file and a **style** (`.avs`) a CSS file, with nothing added. A
page names its styles and scripts by their source files; building copies it as it is and only
changes those addresses to what the files become (`shop.avs` -> `shop.css`, `shop.avw` ->
`shop.js`, adding `type="module"` to the script). A page names source files only (`shop.css`
is an error where `shop.avs` exists), and its code lives in the `.avw`: inline `<script>` code
and `onclick=...` attributes are errors (language 0.7):

```avp name=index.avp
<!doctype html>
<html lang="en">
  <head>
    <title>Corner Shop</title>
    <link rel="stylesheet" href="shop.avs">
    <script src="shop.avw"></script>
  </head>
  <body>
    <button id="more">More</button> <span id="count">0</span>
  </body>
</html>
```

```avs name=shop.avs
#count { font-weight: bold; }
```

A **web script** (`.avw`) is ordinary Aevium code compiled to JavaScript, which runs in the
page: its top-level statements run when the page has loaded, and it has `document`, `window`,
`fetch`, `storage`, `after` / `every` and `console` without an import (typed: `document.querySelector`
gives an `Element || null`):

```avw name=shop.avw
const count = document.querySelector("#count")
let clicks = 0
document.querySelector("#more")?.addEventListener("click", event => {
    clicks += 1
    count?.textContent = `${clicks}`
})
```

Three small additions to the language came with it and work in every file: `x?.field = value`
sets the field only when `x` is not null; a keyword can be a name after `.` and as
a method's name (`registry.create("p")`); and a web script needs no `async` or `await`
(Aevium works out which functions wait; since language 0.7 a web script refuses both words).

## 21. Targets

`av run` starts a program in the interpreter, `av build` makes a program for this computer with
Aevium's own backend. `-t` names another target, `--os` and `--arch` another system:

| | Interpreter | JS (`-t js`) | Wasm (`-t wasm`) | Own backends (`av build`) | Through C (`-t native`) |
|---|---|---|---|---|---|
| Needs | nothing | Node or a browser | Node or a browser | nothing | a C compiler (MSVC, clang or gcc) |
| Speed | slowest | fast | fast | fast | fastest |
| npm / Python libraries | through JS | yes | yes | no | no |
| Tasks (`spawn`, `parallel`) | take turns | take turns | take turns | threads, on several cores | threads, on several cores |
| Memory | freed automatically | freed automatically | freed automatically | garbage collector | garbage collector |
| Exact 64-bit `integer` | yes | up to 2^53 | up to 2^53 | yes | yes |

All of them compile the whole language, and print the same output. The own backends:

| Option | Makes |
|---|---|
| `-t x86` | programs for Windows, Linux and Intel Macs, apps with a window, shared libraries, kernels and UEFI applications; 32-bit by default, `--arch x86_64` for 64-bit code (what plain `av build` takes on a PC), `--arch x86_16 --boot bios` for real mode |
| `-t arm64` | programs for 64-bit ARM: Linux, macOS on Apple's processors, Windows on ARM; kernels |
| `-t thumb` | firmware for Cortex-M (`--board`, `--arch cortex-m3`, `[firmware]` in `control/config.avc`) |
| `-t riscv` | firmware for 32- and 64-bit RISC-V (`--board sifive_e`, `virt`) |
| `-t wasi` (or `--os wasi`) | stand-alone WebAssembly with the whole program inside |

`-t python` and `-t circuitpython` write the program as Python
([CircuitPython](reference/circuitpython.md)). Something a target lacks is an error naming it, never
wrong code. The wasm target writes the `.wasm` file itself: arithmetic, control flow and calls run as
WebAssembly, while strings, arrays and objects are values owned by the JS engine.

### Building for another system

```text
av build app.av --os linux --arch arm64      a Linux program for 64-bit ARM
av build app.av --os windows --arch x86_64   a Windows program
av build app.av --os macos --arch arm64      a macOS program for Apple's processors
av build app.av --os wasi                    stand-alone WebAssembly
```

Leaving out `--arch` means the kind of processor this computer has; leaving out `--os` means this
computer's system. These need nothing but `av`. The build prints which file it made and what it is
for. You copy that file to the other computer and start it there, or start it with an emulator;
`av run` refuses, because this computer cannot start it.

- `-t native` builds for the same systems through C, and for some the own backends do not cover
  (Linux on 32-bit ARM and on RISC-V). It needs a C compiler that can build for other systems: the
  Zig toolchain's `zig cc`, found through `AEVIUM_CC`, under `~/.aevium/zig`, or as `zig` on the
  PATH. Without one the build stops with error E0923, which says how to get one.
- The language is the same everywhere: 64-bit `integer`, the same rounding of `number`, the same
  output.
- [Targets](reference/targets.md) says which combinations exist and which have been run on real
  computers.

**Stand-alone WebAssembly (`--os wasi`).** `-t wasm` makes a `.wasm` file that needs a JS engine
next to it. `--os wasi` makes one that needs none: it runs in a WASI runtime such as
`wasmtime app-wasi.wasm`. The whole program, strings, objects and the garbage collector included, is
inside, and `try` / `catch` work. Three things a WASI runtime does not offer are refused or stop with
an error: tasks (E0927), sockets, and starting other programs. Files work inside the folders the runtime
is told to share (`wasmtime --dir=.`).

## 22. Not in the language yet

- **A generic function as a value** (`const f = id`) works on the interpreter, JS and wasm; compiled
  programs refuse it (E0910). Write a lambda that names its types: `(x: integer) => id(x)`.
- **Fibers in a program with tasks** on the own backends ([internal.fiber](reference/internal-fiber.md)).
- **Tasks on several cores** in JavaScript and WebAssembly: there they take turns on one core.
- **Stack traces** of programs made by plain `av build`: an error shows the message and the place.
- **Literal types by themselves:** `const d = "up"` is a `string`, not `"up"`; write
  `const d: "up" = "up"`.
- **In `av asm`:** AVX instructions and Intel syntax.

[Known limits](reference/known-limits.md) lists what costs more than you would expect.
