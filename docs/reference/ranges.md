# Ranges

> **In short.** `a..b` is the whole numbers from `a` up to, but not including, `b`; `a..=b`
> includes `b`. In a `for` loop (`for (const i of 0..10)`) and a `case` pattern
> (`case 0..=9:`) a range is counted without making anything; used as a value anywhere else,
> it is the array of its numbers (`const r = 0..5` is `[0, 1, 2, 3, 4]`). `step` counts in
> steps, and a negative step counts down: `10..0 step -2`. Inside `[ ]` after an array or a
> string, a range takes a part: `xs[1..3]`.

**On this page**

- [In `for` loops](#in-for-loops)
- [In `case` patterns](#in-case-patterns)
- [Ranges as values](#ranges-as-values)
- [Counting down and in steps: `step`](#counting-down-and-in-steps-step)
- [Slices: `xs[a..b]`](#slices-xsab)
- [What ranges cannot do yet](#what-ranges-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## In `for` loops

```aevium
for (const i of 0..3) {
    print(i)
}
for (const i of 1..=3) {
    print(`round ${i}`)
}
const n = 2
for (const i of n * 10..n * 10 + 2) {
    print(i)
}
```

```text
0
1
2
round 1
round 2
round 3
20
21
```

- Both ends are `integer` expressions, worked out once before the loop starts. A sized number
  (`u8`, ...) must be converted: `0..integer(b)`. Numbers with a fraction are not allowed.
- When the start is not below the end (`3..3`, or `a..b` with `a` above `b`), the loop body does
  not run at all; a range does not count down by itself (give a negative
  [`step`](#counting-down-and-in-steps-step) for that). When both ends are numbers written out and
  the start is above the end (`5..0`), it is an error (E0961) that says to add `step -1`
  (language 0.6; before, it ran zero times).
- `0..xs.length` is exactly the valid positions of an array or string.

## In `case` patterns

In a [`switch`](pattern-matching.md#ranges) on whole numbers, `a..b` and `a..=b` match the numbers
in the range:

```aevium
function describe(n: integer): string {
    switch (n) {
        case 0..=9: return "one digit"
        case 10..100: return "two digits"
        default: return "other"
    }
}
print(describe(7), describe(10), describe(99), describe(100), describe(-1))
```

```text
one digit two digits two digits other other
```

## Ranges as values

Anywhere else, a range is an ordinary `integer[]` holding its numbers: it can be stored, passed,
printed, and used with every [array method](arrays.md).

```aevium
const r = 1..5
print(r, r.length, (1..=4).sum())
const squares = (1..=5).map(k => k * k)
print(squares, (0..20).filter(x => x % 7 == 0))
const high = 5
print(high..1, (3..3).isEmpty())
print((0..5).includes(3), (0..10 step 2).includes(3))
```

```text
[1, 2, 3, 4] 4 10
[1, 4, 9, 16, 25] [0, 7, 14]
[] true
true false
```

Like any array, it is made when the line runs and takes memory for each number: `0..1000000` as
a value is an array of a million numbers. In a `for` loop no array is made. So `includes` on a
range makes the array first; `a <= x && x < b` asks the same without one.

## Counting down and in steps: `step`

`a..b step s` takes every `s`-th number, starting at `a`. A negative step counts down: then the
numbers go from `a` down to `b` (not including it; `a..=b` includes it). `step` is a word only
right after a range; elsewhere it can be a name. It works in a `for` loop and as a value.

```aevium
for (const i of 0..10 step 4) {
    print(i)
}
for (const i of 3..=1 step -1) {
    print(`countdown ${i}`)
}
print(0..=10 step 5, 10..0 step -3, 0..5 step -1)
```

```text
0
4
8
countdown 3
countdown 2
countdown 1
[0, 5, 10] [10, 7, 4, 1] []
```

The start, end and step are worked out once, in that order. A step of 0 would never get anywhere,
so it stops the program:

```aevium fails
const zero = 0
for (const i of 0..3 step zero) {
    print(i)
}
```

```text

panic: the step of a range cannot be 0
 --> main.av:2:17
   |
 2 | for (const i of 0..3 step zero) {
   |                 ^

stack trace (most recent call first):
    0: <top level>      at main.av:2:17
```

A loop with `step` goes through the array of the numbers; for very long loops a counting
`for (let i = 0; i < n; i += 2)` ([control flow](control-flow.md#counting-for)) makes no array.

## Slices: `xs[a..b]`

Inside `[ ]` after an array or a string, a range takes a part, as a new array or string:
`xs[a..b]` is `xs.slice(a, b)`, and `xs[a..=b]` is `xs.slice(a, b + 1)`. Either end may be left
out: `xs[a..]` goes to the end, `xs[..b]` starts at 0. As with [`slice`](arrays.md#xsslicestart-end),
a negative position counts from the end, and positions past either end are moved to the end, so
a slice never stops the program.

```aevium
const xs = [10, 20, 30, 40, 50]
print(xs[1..3], xs[1..=3], xs[3..], xs[..2], xs[-2..])
const part = xs[0..2]
part.push(99)
print(xs, part)
const s = "abcdef"
print(s[2..4], s[4..], s[..=0])
```

```text
[20, 30] [20, 30, 40] [40, 50] [10, 20] [40, 50]
[10, 20, 30, 40, 50] [10, 20, 99]
cd ef a
```

## What ranges cannot do yet

Aevium has no ... yet: ranges of `number`s or characters, a `step` in a `case` pattern or in a slice, and a range that
counts down by itself (write `5..0 step -1`).

> **The largest `integer` as the end:** an inclusive range that ends at the largest `integer`
> (`..=9223372036854775807`) stops after that value on the interpreter, but by default never
> stops in native code (the counter wraps around). The setting `full_ranges = true` in
> control/config.avc (or a `"use full ranges"` first line; language 0.6) makes every `..=` loop
> end properly there, and every loop over a range with a `step` (up to the largest or down to
> the smallest `integer`, also `..`), at the cost of a test in every round (warning W0013 says it is on;
> [settings](projects-and-settings.md)). On the JS and wasm targets an `integer` that large
> cannot be held exactly ([numbers](numbers.md#differences-between-targets)).

## Common mistakes

**Expecting `5..0` to count down.** A range counts up unless its step is negative. With both
ends written as numbers, a range that would count down is an error:

```aevium fails
for (const i of 5..0) {
    print(i)
}
```

```text
error[E0961]: this range starts at 5, above its end 0: without a `step` it runs zero times
  --> main.av:1:17
   |
 1 | for (const i of 5..0) {
   |                 ^^^^ counts down
   |
   = note: a range without `step` counts up; to count down, give the step
   = help: add `step -1`: `5..0 step -1`
```

Write `5..0 step -1` (5, 4, 3, 2, 1). With ends that are worked out while the program runs
(`a..b`), a start above the end gives an empty range, as before.

**A sized number as an end.**

```aevium fails
const count: u8 = 3
for (const i of 0..count) {
    print(i)
}
```

```text
error[E0301]: mismatched types
  --> main.av:2:20
   |
 2 | for (const i of 0..count) {
   |                    ^^^^^ expected `integer`, found `u8`
```

Write `0..integer(count)`.

See also: [control flow](control-flow.md), [pattern matching](pattern-matching.md), [arrays](arrays.md).
