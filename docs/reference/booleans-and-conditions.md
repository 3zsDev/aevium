# Booleans and conditions

> **In short.** A `boolean` is `true` or `false`: the answer to a yes-or-no
> question. Comparisons (`==`, `<`, ...) give booleans; `&&` (and), `||` (or) and `!` (not)
> combine them (the words `and`, `or`, `not` were removed in language 0.7). Conditions of `if` and `while` must be
> booleans: Aevium has no "truthiness", so `if (count)` is an error; write `if (count != 0)`.

**On this page**

- [The two values](#the-two-values)
- [Comparisons](#comparisons)
- [Combining: `&&`, `||`, `!`](#combining---)
- [Choosing a value: `? :`](#choosing-a-value--)
- [No truthiness](#no-truthiness)
- [What booleans cannot do](#what-booleans-cannot-do)
- [Common mistakes](#common-mistakes)

## The two values

`true` and `false` are written as they are. They print as `true` and `false`; `string(true)` is
`"true"`. A variable holding a boolean is often named like a question: `isReady`, `has_items`.

```aevium
const isRaining = false
const hasUmbrella = true
print(isRaining, !isRaining, string(hasUmbrella) + "!")
```

```text
false true true!
```

There is no conversion from text or numbers to a boolean (`boolean("true")` does not exist):
compare instead, `s == "true"`, `n != 0`.

## Comparisons

| Operator | True when |
|---|---|
| `a == b` | `a` equals `b` |
| `a != b` | `a` does not equal `b` |
| `a === b`, `a !== b` | the same, and both sides must have one type |
| `a < b`, `a <= b` | `a` is smaller (or equal) |
| `a > b`, `a >= b` | `a` is larger (or equal) |

- Both sides must have the same type, except numbers: `==` compares numbers of any two types by
  their values (`n == 1.5` with `n: integer`, a `u8` with an `integer`; a whole number compared
  with a `number` is taken as a `number`). `===` wants one type on both sides: `n === 1.5` is
  error E0304. For values of one type, `==` and `===` give the same answer. A number written in
  the program adapts to the other side (`x === 1` with `x: number` is fine). A string is never
  equal to a number: `"1" == 1` is an error.
- `<` and the others work on numbers and on strings (by Unicode order, see
  [strings](strings.md#joining-and-comparing)); not on booleans, arrays or objects.
- `==` on numbers, strings and booleans compares values. Arrays, maps and sets compare by their
  contents ([arrays](arrays.md), [maps](maps.md), [sets](sets.md)), and so do `value class` objects,
  tuples and enums. An object of a plain `class` compares by identity: `==` asks whether both sides are
  **the same** object, unless the class has `operator ==`
  ([objects](objects-and-define.md#objects-are-shared-not-copied)).
- `==` means the same through an `any` and in generic code: two `any`s holding arrays, maps, sets,
  tuples, `value class` objects or enum values compare their contents, nested, on every target,
  and an object whose class has `operator ==` is compared by it (not the operator of a generic
  class such as `Box<T>`: its objects compare by identity there). `includes` and `indexOf` on an
  `any[]`, and in generic code, use the same rule. (Not yet on firmware and wasi: there a program
  with no `any` value compares a plain `T` that holds an array by identity; `T[]`, maps, sets and
  tuples written out compare by contents.) Inside such a value the parts must also have the same kind: `[1.0]`
  is not equal to `[1]`, while two `any`s holding `1.0` and `1` are, as numbers are. A value that
  holds itself (an array pushed into itself) is equal to itself, but comparing it with another
  such value does not end.
- `x == null` and `x != null` test for `null` ([null](null.md)).
- Comparisons can be chained: `0 <= x < 10` means exactly `0 <= x && x < 10`, and `a < b <= c < d`
  means `a < b && b <= c && c < d` (the same checks in the same order; once one is false the rest
  are not worked out). Every operator of a chain is `<` or `<=`, or every one is `>` or `>=`:
  mixing directions (`0 < x > 5`) or putting `==` in a chain (`0 <= x == 5`) is error E0304. A
  middle operand stands in two comparisons, so it must be safe to work out twice: a name, a field, an
  element, a literal, or `+ - * / %` of those; a call, `new`, `await` or a lambda in the middle is
  error E0324 (store it in a `const` first). (In TypeScript `0 <= x < 10` compiles and compares a
  boolean with `10`; here it means the range test.) The editor shows the other way to write it in
  grey and can swap the two forms.

## Combining: `&&`, `||`, `!`

| Operator | True when |
|---|---|
| `a && b` | both are true |
| `a \|\| b` | at least one is true |
| `!a` | `a` is false |

The word forms `and`, `or` and `not` were removed in language 0.7; they stay reserved, and code
that uses them gets an error naming the operator to write (`av fix` rewrites old code).

```aevium
const age = 25
const member = false
print(age >= 18 && age < 65, member || age < 12, !member)
print(age >= 18 && !member, member || age > 20)
```

```text
true false true
true true
```

**Short-circuit.** `&&` does not look at its right side when the left side is `false` (the
answer is already `false`), and `||` does not when the left side is `true`. So the right side
can rely on the left one: `i < xs.length && xs[i] > 0` never reads past the end.

```aevium
function check(label: string, answer: boolean): boolean {
    print("checking", label)
    return answer
}
print(check("a", false) && check("b", true))
print(check("c", true) || check("d", false))
```

```text
checking a
false
checking c
true
```

**Order.** `!` applies first, then the comparisons, then `&&`, then `||`. So `a || b && c` means
`a || (b && c)`. Parentheses make the meaning plain. The full table is in
[operators](operators.md).

`&`, `|` and `^` are bit operators for whole numbers; on booleans they are error E0304. Use `&&`,
`||`, and `a != b` for "exactly one of the two".

After `x != null &&` or `x is Circle &&`, the right side knows more about `x` (that it is not
null, that it is a `Circle`); see [null](null.md) and [type tests](type-tests.md).

## Choosing a value: `? :`

`condition ? a : b` is `a` when the condition is true, otherwise `b`. Both must have the same
type. It is a short form of `if (condition) { a } else { b }`, which can also be used as a value
([control flow](control-flow.md#if-as-a-value)).

```aevium
const n = 4
const size = n > 3 ? "big" : "small"
print(size, n % 2 == 0 ? "even" : "odd")
```

```text
big even
```

## No truthiness

Many languages treat `0`, `""` and `null` as false in a condition. Aevium does not: a condition
must be a `boolean`.

```aevium fails
const count = 3
if (count) {
    print("some")
}
```

```text
error[E0301]: `if` condition must be a `boolean`
  --> main.av:2:5
   |
 2 | if (count) {
   |     ^^^^^ this is an `integer`
   |
   = note: Aevium has no implicit truthiness
   = help: compare explicitly, e.g. `x != 0`
```

| Instead of | Write |
|---|---|
| `if (count)` | `if (count != 0)` |
| `if (name)` | `if (name != "")` or `if (!name.isEmpty())` |
| `if (list)` | `if (!list.isEmpty())` |
| `if (maybe)` (a `T \|\| null`) | `if (maybe != null)` |

## What booleans cannot do

Booleans cannot be ordered (`true < false` is an error), used in arithmetic, or combined with
`&`, `|`, `^`, `&=`, `|=`. There is no conversion between booleans and numbers or text other than
`string(b)` and comparisons.

## Common mistakes

**Chaining in two directions.** A chain goes one way (`1 < x < 5`, `5 > x >= 1`); mixing `<` and `>`, or using `==`, is an error.

```aevium fails
const x = 3
print(1 < x > 5)
```

```text
error[E0304]: cannot apply `>` to `boolean` and `integer`
  --> main.av:2:7
   |
 2 | print(1 < x > 5)
   |       ^^^^^^^^^ invalid operands
   |       ----- this is a `boolean`
   |               - this is an `integer`
   |
   = help: a chained comparison uses only `<` and `<=`, or only `>` and `>=` (`0 <= x < n`); write anything else with `&&`
```

**`=` instead of `==`.** `if (x = 5)` is an assignment, not a comparison, and is reported as an
error.

See also: [control flow](control-flow.md), [operators](operators.md), [null](null.md).
