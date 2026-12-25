# Operators

> **In short.** This page lists every operator: what it does, what types it takes, and which
> operators are applied first when several appear together (*precedence*). Both sides of an
> arithmetic, comparison or bit operator must have the same type; the one thing that converts on
> its own is a whole number next to a `number`. Your own types can have operators
> (`operator +`, see [objects](objects-and-define.md#operators-of-your-own-operator)). When in
> doubt about the order, add parentheses.

**On this page**

- [All operators](#all-operators)
- [Precedence: which comes first](#precedence-which-comes-first)
- [Arithmetic](#arithmetic)
- [Comparison and logic](#comparison-and-logic)
- [Bit operators](#bit-operators)
- [Assignment operators](#assignment-operators)
- [Null operators](#null-operators)
- [Other operators](#other-operators)
- [Order of evaluation](#order-of-evaluation)
- [Line breaks and operators](#line-breaks-and-operators)
- [What Aevium does not have](#what-aevium-does-not-have)

## All operators

| Operator | Name | Example | Types | Page |
|---|---|---|---|---|
| `a + b` | add / join | `2 + 3`, `"a" + "b"` | numbers; strings | [numbers](numbers.md#arithmetic), [strings](strings.md#joining-and-comparing) |
| `a - b` | subtract | `5 - 2` | numbers | [numbers](numbers.md#arithmetic) |
| `a * b` | multiply | `5 * 2` | numbers | |
| `a / b` | divide | `7 / 2` is `3` | numbers | [division](numbers.md#division) |
| `a % b` | remainder | `7 % 2` is `1` | numbers | [remainder](numbers.md#remainder-) |
| `a ** b` | power | `2 ** 10` | `integer`, `number` | [power](numbers.md#power-) |
| `-a` | minus | `-x` | numbers | |
| `a == b`, `a === b` | equal | `x == 1` | any two values of one type (arrays and `value class` objects by content; a `class` by identity unless it has `operator ==`); `==` also numbers of two types, by value | [comparisons](booleans-and-conditions.md#comparisons), [objects](objects-and-define.md#objects-are-shared-not-copied) |
| `a != b`, `a !== b` | not equal | | | |
| `a < b`, `<=`, `>`, `>=` | ordering | `x < 10` | numbers, strings | |
| `a && b` | and | | `boolean` | [booleans](booleans-and-conditions.md#combining---) |
| `a \|\| b` | or | | `boolean` | |
| `!a` | not | | `boolean` | |
| `a & b` | bit and | `x & 0xFF` | whole numbers | [bits](#bit-operators) |
| `a \| b` | bit or | | whole numbers | |
| `a ^ b` | bit exclusive or | | whole numbers | |
| `~a` | bit not | `~0` is `-1` | whole numbers | |
| `a << n` | shift left | `1 << 4` is `16` | whole numbers | |
| `a >> n` | shift right, keeping the sign | `-16 >> 2` is `-4` | whole numbers | |
| `a >>> n` | shift right, filling with zeros | | whole numbers | |
| `a ?? b` | `a`, or `b` when `a` is null | `name ?? "?"` | `T \|\| null` and `T` | [null](null.md#a-fallback-) |
| `a?.b`, `a?.m()` | field or method, or null | `node?.next` | `T \|\| null` | [null](null.md#reaching-through-) |
| `c ? a : b` | choose | `n > 0 ? "+" : "-"` | `boolean`, then two of one type | [booleans](booleans-and-conditions.md#choosing-a-value--) |
| `x?` | the value, or pass the error up | `integer(s)?` | `T \|\| Error` | [errors](errors.md#errors-as-values-t--error) |
| `x else y` | the value, or `y` for an error | `parse(s) else 0` | `T \|\| Error` and `T` | [errors](errors.md#errors-as-values-t--error) |
| `x \|> f(y)` | pipe: `f(x, y)` | `5 \|> add(3)` | any | [functions](functions.md#the-pipe-) |
| `a..b`, `a..=b` | range | `0..10` | `integer` | [ranges](ranges.md) |
| `x is T`, `!(x is T)` | type test | `s is Circle` | | [type tests](type-tests.md) |
| `=` | assign | `x = 5` | | [variables](variables-and-constants.md#changing-a-variable-assignment) |
| `+= -= *= /= %=` | change and assign | `x += 1` | as the operator | [short forms](variables-and-constants.md#short-forms---and-friends) |
| `&= \|= ^= <<= >>= >>>=` | change bits and assign | `flags \|= 4` | whole numbers | |
| `??= \|\|= &&= **=` | assign unless / only if, power | `name ??= "none"` | as the operator | [short forms](variables-and-constants.md#short-forms---and-friends) |
| `x++`, `x--` | add / subtract one | `count++` | numbers | |
| `a[i]` | index | `xs[0]`, `s[0]`, `m["a"]` | arrays, strings, maps | [arrays](arrays.md#reading-and-changing-items), [maps](maps.md#reading-and-writing-with-mkey) |
| `a.b`, `a.m()` | field, method | `p.x`, `xs.push(1)` | | |
| `f(x)` | call | | functions | [functions](functions.md) |
| `new T(...)` | construct | `new Account("Ada")` | classes, `Map`, `Set`, `Error` | [classes](classes.md#constructors) |
| `await x` | wait for a promise | | JS values | [functions](functions.md#await) |
| `x!` | `x`, known not to be null | `name!` | `T \|\| null` | [null](null.md#surely-not-null-x) |
| `x as T` | `x` checked to be a `T` | `v as integer` | as for `is` | [type tests](type-tests.md#as-the-checked-cast) |
| `typeof x` | the name of the kind | `typeof 3` is `"number"` | any | [type tests](type-tests.md#typeof-the-name-of-the-kind) |
| `...xs` | spread: put in all items | `[0, ...xs]`, `f(...xs)` | arrays; maps inside `{ }` | [arrays](arrays.md#writing-an-array) |

## Precedence: which comes first

From the tightest (applied first) to the loosest. Operators on the same line have the same
precedence and are applied left to right, except `**`, which groups from the right.

| Level | Operators |
|---|---|
| 1 | `a.b`, `a?.b`, `a[i]`, `f(x)` (after a value) |
| 2 | `**` (right to left: `2 ** 3 ** 2` is `2 ** 9`) |
| 3 | prefix `-`, `!`, `~`, `await`, `typeof` (so `-2 ** 2` is `-(2 ** 2)`, `-4`) |
| 4 | `*` `/` `%` |
| 5 | `+` `-` |
| 6 | `<<` `>>` `>>>` |
| 7 | `&` |
| 8 | `^` |
| 9 | `\|` |
| 10 | `..` `..=` |
| 11 | `<` `<=` `>` `>=` `is` |
| 12 | `==` `!=` |
| 13 | `&&` |
| 14 | `\|\|`, `??` |
| 15 | `? :` |
| 16 | `\|>` |
| 17 | `else` (after a value: `parse(s) else 0`) |

`x?` (pass the error up) is written right after a value, like `x!`, at level 1. A `?` followed by
a value is the choice `c ? a : b`; `?` at the end of a line is the choice when a value and `:`
follow on the next lines, and the pass-up otherwise.

Assignment (`=`, `+=`, ...) and `++` / `--` are statements, not operators inside expressions.

Two differences from C and JavaScript:

- **Bit operators come before comparisons.** `x & 1 == 0` means `(x & 1) == 0`, as you would
  expect (in C it means `x & (1 == 0)`).
- `??` has the same level as `||`.

```aevium
print(2 + 3 * 4, 2 ** 3 ** 2, -2 ** 2, 6 & 3 == 2, 1 + 2 << 1)
print(true || false && false, !true == false, 10 - 2 - 3)
```

```text
14 512 -4 true 6
true true 5
```

## Arithmetic

See [numbers](numbers.md) for the details: whole-number division drops the fraction (or not, with
exact division), `%` keeps the sign of the left side, `**` on integers rejects negative exponents,
results wrap around on overflow, and division by zero stops the program for whole numbers.
`+` on two strings joins them; `+` between a string and anything else is an error.

## Comparison and logic

See [booleans and conditions](booleans-and-conditions.md): `==` compares arrays, maps, sets,
tuples, enum values and `value class` objects by their contents, and objects of a plain `class`
by identity, `&&` and `||` do not look at their right side when the left side decides, there is no
truthiness, and `<` / `<=` (or `>` / `>=`) can be chained: `0 <= x < 10` means `0 <= x && x < 10`.

## Bit operators

`&`, `|`, `^`, `~`, `<<`, `>>`, `>>>` work on every whole-number type, with both sides of the same
type (a number written in the program adapts). They treat the number as its pattern of bits.

- `>>` keeps the sign of signed types (it copies the top bit); `>>>` always fills with zeros. On
  unsigned types they are the same.
- A shift count uses only the low bits the type's width needs: a `u8` shifts by 0 to 7, an
  `integer` by 0 to 63. A larger count wraps: `u8(1) << 8` is `1`, not `0` and not `256`, and
  `1 << 64` on an `integer` is `1`. (Coming from JavaScript: JavaScript wraps only at 32 bits, so
  the result differs for the smaller types.) Shifting never widens the type: for the wide
  result, convert to a wider type first, as in `u16(x) << 8` (see the second example below).
- On booleans they are errors: use `&&`, `||`, `!=`.
- `internal.bits` has the same operations as functions, plus counting and rotating bits
  ([internal.bits](internal-bits.md)).

```aevium
const flags: u8 = 0b1100_1010
print(flags & 0x0F, flags | 1, flags ^ 0xFF, ~flags, flags << 1, flags >> 3)
print(1 << 40, -16 >> 2, -16 >>> 60, 0xFF00 >> 8)
const x: u8 = 0b1000_0001
print(x >> 1, i8(x) >> 1, i8(x) >>> 1)
```

```text
10 203 53 53 148 25
1099511627776 -4 15 255
64 -64 64
```

Shift counts wrap at the width of the left side, and the bits shifted out of a sized type are
lost. Convert to a wider type first to keep them:

```aevium
const one: u8 = 1
const high: u8 = 0xF0
print(one << 8, one << 9)
print(u16(one) << 8, integer(one) << 8)
print(high << 4, u16(high) << 4)
```

```text
1 2
256 256
0 3840
```

## Assignment operators

`=` stores a value in a `let` variable, an array item or a field. `x op= y` is `x = x op y` for
`+ - * / %` and the bit operators; `x++` and `x--` add or subtract one. `x ??= y`, `x ||= y`,
`x &&= y` and `x **= y` are `x = x ?? y` and so on; the place on the left (a variable, a field or an
item) is written twice, so it may not contain a call (E0321). They are statements: they
cannot be used inside an expression, and there is no `++x`. See
[variables](variables-and-constants.md#short-forms---and-friends).

## Null operators

`a ?? b` gives `b` when `a` is `null` (and does not work `b` out otherwise); `a?.b` gives `null`
when `a` is `null` instead of reading `b`. See [null](null.md).

## Other operators

- `c ? a : b`: [booleans](booleans-and-conditions.md#choosing-a-value--).
- `x |> f(y)` means `f(x, y)`; `x |> f` means `f(x)`: [functions](functions.md#the-pipe-).
- `a..b`, `a..=b`: [ranges](ranges.md).
- `x is T`: [type tests](type-tests.md).

## Order of evaluation

Operands are worked out from left to right, on every target: the sides of an operator, the
arguments of a call in the order they are written (also named ones: `f(b: next(), a: next())`
gives `b` 1 and `a` 2; then the defaults of the parameters left out), array elements, the fields
of `Point { ... }` in the order they are written (then the defaults of the fields left out), and
the parts of a `${...}` string. With `next()` counting 1, 2, ..., `f(next(), next())` is
`f(1, 2)`. `&&`, `||`, `??`, `?.` and `? :` skip parts that are not needed (and the named
arguments of `a?.m(...)` are worked out in parameter order).

In `xs[i()] += f()`, the target's parts come first, once each (`xs`, then `i()`), then `f()`;
then the element is read, combined and written. So in `x += f()`, `f()` runs first and `x` is
read after it. `print(...)` evaluates all its arguments and then shows them, so an array shows as
it is after a later argument changed it. The full rule is in [LANGUAGE.md](../LANGUAGE.md), section 4.

## Line breaks and operators

A line that ends with an operator continues on the next line. But a line that **starts** with
`-` begins a new statement (so that `-x` on its own line is not glued to the line before); when
such a line only computes a value that nobody uses, the compiler warns (W0005). Put the operator
at the end of the line when breaking a long subtraction:

```aevium
const a = 10
const wrong = a
    - 3                 // a separate statement: `wrong` is 10
const right = a -
    3
print(wrong, right)
```

```text
10 7
```

## What Aevium does not have

Aevium has no ... yet: operators of your own for `&&`, `||`, `!`, `??` and the bit operators
(`+`, `-`, `*`, `/`, `%`, `**`, `==`, `<`, `[]` and unary `-` can be given with `operator`);
prefix `++x`; the comma operator; `instanceof` (use `is`); `in` as an operator (use `includes` /
`has`); spread `...` into ordinary parameters (it works into a rest parameter); integer division
as an operator (use `div(a, b)`).

See also: [numbers](numbers.md), [booleans](booleans-and-conditions.md), [null](null.md),
[built-in functions](builtins.md).
