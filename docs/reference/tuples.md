# Tuples

> **In short.** A tuple is a small fixed group of values, possibly of different types, written in
> parentheses: `("Ada", 36)`. Its type is written the same way: `(string, integer)`. Read the
> parts with `t.0`, `t.1`, ... or take it apart: `const (name, age) = t`. Tuples are the way to
> return several values from a function. `==` compares them by contents.

**On this page**

- [Making and reading tuples](#making-and-reading-tuples)
- [Taking a tuple apart](#taking-a-tuple-apart)
- [Returning several values](#returning-several-values)
- [Tuples in arrays and lambdas](#tuples-in-arrays-and-lambdas)
- [Comparing and printing](#comparing-and-printing)
- [What tuples cannot do yet](#what-tuples-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Making and reading tuples

```aevium
const person = ("Ada", 36, true)
print(person, person.0, person.1 + 1, person.2)
const point: (number, number) = (1.5, -2.0)
print(point.0 + point.1)
```

```text
("Ada", 36, true) Ada 37 true
-0.5
```

- A tuple has two or more parts. `(5)` and `(5,)` are just `5`.
- `t.0` is the first part. A part that does not exist is a compile error.
- Parts of a tuple inside a tuple are reached step by step: `t.1.0` is part 0 of part 1.

```aevium
const t = (("x", "y"), (1, (2, 3)))
print(t.0.1, t.1.0, t.1.1.1)
```

```text
y 1 3
```

## Taking a tuple apart

`const (a, b) = tuple` (or `let`) makes one variable per part. `_` skips a part. The number of
names must match the number of parts.

```aevium
const (name, age) = ("Grace", 45)
let (low, high) = (1, 10)
low = 2
const (_, second, _) = ("x", "y", "z")
print(name, age, low, high, second)
```

```text
Grace 45 2 10 y
```

Patterns can be nested (`const (a, (b, c)) = ...`), and a tuple of existing variables on the
left of `=` sets them all at once, the right side being computed first, so `(a, b) = (b, a)`
swaps ([variables](variables-and-constants.md#taking-values-apart-destructuring)). In a `switch`,
tuple patterns test the parts: `case (0, y):` ([pattern matching](pattern-matching.md#tuples-arrays-and-fields)).

```aevium
const (a, (b, c)) = (1, (2, 3))
let x = "left"
let y = "right"
(x, y) = (y, x)
print(a + b + c, x, y)
```

```text
6 right left
```

## Returning several values

```aevium
function minMax(xs: integer[]): (integer, integer) {
    let lo = xs[0]
    let hi = xs[0]
    for (const x of xs) {
        if (x < lo) {
            lo = x
        }
        if (x > hi) {
            hi = x
        }
    }
    return (lo, hi)
}

const (lo, hi) = minMax([3, 9, 1, 4])
print(lo, hi)
```

```text
1 9
```

For results with more than two or three parts, or parts that are easy to mix up, a
[`class`](classes.md) type with named fields is clearer.

## Tuples in arrays and lambdas

An array of tuples is a simple table. In a `for` loop or a lambda, a tuple parameter can be taken
apart right away: `for (const (name, n) of pairs)` and `((name, n)) => ...` (note the double
parentheses: the outer ones hold the parameter list).

```aevium
const pairs: (string, integer)[] = [("b", 2), ("a", 1), ("c", 3)]
pairs.sort((x, y) => x.1 - y.1)
print(pairs)
print(pairs.map(((name, n)) => `${name}=${n}`))
for (const (name, n) of pairs) {
    print(name.repeat(n))
}
```

```text
[("a", 1), ("b", 2), ("c", 3)]
["a=1", "b=2", "c=3"]
a
bb
ccc
```

## Comparing and printing

- `==` and `!=` compare tuples part by part: `(1, "a") == (1, "a")` is `true`.
- `print` shows `(part, part)`, with strings quoted.
- The parts of a tuple are fixed: `t.0 = 5` is an error (E0321). Make a new tuple instead
  (`t = (5, t.1)` with `let t`), or use a class for a value whose parts change.

## What tuples cannot do yet

Aevium has no ... yet: tuples as map keys or set items; named tuple parts; one-part tuples.

## Common mistakes

**A part that does not exist.** The message uses the internal names of the parts (`_0`, `_1`):

```aevium fails
const t = (1, 2)
print(t.5)
```

```text
error[E0310]: `Tuple2` has no field `_5`
  --> main.av:2:9
   |
 2 | print(t.5)
   |         ^ unknown field
   |
   = note: available fields: _0, _1
   = help: did you mean `_0`?
```

See also: [functions](functions.md), [arrays](arrays.md), [objects](objects-and-define.md).
