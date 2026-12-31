# Pattern matching: `switch`

> **In short.** `switch (value) { case pattern: ... }` tries the cases from top to bottom and
> runs the first one that fits, until `break` (as in JavaScript and TypeScript). Patterns can be
> literal values (`0`, `"yes"`, `true`, `null`), ranges (`1..=9`), names that catch anything
> (`x`), enum variants (`case Shape.Circle(r):`), types (`case n: integer:`), tuples, arrays and
> fields. A case can add a condition with `if`. Several values share a case by stacking the cases
> (`case 1: case 2:`). `default:` runs when no case does. A `switch` is a statement: to get a
> value, `return` it from each case or set a variable in each case. (Language 0.7; before it this
> was the expression `match`, which `av fix` rewrites.)

**On this page**

- [The form of `switch`](#the-form-of-switch)
- [All pattern forms](#all-pattern-forms)
- [Literal values](#literal-values)
- [Ranges](#ranges)
- [Several values](#several-values)
- [Names and `_`](#names-and-_)
- [Constants](#constants)
- [Guards: `if`](#guards-if)
- [`null`](#null)
- [Enum variants](#enum-variants)
- [Nested patterns](#nested-patterns)
- [Tuples, arrays and fields](#tuples-arrays-and-fields)
- [Type patterns](#type-patterns)
- [Every case must be handled](#every-case-must-be-handled)
- [What patterns cannot do yet](#what-patterns-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## The form of `switch`

```aevium
function describe(n: integer): string {
    switch (n) {
        case 0: return "zero"
        case 1: case 2: case 3: return "small"
        case 4..10: return "medium"
        case x if x < 0: return "negative"
        default: return "large"
    }
}

print(describe(0), describe(2), describe(7), describe(-5), describe(50))
```

```text
zero small medium negative large
```

- After `switch` comes the value in parentheses, then the cases in braces: `case pattern:` (or
  `default:`) followed by the statements of the case.
- A case ends with `break` (or `return`, `continue`, `throw`). Without one it runs on into the
  next case, as in JavaScript, with a warning (W0015). The `break` of the last case can be left
  out. Each case has its own scope.
- Cases written one after the other with nothing between them share their statements:
  `case 1: case 2: case 3:` (there is no `|` in a `case`).
- `default:` runs only when no case matches, wherever it stands.
- A `switch` gives no value: `return` from each case, or declare `let s: string` before it and set
  `s` in each case (the compiler checks that every path sets it, E0333).

```aevium
const code = 404
switch (code) {
    case 200:
        print("ok")
        break
    case 404:
        print("not found")
        print("check the address")
        break
    default:
}
```

```text
not found
check the address
```

## All pattern forms

| Pattern | Matches | Works on |
|---|---|---|
| `42`, `-1` | that whole number | `integer`, sized whole numbers except `u64` |
| `"yes"` | that text | `string` |
| `true`, `false` | that boolean | `boolean` |
| `null` | `null` | `T \|\| null`, `any` |
| `1..10`, `1..=9` | whole numbers in the range | whole numbers |
| `case 1: case 2:` | either value (cases one after the other) | anything (no names inside) |
| `x` | anything, naming it `x` | anything |
| `_` | anything | anything |
| `KEY_ENTER` (a top-level constant) | the constant's value | its type |
| `Shape.Circle(r)` | that variant, naming its values | enums |
| `Shape.Circle(1.0)`-style nested patterns | variants whose values match further patterns | enums |
| `n: integer`, `c: Circle`, `_: Circle` | values of that type | `any`, class hierarchies, enums, unions |
| `(0, y)` | tuples whose parts match the patterns inside | tuples |
| `[first, 0]`, `[first, ...rest]`, `[]` | arrays of that length (or at least it, with `...`) whose items match | arrays |
| `Point { x: 0, y }` | objects of that type whose fields match | classes and `class` types |
| any pattern + `if condition` | the pattern, when the condition is true | anything |

Numbers with a fraction (`case 1.5:`) cannot be patterns yet.

## Literal values

A whole number, a string or a boolean matches values equal to it. A string pattern must match the
whole text exactly (capitals matter).

```aevium
function answer(s: string): string {
    switch (s.toLowerCase()) {
        case "yes": case "y": return "agreed"
        case "no": case "n": return "refused"
        default: return "unclear"
    }
}
function sign(b: boolean): string {
    switch (b) {
        case true: return "+"
        case false: return "-"
    }
}
print(answer("Yes"), answer("n"), answer("maybe"), sign(false))
```

```text
agreed refused unclear -
```

<a id="ranges"></a>

## Ranges

`a..b` matches whole numbers from `a` up to `b - 1`; `a..=b` includes `b`
([ranges](ranges.md)). Ranges work on `integer` and the sized whole numbers (not `u64`).

```aevium
function grade(score: integer): string {
    switch (score) {
        case 90..=100: return "A"
        case 75..90: return "B"
        case 50..75: return "C"
        case 0..50: return "F"
        default: return "invalid"
    }
}
print(grade(95), grade(90), grade(89), grade(12), grade(101))
```

```text
A A B F invalid
```

## Several values

`case 1: case 2: case 3:` (cases written one after the other, with nothing between them) runs the
same statements for each value. `|` does not join values in a `case` (error E0133).

## Names and `_`

A plain name matches anything and makes a new variable holding the value, for use in the case's
condition and statements (`case x if x < 0:`). `default:` is the case for everything else.
A `case` after an unconditional catch-all (a plain name) can never run (warning W0001).

## Constants

A name that is a constant declared at the top of the file (or imported) with a number, string or
boolean value does **not** make a new variable: the case compares with the constant's value.

```aevium
const KEY_ENTER = 13
const KEY_ESCAPE = 27

function keyName(key: integer): string {
    switch (key) {
        case KEY_ENTER: return "enter"
        case KEY_ESCAPE: return "escape"
        case other: return `key ${other}`
    }
}

print(keyName(13), keyName(27), keyName(65))
```

```text
enter escape key 65
```

A local variable or a parameter with the same name hides the constant; then the name is a new
variable again. A plain `case` name that is already a variable, a parameter or a constant
declared inside a function takes the value too, with warning W0006 (see
[Common mistakes](#common-mistakes)).

## Guards: `if`

`case pattern if condition:` matches only when the pattern fits **and** the condition is true.
The condition can use the names the pattern made. A case with a guard does not count as handling
its pattern for the "every case" check, so a `switch` with guards usually ends with `default:`.

```aevium
function classify(n: integer): string {
    switch (n) {
        case 0: return "zero"
        case x if x % 2 == 0: return "even"
        default: return "odd"
    }
}
print(classify(0), classify(4), classify(7))
```

```text
zero even odd
```

## `null`

On a `T || null` value, the pattern `null` handles the empty case. A name case after it still has
the type `T || null` (a known limitation), so match the non-null values with literal patterns, or
use `if (x != null)` / `??` instead ([null](null.md)).

```aevium
function show(name: string || null): string {
    switch (name) {
        case null: return "(nobody)"
        case "": return "(empty)"
        default: return "someone"
    }
}
print(show(null), show(""), show("Ada"))
```

```text
(nobody) (empty) someone
```


<a id="enum-variants"></a>

## Enum variants

`Enum.Variant` matches that variant; `Enum.Variant(a, b)` also names the values it carries, in
order (all of them: use `_` for the ones you do not need; the wrong count is error E0366).
To pick only some of them, use [their names](#values-by-name).
`case Enum.A: case Enum.B:` (stacked) handles two variants with the same statements.
To ask about one variant only, `c is Command.Quit` is a `boolean`, and
`if (c is Command.Move(dx, dy)) { ... }` names the values for the block
([one variant of an enum](type-tests.md#one-variant-of-an-enum)).

```aevium
enum Command {
    Move(dx: integer, dy: integer),
    Say(text: string),
    Quit,
    Wait,
}

function run(c: Command): string {
    switch (c) {
        case Command.Move(0, 0): return "stay"
        case Command.Move(dx, _) if dx < 0: return "go left"
        case Command.Move(dx, dy): return `move by ${dx}, ${dy}`
        case Command.Say(t): return `say "${t}"`
        case Command.Quit: case Command.Wait: return "stop"
    }
}

print(run(Command.Move(0, 0)), run(Command.Move(-1, 3)), run(Command.Move(2, 5)))
print(run(Command.Say("hi")), run(Command.Quit))
```

```text
stay go left move by 2, 5
say "hi" stop
```

### Values by name

`Enum.Variant(name: pattern)` picks a value by the name the `enum` gives it (since `av` 0.11.0). The values that are
not named are left out, and the order does not matter:

```aevium
enum Shape {
    Circle(x: integer, y: integer, radius: integer, color: string)
    Dot
}

function tell(s: Shape): string {
    switch (s) {
        case Shape.Circle(color: "red", radius: r): return `a red circle of ${r}`
        case Shape.Circle(radius: r): return `a circle of ${r}`
        case Shape.Dot: return "a dot"
    }
}
print(tell(Shape.Circle(1, 2, 5, "red")), tell(Shape.Circle(1, 2, 9, "blue")), tell(Shape.Dot))

const s = Shape.Circle(1, 2, 5, "red")
if (s is Shape.Circle(color: c)) { print(c) }
```

```text
a red circle of 5 a circle of 9 a dot
red
```

Prefer names for a variant with several values: with `Shape.Circle(_, _, r, _)` a reader has to count, and `r` in the
wrong place can go unnoticed. A name the variant does not have, a name written twice, and names mixed with places are
error E0465.

## Nested patterns

Wherever a name can stand in a variant pattern, another pattern can stand instead: a literal, a
range or another variant.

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

```text
zero plus something the number 5
```

A case with a nested pattern counts like a case with a guard: add a `default:` case (or cases
with plain names) after it.

## Tuples, arrays and fields

A pattern can take a value apart by its shape, and test each part with a pattern of its own:

- `(p1, p2, ...)` matches a [tuple](tuples.md) whose parts match `p1`, `p2`, ...;
- `[p1, p2]` matches an array of exactly that many items that match; `[p1, ...rest]` an array of
  at least that many, with `rest` (a new array) holding the others (`..._` names nothing); `[]`
  matches the empty array;
- `Type { field: pattern, other }` matches an object of that type whose fields match (`other`
  alone is short for `other: other`, a name for that field); fields that are not written can be
  anything.

Inside them can stand every other pattern: names, `_`, literals, ranges, enum variants, and more
tuples, arrays and fields. A guard can use all the names they make.

```aevium
class Point {
    declare {
        x: integer
        y: integer
    }
}
function whereIs(p: (integer, integer)): string {
    switch (p) {
        case (0, 0): return "origin"
        case (0, y): return `on the y axis at ${y}`
        case (x, y) if x == y: return "on the diagonal"
        case (1..=9, _): return "near"
        default: return "far"
    }
}
function describe(xs: string[]): string {
    switch (xs) {
        case []: return "nothing"
        case [one]: return one
        case [first, ...rest]: return `${first} and ${rest.length} more`
        default: return "?"
    }
}
function quadrant(p: Point): string {
    switch (p) {
        case Point { x: 0, y: 0 }: return "center"
        case Point { x, y } if x > 0 && y > 0: return "upper right"
        case Point { x, y }: return `elsewhere (${x}, ${y})`
    }
}
print(whereIs((0, 3)), whereIs((4, 4)), whereIs((2, 7)), whereIs((20, 1)))
print(describe([]), describe(["a"]), describe(["a", "b", "c"]))
print(quadrant(Point { x: 0, y: 0 }), quadrant(Point { x: 2, y: 1 }), quadrant(Point { x: -1, y: 5 }))
```

```text
on the y axis at 3 on the diagonal near far
nothing a a and 2 more
center upper right elsewhere (-1, 5)
```

- A pattern made only of names and `_` (`(a, b)`, `Point { x, y }`) matches every value of that
  type, so it handles every case by itself. One that tests anything (a literal, a range, an
  enum variant, the length of an array) counts like a case with a guard. Array patterns always
  test the length, so a `switch` on an array ends with a `default:` case.
- On a value whose type is a parent class or `any`, `Circle { r }` first tests that the value is
  a `Circle`, as [`c: Circle`](#type-patterns) does.
- A name inside these patterns always makes a new variable; to compare with a constant, use a
  guard (`(k, _) if k == LIMIT`).
- They cannot be combined with `|` (error E0133). Such a pattern can stand inside an enum
  pattern, but not when that enum pattern is itself inside a tuple, array or field pattern
  (E0127).

## Type patterns

`case name: Type:` matches values whose type, while the program runs, is `Type`, and names the
value with that type. `_: Type` tests without naming. This is the pattern form of
[`is`](type-tests.md) and is used on `any` values and on objects of a parent class.

```aevium
class Shape { declare { name: string } }
class Circle extends Shape { declare { r: number } }

function describe(v: any): string {
    switch (v) {
        case null: return "nothing"
        case n: integer if n > 100: return "a big whole number"
        case n: integer: return `the whole number ${n}`
        case x: number: return `the number ${x}`
        case s: string: return `the text ${s.toUpperCase()}`
        case c: Circle: return `a circle of radius ${c.r}`
        case _: Shape: return "another shape"
        default: return "something else"
    }
}

print(describe(3), describe(500), describe(2.5), describe("hi"))
print(describe(Circle { name: "c", r: 2.0 }), describe(Shape { name: "s" }), describe(null), describe(true))
```

```text
the whole number 3 a big whole number the number 2.5 the text HI
a circle of radius 2.0 another shape nothing something else
```

- Cases are tried in order, so put a child class before its parent, and `integer` before `number`
  (every whole number is also a `number` here).
- The types that can be tested: classes, enums, interfaces, `integer`, `number`, `string`,
  `boolean`, and a union of them, written in place (`case v: integer || string:`) or named with
  `type` (`case s: Shape:` with `type Shape = Circle || Square`:
  [type tests](type-tests.md#unions)). A union with `null` must be named with `type`. Not arrays,
  generic types, sized numbers or `raw` types (error E0379).
- A type pattern cannot be combined with `|` (`case c: Circle | s: Square:` is error E0133): write one `case` for each type, one after the other.
- A `switch` with type patterns ends with a `default:` case.

## Every case must be handled

A `switch` with a `default:` case handles every value. Without one:

| Value type | What the compiler wants |
|---|---|
| an enum, also `T \|\| Error` | a `case` for every variant (without a guard or nested pattern); error E0322 otherwise |
| an enum that may be `null` | also a `case null:` |
| a [union or literal type](types.md#unions-and-literal-types) (`integer \|\| string`, `"up" \|\| "down"`) | a case for every part: `case n: integer:`, `case "up":` (also `case null:` when it may be `null`); error E0322 otherwise |
| anything else (numbers, strings, `boolean`, ...) | nothing: when no case matches, the `switch` does nothing |

A function with a result type must give it back on every path: a `switch` whose cases all
`return` counts only when it handles every value (error E0305 otherwise), and a variable set in
the cases (`let s: string` before the `switch`) must be set in every case before it is read
(error E0333).

## What patterns cannot do yet

Aevium has no ... yet: `number` literals as patterns; binding a name to a whole alternative or to
a nested pattern (`c @ Shape.Circle(_)`); narrowing to non-null after a `case null:`; constants
inside tuple, array and field patterns (use a guard).

## Common mistakes

**A case of an enum left out.**

```aevium fails
enum Light { Red, Green, Yellow }
function say(light: Light): string {
    switch (light) {
        case Light.Red: return "stop"
        case Light.Green: return "go"
    }
}
print(say(Light.Red))
```

```text
error[E0322]: a `switch` without `default` must name every case
  --> main.av:3:13
   |
 3 |     switch (light) {
   |             ^^^^^ not handled: `Light.Yellow`
   |
   = note: the compiler checks that a `switch` on an enum (also `T || Error`) handles every value
   = help: add a `case` for each one, or a `default:` case
```

**A forgotten `break`.** The next case runs too (as in JavaScript), with a warning:

```aevium name=falls.av
switch (1) {
    case 1:
        print("one")
    case 2:
        print("two")
}
```

```text
one
two
```

Running it also prints a warning:

```text
warning[W0015]: this case runs on into the next one
  --> falls.av:2:5
   |
 2 |     case 1:
   |     ^^^^ it does not end with `break`, `return`, `continue` or `throw`
   |
   = note: as in JavaScript, the statements of the next case run too
   = help: end the case with `break` if that is not wanted; cases that share their statements are written one after the other: `case 1: case 2:`
```

**`case limit:` to compare with a variable.** In JavaScript and TypeScript it compares; here a
plain name takes the value (a new `limit`), so the case runs for every value that reaches it:

```aevium name=limit.av
function size(n: integer, limit: integer): string {
    switch (n) {
        case 0: return "empty"
        case limit: return "full"
    }
}
print(size(2, 3))
```

```text
full
```

Running it also prints a warning:

```text
warning[W0006]: `limit` here names the value: it does not compare with the variable `limit`
  --> limit.av:4:14
   |
 4 |         case limit: return "full"
   |              ^^^^^ a new `limit` that matches every value
   |
   = note: in a `case`, a plain name takes whatever value is there (JavaScript compares with the variable of that name)
   = help: to compare, write `case x if x == limit:`
```

Compare in a guard: `case x if x == limit: return "full"` (and a `default:` for the rest). A
constant declared at the top of the file compares already ([Constants](#constants)).

See also: [enums](enums.md), [type tests](type-tests.md), [null](null.md),
[control flow](control-flow.md), [ranges](ranges.md).
