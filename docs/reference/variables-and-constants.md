# Variables and constants

> **In short.** A *variable* is a name for a value. `const name = value` makes one that can never
> be given another value; `let name = value` makes one that can. Every variable needs a value
> when it is made, and keeps the same [type](types.md) for its whole life. A variable exists from
> its line to the end of the `{ ... }` block it was made in. `const` stops *reassigning*; it does
> not freeze an array or object the name refers to.

**On this page**

- [`const` and `let`](#const-and-let)
- [Writing the type](#writing-the-type)
- [Changing a variable: assignment](#changing-a-variable-assignment)
- [Short forms: `+=`, `++` and friends](#short-forms---and-friends)
- [Names](#names)
- [Where a variable can be used (scope)](#where-a-variable-can-be-used-scope)
- [Variables at the top of a file](#variables-at-the-top-of-a-file)
- [`const` does not freeze what it refers to](#const-does-not-freeze-what-it-refers-to)
- [Several variables at once](#several-variables-at-once)
- [Taking values apart (destructuring)](#taking-values-apart-destructuring)
- [Static typing](#static-typing)
- [What Aevium does not have](#what-aevium-does-not-have)
- [Common mistakes](#common-mistakes)

## `const` and `let`

```aevium
const limit = 10        // can never be given another value
let total = 0           // can
total = total + limit
total += 5
print(limit, total)
```

```text
10 15
```

Use `const` unless the value has to change: a reader then knows it stays the same, and an
accidental change is caught before the program runs.

```aevium fails name=steps.av
const steps = 100
steps = 200
```

```text
error[E0320]: cannot assign to `steps` because it is a constant
  --> steps.av:2:1
   |
 1 | const steps = 100
   |       ----- `steps` is declared as a constant here
 2 | steps = 200
   | ^^^^^ cannot change a `const`
   |
   = help: use `let` instead of `const` to allow changes: `let steps = ...`
```

**A `let` with a type may be declared without a value** and set later, as in TypeScript. The
compiler checks that it is set on every path before it is read (in each `case` of a `switch`, in
both branches of an `if`); a `const` always needs its value at once:

```aevium fails
let x: integer
if (Math.random() > 0.5) {
    x = 5
}
print(x)
```

```text
error[E0333]: `x` is read before it is set
  --> main.av:5:7
   |
 1 | let x: integer
   | -------------- declared here without a value
...
 5 | print(x)
   |       ^ on some path to here, `x` has no value yet
   |
   = help: set `x` on every path before this (in each `case` of a `switch`, in both branches of an `if`), or give it a value where it is declared
```

When there is no sensible first value, declare the variable with its type and set it on every
path, or allow `null`: `let found: string || null = null` (see [null](null.md)). A value can also
come from an `if` or a
block, which are expressions in Aevium:

```aevium
const n = 7
const kind = if (n % 2 == 0) { "even" } else { "odd" }
const area = {
    const w = 3
    const h = 4
    w * h            // the last line is the block's value
}
print(kind, area)
```

```text
odd 12
```

## Writing the type

After the name, a colon and a type say what the variable holds. Usually the type is worked out
from the value and need not be written ([how types are worked out](types.md#how-types-are-worked-out)).
Write it when:

- the value does not say enough: an empty array (`const xs: string[] = []`), an empty map or
  set, `null`;
- you want a different type than the value would give: `let price: number = 10` makes `price`
  a `number` (the `10` becomes `10.0`); `const b: u8 = 200` makes an 8-bit number;
- the file uses [static typing](#static-typing), which asks for every type to be written.

```aevium
const name: string = "Ada"
let price: number = 10
const small: u8 = 200
let maybe: string || null = null
let anything: any = 3
anything = "now text"            // an `any` can take any value
print(name, price, small, maybe, anything)
```

```text
Ada 10.0 200 null now text
```

## Changing a variable: assignment

`name = value` gives a `let` variable a new value. The new value must have the variable's type,
which was fixed when the variable was made:

```aevium fails name=price.av
let price = 10
price = 12.5
```

```text
error[E0301]: mismatched types
  --> price.av:2:9
   |
 2 | price = 12.5
   |         ^^^^ expected `integer`, found `number`
   |
   = help: convert it with `integer(...)` (truncates) or `integer(Math.round(...))`
```

Start with `10.0` (or write `let price: number = 10`) when the value can have a fraction.

Besides variables, you can assign to an item of an array (`xs[0] = 5`, see
[arrays](arrays.md#reading-and-changing-items)) and to a field of an object (`p.x = 5`, see
[objects](objects-and-define.md)). Nothing else can be assigned to (error E0321).

An assignment is a statement, not a value: `if (x = 5)` and `a = b = 2` are errors.

## Short forms: `+=`, `++` and friends

| Write | Means |
|---|---|
| `x += y` | `x = x + y` (also joins strings) |
| `x -= y` | `x = x - y` |
| `x *= y` | `x = x * y` |
| `x /= y` | `x = x / y` |
| `x %= y` | `x = x % y` |
| `x &= y`, `x \|= y`, `x ^= y` | the same with the bit operators |
| `x <<= y`, `x >>= y`, `x >>>= y` | the same with the shift operators |
| `x ??= y`, `x \|\|= y`, `x &&= y`, `x **= y` | `x = x ?? y` and so on (`??=` sets `x` only when it is `null`; `y` is computed only then, as in `??`) |
| `x++` | `x += 1` |
| `x--` | `x -= 1` |

```aevium
let n = 10
n += 5
n -= 3
n *= 2
n /= 4
n %= 4
print(n)
let count = 0
count++
count++
count--
print(count)
let s = "ab"
s += "cd"
print(s)
```

```text
2
1
abcd
```

- `x++` and `x--` are statements of their own. They have no value: `let b = a++` is an error,
  and there is no `++x` form.
- In `x += f()`, `f()` runs first, and `x` is read after it.
- In a file with exact division (see [numbers](numbers.md#division)), `x /= y` on a whole-number
  variable is error E0391, because the result would not be whole.
- The short forms work on fields and array items too: `p.score += 1`, `xs[i] *= 2`.

## Names

- A name is made of letters, digits and underscores (`_`) and does not start with a digit:
  `total`, `firstName`, `player2`, `_unused`. Letters from other alphabets are allowed
  (`café`, `größe`); a name that mixes alphabets, such as Latin and Cyrillic, compiles with warning W0021, because
  their letters can look the same.
- Capitals matter: `Total` and `total` are two names.
- Keywords (`const`, `let`, `if`, `for`, `class`, ...) cannot be names; the full list is in the
  [index](README.md#keywords).
- The naming style (language 0.7): `camelCase` for functions, methods, variables, fields and
  modules (`firstName`, `readFile`), `PascalCase` for classes and types, `UPPER_SNAKE_CASE` for
  constants (`MAX_SIZE`, enum members). Names that copy a browser API keep its spelling
  (`innerHTML`). A snake_case declaration compiles with warning W0018, which says the name to write.

```aevium fails
const if = 3
```

```text
error[E0103]: expected a variable name, found keyword `if`
  --> main.av:1:7
   |
 1 | const if = 3
   |       ^^ this is a reserved keyword
   |
   = help: pick another name, such as `if_`
```

## Where a variable can be used (scope)

A variable can be used from the line where it is made to the end of the block (`{ ... }`) that
contains it. A variable made inside an `if`, a loop or a function body does not exist outside it.

```aevium fails
for (let i = 0; i < 2; i++) {
    const square = i * i
    print(square)
}
print(square)
```

```text
error[E0201]: cannot find `square` in this scope
  --> main.av:5:7
   |
 5 | print(square)
   |       ^^^^^^ not found in this scope
```

To keep a value after the block, make the variable before it: `let last = 0`, then assign
inside.

A variable inside a block may have the same name as one outside. Inside the block, the name then
means the inner one (it *shadows* the outer one); after the block, the outer one is back:

```aevium
const x = 1
if (true) {
    const x = 2
    print(x)
}
print(x)
```

```text
2
1
```

Making a second variable with the same name **in the same block** is an error (since language
0.4): it is almost always a mistake, an assignment written as a declaration. The top level of a
file counts as one block. A function's parameters count as a block of their own, so the body may
declare a name that a parameter has (`const n = clamp(n)` reads the parameter on the right).

```aevium fails
let total = 1
let total = 2
```

```text
error[E0323]: `total` is declared twice in the same block
  --> main.av:2:5
   |
 1 | let total = 1
   |     ----- first declared here
 2 | let total = 2
   |     ^^^^^ declared again here
   |
   = note: a second `let` / `const` of the same name in one block is almost always a mistake (since language 0.4 it is an error); an inner block may still declare a name of an outer one
   = help: to change the value, assign to it: `total = ...` (declared with `let`); otherwise choose another name
```

A project written for an older language version (`language = "0.3"` or older) still accepts it
until `av fix`, which lists each place.

## Variables at the top of a file

Variables made outside any function belong to the file. Functions of the file can read them and,
for a `let`, change them:

```aevium
let count = 0
const STEP = 5

function bump() {
    count += STEP
}

bump()
bump()
print(count)
```

```text
10
```

- A function may use a top-level variable that is made further down the file, as long as the
  function is *called* after that line has run.
  A `const` with a plain value (a number, string or boolean) is there before any line runs, so a function can always
  read it (since `av` 0.11.3; before, it was empty or zero until its line).
- Top-level code itself runs from top to bottom, so it cannot use a variable before its line
  (`print(y)` above `const y = 3` is error E0201).
- A top-level `const` with a plain value (a number, string or boolean) can be used as a pattern in
  [`switch`](pattern-matching.md#constants): `case KEY_ENTER:` compares with its value.
- Top-level names are private to their file unless marked `export`
  ([modules](modules-and-imports.md)).

## `const` does not freeze what it refers to

Arrays, maps, sets and objects are *references*: a variable holds a way to find them, not the
thing itself. `const` fixes which thing the name refers to, but the thing can still change:

```aevium
const list = [1, 2]
list.push(3)                  // fine: the same array, changed
print(list)

class Counter {
    declare {
        n: integer
    }
}
const c = Counter { n: 0 }
c.n += 1                      // fine: the same object, changed
print(c.n)
```

```text
[1, 2, 3]
1
```

What `const` forbids is `list = [9]` or `c = Counter { n: 5 }`. Aevium has no read-only arrays.
A field can be [`readonly`](classes.md#readonly-fields).

## Several variables at once

One `let` or `const` makes one variable from one value; `let a = 1, b = 2` is an error (except in
the start of a [counting `for`](control-flow.md#counting-for)). Put them on separate lines, or on
one line separated by `;`. To make several variables from the parts of one value, take it apart
(next section).

## Taking values apart (destructuring)

A pattern after `const` or `let` takes a value apart and makes one variable per part:

| Pattern | Takes apart | Each variable gets |
|---|---|---|
| `(a, b)` | a [tuple](tuples.md) | its parts in order |
| `[a, b]` | an array | its first items (`xs[0]`, `xs[1]`) |
| `[first, ...rest]` | an array | the first item, and a new array of the others (`xs.slice(1)`) |
| `{ x, y }` | an object | the fields of those names |
| `{ x: px }` | an object | the field `x`, in a variable named `px` |
| `{ x, ...rest }` | an object | the field `x`, and a `Map<string, any>` of the other fields |

`_` skips a part. Patterns can be inside each other, and the whole can have a type:
`const [a, b]: integer[] = ...`.

```aevium
class Point {
    declare {
        x: integer
        y: integer
    }
}
const (q, r) = (17 / 5, 17 % 5)
const [first, second, ...others] = [10, 20, 30, 40]
const { x, y: height } = Point { x: 3, y: 4 }
const [_, (word, count)] = [("a", 1), ("b", 2)]
print(q, r, first, second, others, x, height, word, count)
let [lo, hi] = [1, 9]
lo = 2
print(lo, hi)
```

```text
3 2 10 20 [30, 40] 3 4 b 2
2 9
```

- With `let`, every variable can be changed; with `const`, none.
- An array with fewer items than the pattern names stops the program, exactly like `xs[i]` with
  a missing position (`index out of bounds`), unless the name has a default: `[a, b = 0]` gives
  `b` the value `0` when there is no second item. `...rest` takes what is left, maybe nothing
  (`[]`).
- In an object pattern, `{ phone = "none" }` gives `phone` that value when the field is `null`.
  A default is worked out only when it is used.
- In an object pattern, `...rest` (last; language 0.6) is a `Map<string, any>` of the other
  fields: `const { name, ...rest } = person` gives `rest["age"]`, `rest.keys()`. A field that is
  `private` or `protected` is not part of it, and the value must be an object of a `class`
  (error E0963 otherwise). Every kind of field goes in, on every target (also
  `null`, objects, arrays, maps and enums), except a field of a `value class` type, which an
  `any` cannot hold (error E0442).

```aevium
class Person { declare { name: string, age: integer, city: string } }
const { name, ...rest } = Person { name: "Ada", age: 36, city: "London" }
print(name, rest, rest["age"])
```

```text
Ada Map { "age" => 36, "city" => "London" } 36
```

```aevium
class Contact {
    declare {
        name: string
        phone: string || null
    }
}
const [a, b = 10, c = 20] = [1, 2]
const { name, phone = "none" } = Contact { name: "Ada", phone: null }
print(a, b, c, name, phone)
```

```text
1 2 20 Ada none
```
- The same patterns work for function parameters (`function f({ x, y }: Point)`, see
  [functions](functions.md#taking-parameters-apart)) and in `for` loops
  (`for (const [k, v] of rows)`, see [control flow](control-flow.md#for--of)).

**Setting several variables at once.** A tuple or an array of variables (or fields, or array
items) on the left of `=` sets each from the matching part on the right. Everything on the right
is computed first, so this swaps:

```aevium
let a = 1
let b = 2
(a, b) = (b, a)
const xs = [1, 2, 3]
[xs[0], xs[2]] = [xs[2], xs[0]]
print(a, b, xs)
```

```text
2 1 [3, 2, 1]
```

Only `=` works this way; `(a, b) += (1, 1)` is error E0321.

## Static typing

A project can ask for every variable to have its type written: `typing = "static"` in
`control/config.avc`, or the line `"use static"` at the top of a file (see
[projects and settings](projects-and-settings.md)). Then `const n = 5` is an error:

```aevium fails
"use static"
const n = 5
```

```text
error[E0390]: static typing: `n` needs its type written
  --> main.av:2:7
   |
 2 | const n = 5
   |       ^ no type here
   |
   = note: this file uses static typing (`typing = "static"` in control/config.avc, or a `"use static"` line); with dynamic typing the compiler works the type out
   = help: write the type after the name: `const n: integer = ...`
   = help: `av fix --static` writes every type that is missing
```

With static typing, everything that makes a variable needs its type written (since language
0.4): the parameters of `=>` functions, the variables of `for` loops, and each part of a pattern.

| Where | Written with its type |
|---|---|
| a variable | `const n: integer = 5` |
| a `=>` parameter | `xs.map((x: integer) => x * 2)` |
| a loop variable | `for (const x: integer of xs)` |
| the parts of a tuple / array | `const (a: integer, b: string) = pair`, `const [x: integer, y: integer] = xs` |
| a pattern as a whole | `const (a, b): (integer, string) = pair`, `const [x, y]: integer[] = xs` |
| an object pattern | the whole: `const { x, y }: Point = p` (inside the braces, `x: px` names the variable; `y = 0` and `...rest` take their types from the whole too) |
| a loop over parts | `for (const (k: string, v: integer) of pairs)` |
| a pattern parameter | `((a: integer, b: integer)) => a + b`, or `((a, b): (integer, integer)) => a + b` |

```aevium
"use static"
const xs: integer[] = [1, 2, 3]
const pair: (integer, string) = (7, "seven")
const (n: integer, word: string) = pair
for (const x: integer of xs) {
    print(x * n)
}
for (let y: number of xs) {
    y += 0.5
    print(y)
}
print(word, xs.map((x: integer) => x + 1))
```

```text
7
14
21
1.5
2.5
3.5
seven [2, 3, 4]
```

[`av fix --static`](tools.md#av-fix---static) writes these types into existing code: the ones the
compiler has worked out.

The type of a loop variable may also be wider than the items: `for (const y: number of xs)` takes
each whole number as a `number`. The names of a `case` pattern and the variable of a
`catch (e: Type)` need no type: they take theirs from the case. Either way, every type is known
and checked before the program runs: "dynamic" only means the compiler works types out for you.
(A project written for language 0.3 or older keeps the older rule, where loop variables and
pattern parts needed no type, until `av fix`, which lists each place.)

## What Aevium does not have

- `var` (from JavaScript): use `let` or `const` (error E0112 says so).
- A variable without a value or a type (a typed `let` may get its value later, see
  [`const` and `let`](#const-and-let)).
- Several variables with their own values in one statement (`let a = 1, b = 2`), and chained
  assignment `a = b = 0`.
- Read-only exports: a file can export a `let` as well as a `const`, and a file that imports the
  `let` can assign to it, changing it for every file ([modules](modules-and-imports.md)).
  Export functions that change it instead, to keep track of who changes what.

## Common mistakes

**Using `var`.**

```aevium fails
var x = 5
```

```text
error[E0112]: Aevium uses `let` and `const`, not `var`
  --> main.av:1:1
   |
 1 | var x = 5
   | ^^^ replace `var`
   |
   = help: use `let` for a variable that changes, or `const` for one that doesn't
```

**Two variables in one statement.**

```aevium fails
let a = 1, b = 2
```

```text
error[E0101]: expected the end of the statement, found `,`
  --> main.av:1:10
   |
 1 | let a = 1, b = 2
   |          ^ expected a newline or `;` before this
   |
   = help: put each statement on its own line, or separate them with `;`
```

**Using `++` as a value.**

```aevium fails
let a = 1
let b = a++
```

```text
error[E0101]: expected the end of the statement, found `++`
  --> main.av:2:10
   |
 2 | let b = a++
   |          ^^ expected a newline or `;` before this
   |
   = help: put each statement on its own line, or separate them with `;`
```

Write `a++` on its own line, then `let b = a`.

See also: [types](types.md), [numbers](numbers.md), [null](null.md), [tuples](tuples.md),
[control flow](control-flow.md).
