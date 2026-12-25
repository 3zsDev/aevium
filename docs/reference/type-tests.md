# Type tests: `is`

> **In short.** `value is Type` is `true` when the value, as it is while the program runs, has
> that type; `!(value is Type)` is the opposite. It answers what the compiler cannot know: which
> class an object of a parent class really is, and what an `any` holds. After a successful test
> the compiler treats the value as that type: inside `if (s is Circle) { ... }`, `s.r` works.
> The same tests appear as type patterns in `switch` and as typed `catch` clauses.

**On this page**

- [Testing a value](#testing-a-value)
- [Narrowing: the value takes the tested type](#narrowing-the-value-takes-the-tested-type)
- [One variant of an enum](#one-variant-of-an-enum)
- [What can be tested](#what-can-be-tested)
- [Whole numbers and `number`](#whole-numbers-and-number)
- [`null`](#null)
- [The same test in `switch` and `catch`](#the-same-test-in-switch-and-catch)
- [`as`: the checked cast](#as-the-checked-cast)
- [`typeof`: the name of the kind](#typeof-the-name-of-the-kind)
- [Common mistakes](#common-mistakes)

## Testing a value

```aevium
class Shape { declare { name: string } }
class Circle extends Shape { declare { r: number } }
class Square extends Shape { declare { side: number } }

const shapes: Shape[] = [Circle { name: "c", r: 1.0 }, Square { name: "s", side: 2.0 }]
for (const s of shapes) {
    print(s.name, s is Circle, s is Square, s is Shape, !(s is Circle))
}

const v: any = "text"
print(v is string, v is integer)
```

```text
c true false true false
s false true true true
true false
```

A class test is also `true` for objects of classes that extend it: a `Circle` *is* a `Shape`.

## Narrowing: the value takes the tested type

After a test, the compiler knows more, and lets you use the tested type's members:

- inside `if (x is T) { ... }`;
- in the rest of a condition after `x is T &&`;
- in the `else` of `if (!(x is T)) { ... } else { ... }`;
- after `if (!(x is T)) { return ... }` (or `throw`, `break`, `continue`), for the rest of the
  block.

```aevium
class Shape { declare { name: string } }
class Circle extends Shape { declare { r: number } }
class Square extends Shape { declare { side: number } }

function area(s: Shape): number {
    if (s is Circle) {
        return 3.14159 * s.r * s.r          // `s` is a Circle here
    }
    if (!(s is Square)) {
        return 0.0
    }
    return s.side * s.side                  // and a Square here
}

function xOf(v: any): integer {
    if (v is integer && v > 0) {
        return v
    }
    return 0
}

print(area(Circle { name: "c", r: 1.0 }), area(Square { name: "s", side: 2.0 }), area(Shape { name: "x" }))
print(xOf(7), xOf(-2), xOf("seven"))
```

```text
3.14159 4.0 0.0
7 0 0
```

This works for variables and parameters. Unlike a `null` check, `is` does not narrow a field: copy
the field into a `const` first.

On a [union](types.md#unions-and-literal-types) (`integer || string`), a false test narrows too:
in the `else` branch, and after `if (x is T) { return }`, the value is one of the other parts.

```aevium
function size(v: integer || string): integer {
    if (v is string) {
        return v.length
    } else {
        return v                            // only `integer` is left
    }
}
print(size("four"), size(7))
```

```text
4 7
```

## One variant of an enum

`x is Shape.Circle` is `true` when the enum value `x` is that variant, whether the variant
carries values or not. It is a `boolean` like any other test: in a condition, in a value, in a
lambda, under `!`.

In the condition of an `if` or a `while`, a variant test can also give names to the variant's
values: `x is Shape.Circle(r)`. The names exist in the rest of the `&&` chain after the test and
in the block that runs when the condition is true (not in the `else`). `_` skips a value.

```aevium
enum Shape {
    Circle(r: number),
    Rect(w: number, h: number),
    Point,
}

function describe(s: Shape): string {
    if (s is Shape.Circle(r) && r > 1.0) {
        return `a big circle of radius ${r}`
    } else if (s is Shape.Rect(_, h)) {
        return `a rectangle of height ${h}`
    }
    return "something small"
}

const shapes = [Shape.Circle(2.0), Shape.Circle(0.5), Shape.Rect(2.0, 3.0), Shape.Point]
for (const s of shapes) {
    print(describe(s), s is Shape.Point, !(s is Shape.Circle))
}
print(shapes.filter(s => s is Shape.Circle).length)

// `while`: the names are read again each time round
const stack = [Shape.Point, Shape.Circle(3.0), Shape.Circle(4.0)]
while (stack.length > 0 && stack[stack.length - 1] is Shape.Circle(r)) {
    print("radius", r)
    stack.pop()
}
print(stack.length)
```

```text
a big circle of radius 2.0 false false
something small false false
a rectangle of height 3.0 false true
something small true true
2
radius 4.0
radius 3.0
1
```

- The value is worked out once, and only when the links of the `&&` chain before the test are
  true (`i < xs.length && xs[i] is Tok.Num(n)` reads `xs[i]` only then).
- The names are new variables: a name that is already a variable or parameter there is error
  E0209. A wrong number of names is E0366, an unknown variant E0365, and a value that can never
  be of the enum E0378.
- Names are given only where the block can use them: under `!`, in a `||` chain, or outside the
  condition of an `if` / `while`, `x is Shape.Circle(r)` is error E0147 (write the test without
  names there).
- On a variable that may hold other things (an `any`, a union, `Shape || null`),
  `v is Shape.Circle` also makes `v` a `Shape` where the test is true, as `v is Shape` does.
- A [`switch`](pattern-matching.md#enum-variants) takes every variant apart in one place and
  checks that none is left out; `is` asks about one.
- Not yet: a `yield` inside the block of an `if` whose `is` gives names (E0492: keep the value in
  a variable and `yield` after the `if`).

## What can be tested

| Test | `true` when the value is |
|---|---|
| `x is SomeClass` | an object of that class or of a class that extends it |
| `x is SomeEnum` | a value of that enum |
| `x is SomeEnum.Variant` | that variant of the enum ([above](#one-variant-of-an-enum)) |
| `x is integer` | a whole number |
| `x is number` | any number (whole or not) |
| `x is string` | a string |
| `x is boolean` | `true` or `false` |
| `x is SomeInterface` | an object of a class, or a value of an enum, that fits the interface (as converting an `any` to it decides; never `null`) |
| `x is Value` with `type Value = A \|\| B` | one of the members: `x is A \|\| x is B` ([below](#unions)) |
| `x is T \|\| null`, `x is Value` with `type Value = A \|\| B \|\| null` | one of the members, or `null` |

An interface is tested by shape, as assignment does (TypeScript has no such test); see
[interfaces](interfaces.md). When the value's type already fits, only `null` is tested.

<a id="unions"></a>

**Unions.** A [union](types.md) whose members can each be tested is tested member by member:
`x is Value` is `true` when the value is one of them (and when it is `null`, if the union has
`null`). Inside `if (x is Value) { ... }` an `any` is a `Value`, and a union keeps the members
`Value` has (`integer || string || boolean` tested for `integer || string || null` is an
`integer || string`). The value's own type is kept otherwise: a `Circle || null` tested for
`Circle || Square` is a `Circle`, an object of a parent class stays one (`as` gives the union:
[below](#as-the-checked-cast)). Write a union of
classes or numbers with a `type` name; only `|| null` can be written after `is` itself, because
`x is A || y is B` joins two tests. The members the value can never be are left out of the test;
when it can be none of them, the test is error E0378. In a `switch`, `case v: Value:` (and
`catch (e: Value)`) takes the value when it is one of the members (`v` has the type it would have
after `if (x is Value)`), and handles each of them, and `null` when the union has it, for a
`switch` without `default`.

```aevium
class Circle { declare { r: integer } }
class Square { declare { side: integer } }
type Shape = Circle || Square

function area(v: any): integer {
    if (!(v is Shape)) {
        return -1
    }
    const s: Shape = v                       // `v` is a `Shape` here
    if (s is Circle) {
        return 3 * s.r * s.r
    }
    return if (s is Square) { s.side * s.side } else { 0 }
}

const values: any[] = [Circle { r: 1 }, Square { side: 2 }, "no", null]
for (const v of values) {
    print(area(v), v is Shape, v is Circle || null)
}
```

```text
3 true true
4 true false
-1 false false
-1 false true
```

**Cannot be tested** (error E0379, whose message says why): a generic interface with its type
arguments (`Container<integer>`: test for the class), an interface that a generic class fits by
its names, arrays such as `integer[]` (a value does
not record its element type), generic types, the sized numbers (`u8`, ...: test `integer` and
convert), `raw` / `packed` / `union` types, and a union with a member of these kinds or a literal
member (`integer || "none"`, `integer[] || null`: the message names the member).

**A test that can never be true** is error E0378: `n is string` for an `n: integer`. `is` is for
values whose exact type is not known: an `any`, an object of a class with subclasses, a union
(`integer || string`), or a `T || null`.

## Whole numbers and `number`

On a value held as `any`, a whole number counts as an `integer` however it was written: an `any`
holding `2.0` is an `integer` too, because JavaScript cannot tell the two apart and every target
must agree. Every number is also a `number`. So test `integer` first when the difference matters.

```aevium
const values: any[] = []
values.push(2)
values.push(2.5)
for (const v of values) {
    print(v is integer, v is number)
}
```

```text
true true
false true
```

## `null`

`x is SomeType` is `false` when `x` is `null`. To test for `null`, write `x == null` or
`x != null` ([null](null.md)). A union with `null` takes it: `x is Circle || null`
is `x is Circle || x == null` ([unions](#unions)).

## The same test in `switch` and `catch`

- In [`switch`](pattern-matching.md#type-patterns), `case name: Type:` is a case for values of that
  type, and `case _: Type:` tests without naming.
- In [`catch`](errors.md#catch-with-a-type), `catch (e: NotFound)` catches only errors of that
  type.

Both accept the types `is` accepts. In a `case`, a union with `null` must be named with `type`.

## `as`: the checked cast

`x as T` is the value `x` as a `T`. It is the `is` test with a stop: when `x` is not a `T`, the
program stops with ``as `T` failed: the value is not a T`` (it can be caught like any error).
It takes the same types as `is` (an `any`, a `T || null`, a parent class as a child class) and
is not a conversion between numbers (`integer(x)` and `number(x)` are). A type that `is` cannot
test, such as a union of literals (`s as Dir` with `type Dir = "up" || "down"`) or an array type,
is error E0379: compare the value with each literal instead (`switch (s) { case "up": ... }`).

```aevium
const v: any = 42
const n = v as integer
print(n + 1)
```

```text
43
```

`x as Value` with `Value` a [union](#unions) of types that can be tested gives a `Value` (for an
`any`, a union, an object of a parent class or an interface value: `animal as Pet` with
`type Pet = Dog || Cat` is a `Pet`; a value that is already a member keeps its type): the value
when one member's test is true, or `null` when the union has `null`; otherwise the program stops
with ``as `Value` failed: the value is not a Value``.

```aevium
class Circle { declare { r: integer } }
class Square { declare { side: integer } }
type Shape = Circle || Square
type Value = integer || string || null

const w: any = "hi"
const x = w as Value
const y: integer || string || null = x
print(y, (w as Value) == null)
const none: any = null
print(none as Value)
try {
    const s = w as Shape
    print(s is Circle)
} catch (e) {
    print(e.message)
}
```

```text
hi false
null
`as Shape` failed: the value is not a Shape
```

## `typeof`: the name of the kind

`typeof x` is a text with the names JavaScript uses: `"number"` (every number type), `"string"`,
`"boolean"`, `"function"` (a value of a function type) and `"object"` (everything else; `null`
too, as in JavaScript). An `any` and a `T || null` are asked while the program runs, with the
same tests as `is` (so a function stored in an `any` is an `"object"`). There is no `"undefined"`.

```aevium
const v: any = "hi"
print(typeof v, typeof 3, typeof true, typeof [1])
```

```text
string number boolean object
```

## Common mistakes

**Testing what is already known.**

```aevium fails
const n = 3
print(n is string)
```

```text
error[E0378]: this can never be a `string`
  --> main.av:2:12
   |
 2 | print(n is string)
   |            ^^^^^^ the test is always false
   |       - this is an `integer`
   |
   = help: `is` is for values whose exact type is not known: an `any`, a class with subclasses, or a `T || null`
```

**Testing for an array type.**

```aevium fails
const v: any = 1
print(v is integer[])
```

```text
error[E0379]: cannot test for `integer[]` with `is`
  --> main.av:2:12
   |
 2 | print(v is integer[])
   |            ^^^^^^^^^ a value does not record the type of its elements
   |
   = help: test the elements one by one, or keep the value in a class of your own and test for that
```

See also: [pattern matching](pattern-matching.md), [errors](errors.md), [types](types.md#any-a-value-of-any-type),
[classes](classes.md).
