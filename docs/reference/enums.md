# Enums

> **In short.** An `enum` is a type whose value is one of a fixed list of *variants*:
> `enum Color { Red, Green, Blue }`. A variant can carry values: `Circle(radius: number)`.
> Make a value with `Color.Red` or `Shape.Circle(1.0)`, and take it apart with
> [`switch`](pattern-matching.md), which checks that every variant is handled. Enum values
> compare by contents with `==`.

**On this page**

- [Declaring an enum](#declaring-an-enum)
- [Variants that carry values](#variants-that-carry-values)
- [Using an enum: `switch`](#using-an-enum-switch)
- [Comparing and printing](#comparing-and-printing)
- [Methods on enums](#methods-on-enums)
- [Values, names and conversions](#values-names-and-conversions)
- [Generic enums](#generic-enums)
- [Enums in JSON](#enums-in-json)
- [What enums cannot do yet](#what-enums-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Declaring an enum

```aevium
enum Direction {
    North,
    East,
    South,
    West,
}

const heading = Direction.East
print(heading, heading == Direction.East)
```

```text
Direction.East true
```

- Variants are separated by commas or new lines; a comma after the last one is allowed.
- A variant is always written with its enum's name: `Direction.East`. (There is no `East` on its
  own.)
- An unknown variant is error E0365, which lists the variants there are.
- Enums are declared at the top level of a file and can be exported.

## Variants that carry values

A variant can hold values, written like parameters: `Circle(radius: number)`. The names are
optional (`Rect(number, number)`), but they make printing and reading clearer. Different variants
can carry different values, and some none.

```aevium
enum Shape {
    Circle(radius: number),
    Rect(w: number, h: number),
    Point,
}

const shapes = [Shape.Circle(1.0), Shape.Rect(2.0, 3.0), Shape.Point, Shape.Circle(radius: 2.5)]
print(shapes)
```

```text
[Shape.Circle(radius: 1.0), Shape.Rect(w: 2.0, h: 3.0), Shape.Point, Shape.Circle(radius: 2.5)]
```

The values can be given by name, as in `Shape.Circle(radius: 2.5)`. They cannot be read with a
dot (`s.radius` is error E0310): use `switch`, where they can be picked
[by name](pattern-matching.md#values-by-name) too. They also cannot be changed after the value is made.

A variant can carry a value of its own enum, which is how trees and expressions are described:

```aevium
enum Expr {
    Num(value: integer),
    Add(left: Expr, right: Expr),
    Mul(left: Expr, right: Expr),
}

function eval(e: Expr): integer {
    switch (e) {
        case Expr.Num(v): return v
        case Expr.Add(a, b): return eval(a) + eval(b)
        case Expr.Mul(a, b): return eval(a) * eval(b)
    }
}

print(eval(Expr.Add(Expr.Num(2), Expr.Mul(Expr.Num(3), Expr.Num(4)))))
```

```text
14
```

## Using an enum: `switch`

`switch` runs the case for the value's variant and gives names to the values it carries. Every
variant must be handled, or a `default:` case must catch the rest (error E0322 names the missing
variants). This is the main reason to use an enum: adding a variant later makes the compiler show
every `switch` that needs a new case. See [pattern matching](pattern-matching.md#enum-variants) for
all the forms.

```aevium
enum Shape {
    Circle(radius: number),
    Rect(w: number, h: number),
    Point,
}

function area(s: Shape): number {
    switch (s) {
        case Shape.Circle(r): return 3.14159 * r * r
        case Shape.Rect(w, h): return w * h
        case Shape.Point: return 0.0
    }
}

function isRound(s: Shape): boolean {
    switch (s) {
        case Shape.Circle(_): return true
        default: return false
    }
}

print(area(Shape.Circle(1.0)), area(Shape.Rect(2.0, 3.0)), isRound(Shape.Point))
```

```text
3.14159 6.0 false
```

`x is Shape` tests whether an `any` value is a `Shape` ([type tests](type-tests.md)).

**One variant.** `s is Shape.Circle` is `true` when `s` is that variant. In the condition of an
`if` or `while`, `s is Shape.Circle(r)` also names its values for the block (and for the rest of
an `&&` chain); see [one variant of an enum](type-tests.md#one-variant-of-an-enum).

```aevium
enum Shape {
    Circle(radius: number),
    Rect(w: number, h: number),
    Point,
}

const s = Shape.Rect(2.0, 3.0)
print(s is Shape.Rect, s is Shape.Point)
if (s is Shape.Rect(w, h) && w < h) {
    print("taller than wide:", w, h)
}
```

```text
true false
taller than wide: 2.0 3.0
```

## Comparing and printing

- `==` and `!=` compare enum values by contents: the same variant with equal values.
  `Shape.Circle(1.0) == Shape.Circle(1.0)` is `true`. That is the one way enums compare: an
  `operator ==` (or any other `operator`) in an `enum` body is error E0968; write a method for
  another test. Two enum values held in `any`s compare the same way, their carried arrays,
  tuples, maps and values by contents.
- `print`, `string` and `${}` show `Enum.Variant`, followed by the carried values with their names
  (unnamed values are shown as `_0`, `_1`, ...).

```aevium
enum Pair {
    Of(integer, integer),
}
print(Pair.Of(1, 2) == Pair.Of(1, 2), Pair.Of(1, 2) == Pair.Of(2, 1), Pair.Of(1, 2))
```

```text
true false Pair.Of(_0: 1, _1: 2)
```

- An enum with its own method `toString(): string` ([below](#methods-on-enums)) is shown by it
  instead, exactly as a class is ([printing an object](objects-and-define.md#printing-an-object)):
  by `print`, `string(x)` and `${}`, on its own and inside printed arrays, maps, `T || null`, objects and
  other enums, and through an interface that declares `toString()`. A value held as `any` is
  shown as `Enum.Variant(...)`, as an object held as `any` is shown with its fields.

```aevium
enum Suit {
    Hearts,
    Spades,

    function toString(): string {
        switch (this) {
            case Suit.Hearts: return "hearts"
            case Suit.Spades: return "spades"
        }
    }
}

enum Shape {
    Circle(r: integer),
    Rect(w: integer, h: integer),

    function toString(): string {
        switch (this) {
            case Shape.Circle(r): return `circle ${r}`
            case Shape.Rect(w, h): return `rect ${w}x${h}`
        }
    }
}

const s = Suit.Spades
print(s, `${s}!`, string(s).length)
print([Shape.Circle(2), Shape.Rect(2, 3)])
const held: any = s
print(held)
```

```text
spades spades! 6
[circle 2, rect 2x3]
Suit.Spades
```

## Methods on enums

Add methods after the cases, inside the `enum` body, as in a `class` (`enum Shape implements Named { Circle(r: number) function area(): number { ... } }`). Inside, `this` is the enum value; use
`switch (this)` to look at it.

```aevium
enum Light {
    Red,
    Yellow,
    Green,

    function next(): Light {
        switch (this) {
            case Light.Red: return Light.Green
            case Light.Green: return Light.Yellow
            case Light.Yellow: return Light.Red
        }
    }
    function canGo(): boolean => this == Light.Green
}

const l = Light.Red
print(l.next(), l.next().canGo(), l.canGo())
```

```text
Light.Green true false
```

## Values, names and conversions

A *plain* enum (no variant carries values, no type parameters) can give each variant a value: an
integer or a string, written out (`Ok = 200`, `Read = "r"`). Without values, each variant's value
is its position: 0, 1, 2, ... Every plain enum then has these methods:

| Method | Gives |
|---|---|
| `x.value()` | the variant's value (`integer`, or `string` when the values are strings) |
| `x.name()` | the variant's name as written: `"NotFound"` |
| `Enum.fromValue(v)` | the variant with that value, or `null` |
| `Enum.fromName(text)` | the variant with that name, or `null` |
| `Enum.variants()` | every variant, in the order they are declared |

```aevium
enum Status {
    Ok = 200,
    NotFound = 404,
    Teapot = 418,
}

enum Mode { Read = "r", Write = "w" }
enum Size { Small, Medium, Large }

const s = Status.NotFound
print(s.value(), s.name(), Status.fromValue(418), Status.fromValue(1))
print(Mode.fromValue("w"), Mode.Read.value(), Size.Large.value(), Size.fromName("Medium"))
print(Status.variants().map(v => `${v.name()}=${v.value()}`))
```

```text
404 NotFound Status.Teapot null
Mode.Write r 2 Size.Medium
["Ok=200", "NotFound=404", "Teapot=418"]
```

- Every variant has a value or none does; the values are all integers or all strings, and no two
  are the same (error E0388 otherwise).
- `fromValue` and `fromName` give `Enum || null`: check for `null` (`?? Status.Ok`).
- A method of your own with one of these names (in the `enum` body) is used instead, and a
  variant named like one of them leaves that method out.
- `print` and `string` still show `Status.NotFound` (unless the enum has its own `toString()`:
  [above](#comparing-and-printing)).

## Generic enums

An enum can take type parameters ([generics](generics.md)), worked out from the values:

```aevium
enum Result<T> {
    Ok(value: T),
    Failed(reason: string),
}

function parseAge(s: string): Result<integer> {
    if (s == "") {
        return Result.Failed("empty")
    }
    return Result.Ok(s.length)
}

for (const input of ["abc", ""]) {
    switch (parseAge(input)) {
        case Result.Ok(v):
            print("ok", v)
            break
        case Result.Failed(why):
            print("failed:", why)
    }
}
```

```text
ok 3
failed: empty
```

## Enums in JSON

`json.stringify` writes a variant without data as its name (`"Red"`) and a variant with data as
an object with `type` and its fields (`{"type": "Circle", "radius": 2}`); `json.parse<Shape>`
reads both back (language 0.6; [internal.json](internal-json.md#parsing-into-a-type)). A plain
enum's numbers (`Low = 1`) are not used for JSON: the name is.

## What enums cannot do yet

Aevium has no ... yet:

- values, names and the list of variants for enums whose variants carry data (they are for plain
  enums: [above](#values-names-and-conversions)), or `integer(Color.Red)` as another spelling of
  `Color.Red.value()`;
- reading carried values with a dot;
- enum values as `Map` keys or `Set` items (use `string(value)` as the key);
- variants with default values.

## Common mistakes

**Forgetting a variant.**

```aevium fails
enum Color { Red, Green, Blue }
function name(c: Color): string {
    switch (c) {
        case Color.Red: return "red"
        case Color.Green: return "green"
    }
}
```

```text
error[E0322]: a `switch` without `default` must name every case
  --> main.av:3:13
   |
 3 |     switch (c) {
   |             ^ not handled: `Color.Blue`
   |
   = note: the compiler checks that a `switch` on an enum (also `T || Error`) handles every value
   = help: add a `case` for each one, or a `default:` case
```

**Reading a carried value with a dot.**

```aevium fails
enum Shape { Circle(radius: number) }
const s = Shape.Circle(1.0)
print(s.radius)
```

```text
error[E0310]: enum values have no fields (`radius`)
  --> main.av:3:9
   |
 3 | print(s.radius)
   |         ^^^^^^ cannot read a field of an enum value
   |
   = help: use `switch` to get at a variant's values: `switch (value) { case Shape.Variant(x): ... }`
```

**Naming too few values in a pattern.**

```aevium fails
enum E { Pair(x: integer, y: integer) }
let r: integer
switch (E.Pair(1, 2)) {
    case E.Pair(a):
        r = a
}
```

```text
error[E0366]: `Pair` holds 2 values, but the pattern names 1
  --> main.av:4:10
   |
 4 |     case E.Pair(a):
   |          ^^^^^^^^^ wrong number of names
   |
   = help: write `E.Pair(x, y)`
```

Use `_` for values you do not need: `E.Pair(a, _)`.

See also: [pattern matching](pattern-matching.md), [generics](generics.md), [classes](classes.md).
