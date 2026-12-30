# Types

> **In short.** Every value has a *type* that says what kind of value it is: `integer`,
> `number`, `string`, `boolean`, an array `T[]`, your own classes, and so on. Aevium checks all
> types **before** the program runs, so a value of the wrong kind is reported as an error instead
> of causing a strange result later. You rarely write types: the compiler works them out from the
> values. Nothing converts from one type to another on its own, except a whole number where a
> `number` is expected. The type `any` is the one
> exception to the checking: it holds a value of any type and checks it while the program runs.

**On this page**

- [All the types](#all-the-types)
- [Type aliases: `type Name = ...`](#type-aliases-type-name--)
- [Other names for the same types](#other-names-for-the-same-types)
- [Where types are written](#where-types-are-written)
- [How types are worked out](#how-types-are-worked-out)
- [Nothing converts on its own](#nothing-converts-on-its-own-with-one-exception)
- [Static and dynamic typing](#static-and-dynamic-typing)
- [`any`: a value of any type](#any-a-value-of-any-type)
- [`void`: no value](#void-no-value)
- [Unions and literal types](#unions-and-literal-types)
- [Types made from other types](#types-made-from-other-types)
- [What the type system cannot express yet](#what-the-type-system-cannot-express-yet)
- [Common mistakes](#common-mistakes)

## All the types

| Type | What it holds | Example | Page |
|---|---|---|---|
| `integer` | a whole number, 64 bits | `42`, `-7` | [numbers](numbers.md) |
| `number` | a number with a fraction, 64 bits | `3.14`, `2.0` | [numbers](numbers.md) |
| `i8` `i16` `i32` `u8` `u16` `u32` `u64` `f32` | numbers of an exact size | `const b: u8 = 255` | [numbers](numbers.md#sized-number-types) |
| `bigint` | a whole number of any size | `123n` | [internal.bigint](internal-bigint.md#literals-and-the-bigint-type) |
| `boolean` | `true` or `false` | `5 > 3` | [booleans](booleans-and-conditions.md) |
| `string` | text | `"Ada"` | [strings](strings.md) |
| `T[]` | an array of `T` | `[1, 2, 3]` is an `integer[]` | [arrays](arrays.md) |
| `Map<K, V>` | a lookup table from keys `K` to values `V` | `new Map()` | [maps](maps.md) |
| `Set<T>` | a group of `T` without repeats | `new Set([1, 2])` | [sets](sets.md) |
| `(A, B)` | a tuple: a fixed group of values | `("Ada", 36)` | [tuples](tuples.md) |
| `(A, B) => R` | a function taking `A` and `B`, giving `R` | `(x: integer) => x * 2` | [functions](functions.md#function-types) |
| `T \|\| null` | a `T`, or `null` (nothing) | `const m: string \|\| null = null` | [null](null.md) |
| `A \|\| B` | an `A` or a `B` (a union) | `const id: integer \|\| string = 3` | [below](#unions-and-literal-types) |
| `"up" \|\| "down"`, `1 \|\| 2` | one of these literals | `type Dir = "up" \|\| "down"` | [below](#unions-and-literal-types) |
| your `class` types | objects with fields | `Point { x: 1.0, y: 2.0 }` | [objects](objects-and-define.md), [classes](classes.md) |
| your `enum` types | one of several variants | `Shape.Circle(1.0)` | [enums](enums.md) |
| your `interface` types | anything that has certain methods | `HasArea` | [interfaces](interfaces.md) |
| `any` | a value of any type, checked while running | `const v: any = 3` | [below](#any-a-value-of-any-type) |
| `void` | no value: what a function without a result gives | | [below](#void-no-value) |

A range such as `0..5` is not a type of its own: used as a value it is an `integer[]` (see
[ranges](ranges.md)).

## Type aliases: `type Name = ...`

`type Name = Type` gives a type a name of your own. The alias stands for that type everywhere a
type can be written; it is not a new type, so values of the two mix freely. An alias can have
type parameters (`type Pair<T> = (T, T)`, used as `Pair<integer>`), and `export type` makes it
usable in the files that import it ([modules](modules-and-imports.md)).

```aevium
type UserId = integer
type Pair<T> = (T, T)
type Handler = (string) => void
type Grid = integer[][]

function nextId(id: UserId): UserId => id + 1
const corners: Pair<integer> = (0, 10)
const shout: Handler = text => print(text.toUpperCase())
const g: Grid = [[1, 2], [3, 4]]
const plain: integer = nextId(41)
shout(`${plain} ${corners} ${g[1][0]}`)
```

```text
42 (0, 10) 3
```

- Aliases are declared at the top level of a file (inside a function: error E0125), and can be
  used before the line that declares them.
- An alias that leads back to itself (`type List = List[]`) is error E0395; for a type that holds
  values of its own kind, declare a [`class`](classes.md).
- An alias cannot be used to make objects (`new Handler()`, `UserId { }`): write the type itself.
- `type` is a word only at the start of such a line: elsewhere it can be a variable or a
  parameter name (`const type = "kind"`).

## Other names for the same types

`f32` can also be written `single`. Names from other languages, such as `int`, `float`, `str`,
`bool`, `byte`, `double`, `i64` and `f64`, are not types: the error says which name to write
(E0131).

```aevium
const a: integer = 1
const b: number = 1.5
const c: string = "s"
const d: boolean = true
const e: number = 2.0
const f: single = 0.5
const g: u8 = 255
print(a, b, c, d, e, f, g)
```

```text
1 1.5 s true 2.0 0.5 255
```

## Where types are written

A type goes after a colon:

```aevium
const scores: integer[] = []                          // a variable
function area(w: number, h: number): number {         // parameters, and the result after `)`
    return w * h
}
const twice = (n: integer): integer => n * 2          // a lambda's parameter and result
class Point {
    declare {
        x: number // a field
        y: number
    }
}
print(scores, area(2.0, 3.0), twice(4), Point { x: 1.0, y: 2.0 })
```

```text
[] 6.0 8 Point { x: 1.0, y: 2.0 }
```

Types are **required** on:

- function parameters (`function area(w: number, ...)`), except for lambdas whose parameter
  types are known from where they are used (`xs.map(x => x * 2)`);
- fields of `class`;
- empty arrays, maps and sets, and variables that start as `null`;
- every variable, in a file with [static typing](#static-and-dynamic-typing).

A function **result** type is written after the parameters. A named function without one gives
back nothing (`void`); a lambda without one gets the type of what it returns.

## How types are worked out

When a type is not written, the compiler works it out ("infers" it) from the value:

| Value | Type |
|---|---|
| a whole number written in the program: `5`, `-3`, `0xFF`, `1_000` | `integer` |
| a number with a point or exponent: `1.5`, `2.0`, `1e3` | `number` (with `float = "single"`: `f32`) |
| `"..."`, `'...'`, `` `...` `` | `string` |
| `true`, `false`, a comparison | `boolean` |
| `[1, 2]` | `integer[]` (all items must agree) |
| `Point { ... }`, `new Account(...)` | that type |
| `a + b` and other operations | the type of the operands (the same for both; a whole number next to a `number` gives a `number`) |
| a call | the function's result type |
| `if (...) { a } else { b }` | the type both branches give |
| `if (...) { a } else { null }` | `T \|\| null`, where `T` is the type of `a` |

```aevium
const count = 3                                // integer
const ratio = 0.5                              // number
const names = ["Ada", "Bob"]                   // string[]
const first = names[0]                         // string
const lengths = names.map(n => n.length)        // integer[]: the lambda gives integers
const found = if (count > 2) { "many" } else { null }   // string || null
print(count, ratio, names, first, lengths, found)
```

```text
3 0.5 ["Ada", "Bob"] Ada [3, 3] many
```

**A number written in the program takes the type it is used as.** Where a `number` is expected,
`2` is `2.0`; next to a `u8`, `1` is a `u8`:

```aevium
let height: number = 2               // 2.0
const half = height / 2              // 2 here is a number: no error
const small: u8 = 250
print(height, half, small + 10)      // 10 is a u8: the sum wraps around at 256
```

```text
2.0 1.0 4
```

A variable is different: it keeps its type. The one conversion it gets by itself is from a whole
number to a `number`; see [below](#nothing-converts-on-its-own-with-one-exception).

**A lambda learns its parameter types from where it is used.** In `names.map(n => n.length)`, `n`
is a `string` because `names` is a `string[]`. A lambda stored in a variable has no such hint, so
its parameters need types: `const twice = (n: integer) => n * 2`.

**When nothing says enough**, the compiler asks for the type:

```aevium fails
const nothing = null
```

```text
error[E0363]: cannot tell what type `nothing` should have
  --> main.av:1:17
   |
 1 | const nothing = null
   |                 ^^^^ `null` alone does not say what the variable will hold
   |
   = help: add a type: `const nothing: string || null = null`
```

The same happens for `[]` (E0303) and `new Map()` / `new Set()` (E0371) without a type.

## Nothing converts on its own (with one exception)

A number is never quietly turned into a string, a string into a number, a `number` into an
`integer`, and so on. When the types do not fit, the compiler says so, and you convert with the
name of the type you want:

```aevium fails name=speed.av
const distance = 100
const hours = "1.5"
print(distance / hours)
```

```text
error[E0304]: cannot apply `/` to `integer` and `string`
  --> speed.av:3:7
   |
 3 | print(distance / hours)
   |       ^^^^^^^^^^^^^^^^ invalid operands
   |       -------- this is an `integer`
   |                  ----- this is a `string`
   |
   = help: to compute with a number written as text, convert the text: `integer(...)` around it
```

The one exception (since language 0.4): a whole number becomes a `number` where a `number` is
expected or next to one, because that loses nothing
([numbers](numbers.md#whole-numbers-where-a-number-is-expected)):

```aevium
const distance = 100
const hours = 1.5
print(distance / hours, integer(9.99), string(42) + "!", integer("42") + 1)
```

```text
66.66666666666667 9 42! 43
```

The conversions are listed in [built-in functions](builtins.md#conversions) and explained in
[numbers](numbers.md#conversions). There is also no "truthiness": an `if` needs a `boolean`, so
write `if (n != 0)` and `if (s != "")`, not `if (n)` ([booleans](booleans-and-conditions.md)).

## Static and dynamic typing

Aevium always knows every type before the program runs. The setting `typing` only decides **who
writes them**:

- `"dynamic"` (the default): the compiler works out the types of variables; you write them where
  it cannot.
- `"static"`: every variable, constant, `=>` parameter, loop variable and part of a pattern must
  have its type written (`for (const x: integer of xs)`, `const (a: integer, b: string) = pair`;
  since language 0.4). Choose it with `typing = "static"` in `control/config.avc`, or with the
  line `"use static"` at the top of a file.

```aevium
"use static"

const limit: integer = 10
const names: string[] = ["Ada"]
print(names.map((n: string) => n.length + limit))
```

```text
[13]
```

Without the types, a static file gets error E0390 (a variable) or E0392 (a `=>` parameter).
[`av fix --static`](tools.md#av-fix---static) writes them all into code that has none, and switches it to
static typing. See
[projects and settings](projects-and-settings.md) and
[variables](variables-and-constants.md#static-typing).

<a id="any"></a>

## `any`: a value of any type

A value of type `any` can be anything: a number, a string, an object, `null`. The compiler does
not know which, so it lets you do anything with it, and the program checks while it runs. `any` is
what [`json.parse`](internal-json.md) gives when you do not ask for a type, and what values from
npm and Python libraries are ([modules](modules-and-imports.md)).

```aevium
const a: any = 5
const b: any = "text"
print(a + 1, a * 2, b + "!", b.toUpperCase(), b.length, a == 5)
let v: any = 1
v = "now a string"           // an `any` variable can change what it holds
v = [1, 2]
print(v, v[1])
```

```text
6 10 text! TEXT 4 true
[1, 2] 2
```

**Getting a typed value out.** Putting an `any` where a type is expected (a typed variable, a
parameter, a field, a `return`) checks the value while the program runs. If it has the wrong
type, the program stops with a message that says what was expected; this can be caught.

```aevium
const boxed: any = "seven"
try {
    const n: integer = boxed
    print(n)
} catch (e) {
    print(e.message)
}
const ok: any = 7
const m: integer = ok
print(m + 1)
```

```text
expected an integer, found a string
8
```

This check is made for `integer`, `number`, `string`, `boolean`, classes, enums and `T || null` of
these. An interface type takes an object of a class (or an enum value) that has every method and
field the interface names; anything else stops there ("expected a Named, found a number", "...,
found a Rock"). An object that generic code put into an `any` (`Box { v: x }` in `boxAny<T>`) is
the instance its fields say: `boxAny(1.5)` read as a `Box<number>` is one, as a `Box<string>` it
stops. To ask before taking the value, use [`is`](type-tests.md): `if (v is integer) { ... }`.

**An array of mixed values** is an `any[]`. With the type written, a literal may mix items of
every type (without it, `[1, "two"]` is error E0301); items can also be pushed one by one:

```aevium
const mixed: any[] = [1, "two"]
mixed.push(null)
for (const x of mixed) {
    print(x, x is integer, x is string)
}
```

```text
1 true false
two false true
null false false
```

**Use `any` sparingly.** Mistakes with an `any` show up only when that line runs:
the program stops there when the value is not what the code expects (for example `"text" + 5`
through an `any` value). Give the value a real type as soon as you know
it.

A `Map<any, V>` or `Set<any>` takes integers, floats, strings and booleans as keys: `1` and `1.0`
are two keys, `-0.0` is the key `0.0`, every NaN is one key, and a `u64` is the same key as the
`integer` of its value. Other values (`null`, objects, arrays, maps, enum values, functions) are
not keys: giving one to `set`, `add`, `get`, `has`, `delete` or `m[k]` stops the program (a panic,
which `try` catches) with "null cannot be a key", "an array cannot be a key", "a map cannot be a
key" or "an object cannot be a key".

`==` on two `any`s means what it means on the types written out: numbers by value (`1` equals
`1.0`), arrays, maps, sets, tuples, `value class` objects and enum values by their contents, nested
(the parts by kind too, so `[1.0]` is not `[1]`), an object of a class with `operator ==` by that
operator (a generic class's operator is not used: identity), any other object by identity. `includes` and `indexOf` on an `any[]` compare the same way,
on every target ([comparisons](booleans-and-conditions.md#comparisons)).

```aevium
const a: any = [[1], [2, 3]]
const b: any = [[1], [2, 3]]
const xs: any[] = ["x", (1, "a")]
print(a == b, xs.indexOf((1, "a")))
```

```text
true 1
```

Calling a method the value in an `any` does not have, or reading a field of a value that has
none, stops the program on every target (a panic, which `try` catches): "cannot call `push` on a
string", "cannot read `name` of a map" (a map's entries are read with `get`), "`Point` has no
method `area`". A method or getter that the object's class has runs, with its arguments checked
as a conversion checks them.

A function held in an `any` can be called. Each argument is converted to the type of the
function's parameter, as a conversion out of an `any` does. A missing argument is `null` (a
default value is not used), and arguments past the last parameter are left out. A function
without a result, or a value that is not a function, gives nothing: an `any` that prints as
nothing and is not `null`. A function given to `map`, `filter`, `forEach`, `find`, `some`,
`every`, `reduce` or `sort` of an array in an `any` is called the same way, whatever its number
of parameters (`xs.map(add3)` with `add3(a, b, c: integer)` stops with "expected an integer,
found null"). (arm64 compiles such a call with up to two arguments, thumb and riscv not yet:
see [targets](targets.md).)

```aevium
function twice(n: integer): integer => n * 2
const f: any = twice
print(f(4))
try {
    print(f("four"))
} catch (e) {
    print(e.message)
}
```

```text
8
expected an integer, found a string
```

A `for` loop over an `any` walks an array's items or a string's characters; any other value
stops the program ("cannot loop over a map"): go through a map in an `any` with `keys()` or
`values()`. An operator the value does not support (`"text" + 5` through `any` values) stops the
program too ("expected a number, found a string"). A value-class value read out of an `any` is
a copy, as everywhere else.

## `void`: no value

`void` is the "type" of nothing. A function without a result type gives `void`, and so do methods
like `push` and `sort`. A `void` result cannot be printed, stored or used:

```aevium fails
const xs = [3, 1, 2]
print(xs.sort())
```

```text
error[E0302]: cannot print a `void` value
  --> main.av:2:7
   |
 2 | print(xs.sort())
   |       ^^^^^^^^^ this expression produces no value
```

In a function type, `void` says the function gives nothing back: `(string) => void`.

## Unions and literal types

`A || B` holds an `A` or a `B`: `string || number`, `Circle || Square`,
`integer || string || null`. A value of each part goes into it. To use the value as one of its
parts, find out which part it is: with [`is`](type-tests.md) (in the `else` branch, and after an
`if` that returns, the other parts are left) or with a `switch` that has a type case
(`case n: integer:`) for each part. `==` and `print` see the value inside.

```aevium
function size(v: integer || string || null): integer {
    if (v == null) { return -1 }
    if (v is string) { return v.length }
    return v * 10                       // only `integer` is left here
}

function describe(v: integer || string || boolean): string {
    switch (v) {
        case n: integer: return `whole number ${n}`
        case s: string: return `text of length ${s.length}`
        case b: boolean: return `the boolean ${b}`
    }
}

const id: integer || string = 3
print(size("four"), size(7), size(null), id, id == 3)
print(describe(3), describe("hi"), describe(false))
```

```text
4 70 -1 3 true
whole number 3 text of length 2 the boolean false
```

A literal is a type of its own: `"up"`, `3`, `-1`, `true`. A union of them lists the values a
place may hold. It is stored as its base type: a `Dir` below is a `string`, goes wherever a
`string` is wanted and has the methods of a `string`. Literals and other parts mix:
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

function width(w: "auto" || integer): integer {
    switch (w) {
        case "auto": return 100
        case n: integer: return n
    }
}

const d: Dir = "up"
print(turn(d), turn(turn(d)).toUpperCase(), width("auto"), width(30))
```

```text
right DOWN 100 30
```

The rules:

- **Parts** are types `is` can test while the program runs: `integer`, `number`, `boolean`,
  `string`, classes, enums, literals, and `null`. Arrays, functions, interfaces, maps, sized
  numbers and type parameters cannot be parts, nor `integer` together with `number` (JavaScript
  cannot tell `2.0` from `2`): error E0118.
- **A `switch` without `default`** on a union or a literal type names every part, or error E0322
  lists the missing ones. A case that can never match (`case "sideways":` on a `Dir`) is error
  E0378.
- **Into and out of a union:** a value of a part, or of a smaller union, goes in. A union never
  goes into one of its parts (`const n: integer = id` is an error until `id` is known to be an
  `integer`), and arithmetic on it is an error (E0304) for the same reason. A union of literals of
  one type goes where that type is wanted.
- **Only a literal written there** becomes a literal type: `const d: Dir = "up"` works,
  `const d: Dir = text` (a `string` variable) is an error, whatever the text is.
- **`is` and `as`** take a union without literal parts: `v is Shape` tests each part, and
  `v as Shape` gives a `Shape` from an `any` ([type tests](type-tests.md#unions)).
- **`T || Error`:** a last part that is an error class makes a result or an error
  ([errors](errors.md)): `integer || string || Error` is a result whose value is
  `integer || string`.
- **Stored** as an [`any`](#any-a-value-of-any-type) on every target, except a union of literals
  of one type, which is that type.

## Types made from other types

As in TypeScript, a type can be made from the fields of a class. The compiler works these out
while it compiles: the running program has only ordinary types.

| Written | Is |
|---|---|
| `keyof P` | the names of P's fields as literal types: `"x" \|\| "y"` (one field: that literal) |
| `P["x"]` | the type of P's field `x` |
| `T[number]` | the element type of the array type `T`: `string[][number]` is `string` |
| `NonNullable<T>` | `T` without `\|\| null` |
| `Partial<P>` | a class with P's fields, each optional (`x?: T`, so `T \|\| null`, default `null`) |
| `Pick<P, K>` | a class with only the fields named in `K` (`"x" \|\| "y"`, or `keyof Q`) |
| `Omit<P, K>` | a class with P's fields except those named in `K` |
| `Record<K, V>` | a class with a field of type `V` for each name in `K` (`"red" \|\| "blue"`) |
| `Readonly<P>` | P itself; its fields cannot be assigned through this place (E0382) |

```aevium
class Point {
    declare {
        x: number
        y: number
        label: string = "p"
    }
}

type Key = keyof Point
function axis(k: Key): string => `axis ${k}`

function apply(p: Point, change: Partial<Point>) {
    p.x = change.x ?? p.x
    p.y = change.y ?? p.y
}

function show(p: Readonly<Point>): string => `${p.label}(${p.x}, ${p.y})`

const p = Point { x: 0.0, y: 0.0 }
apply(p, { y: 2.5 })
const small: Pick<Point, "x" || "y"> = { x: 1.0, y: 2.0 }
const rest: Omit<Point, "label"> = { x: 3.0, y: 4.0 }
const votes: Record<"yes" || "no", integer> = { yes: 3, no: 1 }
const x: Point["x"] = small.x + rest.y
const names: string[] = ["a", "b"]
const first: (string[])[number] = names[0]
print(axis("y"), show(p), x, votes.yes - votes.no, first)
```

```text
axis y p(0.0, 2.5) 5.0 2 a
```

- `Partial`, `Pick`, `Omit` and `Record` make a data class (shown with its written name in
  messages). Its fields keep their types, defaults and `readonly` (Partial: every field becomes
  `x?: T`). A value of `P` is not a `Partial<P>`: write the fields, or `{ ...p }`.
- `private` fields are not part of `keyof P` and of the classes made from P.
- `Record<K, V>` needs names known while compiling; for keys that come while the program runs,
  use `Map<string, V>` (E0478 says so).
- `Readonly<P>` is the same object: a `Readonly<P>` parameter takes any `P`, and the object may
  still change through another name. Assigning a field through the `Readonly` place is E0382, as
  for a [`readonly` field](classes.md); a `const q = p` without a type keeps the mark. A
  `readonly` field is never assigned after the object is made; `Readonly<P>` is a promise of one
  place only.
- `keyof T`, `T["x"]`, `T[number]` and `NonNullable<T>` also work on a type parameter of a
  generic function that is [copied for each type](compile-time.md#code-from-a-types-fields-fieldsof-and-comptime-for);
  `Partial<T>`, `Pick<T, ...>`, `Omit<T, ...>` of a type parameter are error E0478 (the class is
  made before the program is checked).

## What the type system cannot express yet

Aevium has no ... yet:

- **unions of arrays, functions, interfaces or sized numbers** (`integer[] || string`): error
  E0118. Use an [enum](enums.md) with data, or `any`.
- **`T?` as a short form of `T || null`** (it gives a confusing error today; write `T || null`).

## Common mistakes

**Two kinds of value in one `if`.** When an `if` gives a value, both branches must give the same
type:

```aevium fails
const n = 3
const label = if (n > 2) { n } else { "small" }
```

```text
error[E0307]: `if` and `else` have different types
  --> main.av:2:37
   |
 2 | const label = if (n > 2) { n } else { "small" }
   |                                     ^^^^^^^^^^^ this is a `string`
   |                            - this is an `integer`
   |
   = note: when a value is used, every branch must produce the same type
```

Convert one side: `string(n)`.

**Using a union as one of its parts.**

```aevium fails
function double(id: integer || string): integer {
    return id * 2
}
print(double(4))
```

```text
error[E0304]: cannot use `*` on an `integer || string`
  --> main.av:2:12
   |
 2 |     return id * 2
   |            ^^ this may be one of several kinds of values
   |
   = help: find out which one it is first: `if (x is integer) { ... }` or a `switch` with `case n: integer:`
```

Find out which part it is first: `if (id is integer) { return id * 2 }`.

See also: [numbers](numbers.md), [null](null.md), [type tests](type-tests.md),
[generics](generics.md), [interfaces](interfaces.md).
