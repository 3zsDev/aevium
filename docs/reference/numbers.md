# Numbers

> **In short.** `integer` holds whole numbers (64 bits: up to about 9.2 quintillion either way);
> `number` holds numbers with a fraction (64-bit floating point, about 15-16 correct digits).
> Sized types (`u8`, `i32`, `f32`, ...) exist for when the exact size matters. A whole number
> becomes a `number` by itself where one is expected. Otherwise types do not mix: convert with the
> type's name, `number(n)`, `integer(x)`, `u8(x)`. `7 / 2` is `3`
> for whole numbers (unless the file chooses exact division); dividing a whole number by zero
> stops the program. Whole numbers that get too big wrap around.

**On this page**

- [The number types](#the-number-types)
- [Writing numbers](#writing-numbers)
- [Arithmetic](#arithmetic)
- [Division](#division)
- [Remainder `%`](#remainder-)
- [Power `**`](#power-)
- [Comparing numbers](#comparing-numbers)
- [`integer` in detail: range and overflow](#integer-in-detail-range-and-overflow)
- [`number` in detail: precision, infinity, NaN](#number-in-detail-precision-infinity-nan)
- [How numbers are printed](#how-numbers-are-printed)
- [Sized number types](#sized-number-types)
- [Conversions](#conversions)
- [Text to number](#text-to-number)
- [Rounding and other number functions](#rounding-and-other-number-functions)
- [Formatting numbers as text](#formatting-numbers-as-text)
- [Number settings: exact division, single floats](#number-settings-exact-division-single-floats)
- [Coming from TypeScript: where results differ](#coming-from-typescript-where-results-differ)
- [Differences between targets](#differences-between-targets)
- [What Aevium does not have yet](#what-aevium-does-not-have-yet)
- [Common mistakes](#common-mistakes)

## The number types

| Type | Holds | Range |
|---|---|---|
| `integer` | whole numbers, 64 bits, signed | -9223372036854775808 to 9223372036854775807 |
| `number` | numbers with a fraction, 64 bits | about ±1.8 × 10^308, 15-16 digits exact |
| `i8` | whole, 8 bits, signed | -128 to 127 |
| `i16` | whole, 16 bits, signed | -32768 to 32767 |
| `i32` | whole, 32 bits, signed | -2147483648 to 2147483647 |
| `u8` | whole, 8 bits, unsigned (never negative) | 0 to 255 |
| `u16` | whole, 16 bits, unsigned | 0 to 65535 |
| `u32` | whole, 32 bits, unsigned | 0 to 4294967295 |
| `u64` | whole, 64 bits, unsigned | 0 to 18446744073709551615 |
| `f32` (also written `single`) | numbers with a fraction, 32 bits | about ±3.4 × 10^38, about 7 digits exact |

Use `integer` for counting and `number` for measuring. The sized types are for files, network
messages, hardware and very large arrays, where the exact number of bytes matters; see
[sized number types](#sized-number-types).

Whole numbers of any size are the type `bigint`, written `123n` (no import; [internal.bigint](internal-bigint.md#literals-and-the-bigint-type)): it never mixes with `integer` or `number` without `bigint(x)` / `integer(b)`.

## Writing numbers

| Written | Type | Value |
|---|---|---|
| `42`, `-7`, `0` | `integer` | |
| `1_000_000` | `integer` | one million (`_` between digits is ignored; see [digit separators](#digit-separators)) |
| `0xFF`, `0xff` | `integer` | 255 (hexadecimal: base 16) |
| `0b1010` | `integer` | 10 (binary: base 2) |
| `0o17`, `0o755` | `integer` | 15, 493 (octal: base 8) |
| `1.5`, `2.0`, `-0.25` | `number` | |
| `1e3`, `1E3`, `2.5e-3` | `number` | 1000.0, 1000.0, 0.0025 (`e` means "times 10 to the power") |

```aevium
print(42, 1_000_000, 0xFF, 0b1010, 0o17, 0x7FFF_FFFF)
print(1.5, 2.0, 1e3, 2.5e-3, 6.02e23)
```

```text
42 1000000 255 10 15 2147483647
1.5 2.0 1000.0 0.0025 6.02e+23
```

### Digit separators

A `_` may stand between two digits of any number, to make it easier to read: `10_000`, `1_000.000_5`,
`2e1_0`, `0xFF_FF`, `0b1010_0101`, `0o7_55`, `1_000n`. It does not change the value. It must have a
digit on both sides: `1__000`, `10_`, `0x_FF`, `1_.5`, `1._5` and `1_e3` are error E0005 (`_10` is a
name, not a number). `av fmt` can write the separators for you (`number_separators` under `[format]`
in [config.avc](projects-and-settings.md#configavc-the-language-settings)), and the editor can show them
as grey text without changing the file.

```aevium
print(10_000 + 2_500, 0xFF_FF)   // 12500 65535
```

- A number with a point needs digits on both sides: write `0.5`, not `.5` (error E0100), and
  `2.0`, not `2.` (which is read as the start of a method call).
- Octal is written `0o17` (letter o); a leading zero alone (`017`) is still the decimal 17.
- `-7` is the minus operator applied to `7`.
- A whole number too large for 64 bits is error E0005 ("integer literal is too large"); write it
  as a `number` (`1e20`) or, for a `u64`, in hexadecimal.
- Hexadecimal, octal and binary numbers may use all 64 bits: they are bit patterns. Used as an
  `integer`, one with the top bit set is negative (`0xFFFF_FFFF_FFFF_FFFF` is `-1`); used as a
  `u64`, it keeps its value (`const m: u64 = 0xFF00FF00FF00FF00`).
- A number written in the program takes the type it is used as: with `let x: number = 2`, the `2`
  is `2.0`; with `const b: u8 = 200`, `200` is a `u8`; next to a `u8` variable, `1` is a `u8`.
  See [types](types.md#how-types-are-worked-out).

## Arithmetic

| Operator | Meaning | Example | Result |
|---|---|---|---|
| `+` | add | `7 + 2` | `9` |
| `-` | subtract | `7 - 2` | `5` |
| `*` | multiply | `7 * 2` | `14` |
| `/` | divide | `7 / 2` | `3` (see [division](#division)) |
| `%` | remainder | `7 % 2` | `1` |
| `**` | power | `7 ** 2` | `49` |
| `-x` | minus | `-(3 - 5)` | `2` |

Both sides have the same type: `integer` with `integer`, `number` with `number`, `u8` with
`u8`, and the result has that type too. The one mix that works by itself: an `integer` (or a sized
whole number of up to 32 bits) with a `number` gives a `number`, see
[whole numbers where a `number` is expected](#whole-numbers-where-a-number-is-expected).
`*`, `/`, `%` come before `+` and `-`; `**` comes before
those and groups from the right (`2 ** 3 ** 2` is `2 ** 9`, 512); and `-2 ** 2` is `-(2 ** 2)`,
`-4`. Use parentheses when in doubt. The full order is in [operators](operators.md).

```aevium
print(2 + 3 * 4, (2 + 3) * 4, 2 ** 3 ** 2, -2 ** 2, (-2) ** 2)
print(1.5 * 4.0, 10.0 - 0.5, 7 * 2 - 1)
```

```text
14 20 512 -4 4
6.0 9.5 13
```

## Division

**Two whole numbers:** `/` drops the fraction, rounding toward zero. `7 / 2` is `3` and `-7 / 2`
is `-3` (not -4). This is the default; a project or file can choose exact division instead (see
[number settings](#number-settings-exact-division-single-floats)).

**Two `number`s:** `/` gives the exact result as far as a `number` can hold it: `7.0 / 2.0` is
`3.5`.

**To keep the fraction of two whole numbers**, convert them first:
`number(a) / number(b)`.

**`div(a, b)`** is whole-number division by name: it drops the fraction (toward zero) whatever
the file's division setting is. Both sides must be whole numbers of the same type; for
`number`s it is an error (use `integer(a / b)`).

```aevium
const a = 7
const b = 2
print(a / b, -a / b, div(a, b), div(-a, b))
print(number(a) / number(b), 7.0 / 2.0, 1.0 / 3.0)
```

```text
3 -3 3 -3
3.5 3.5 0.3333333333333333
```

**Dividing by zero.**

- A whole number divided by zero (`/`, `div` or `%`) stops the program: `attempt to divide by
  zero`, or for `%`, `attempt to calculate the remainder with a divisor of zero`. Like other
  errors while running, it can be caught with `try` ([errors](errors.md)).
- A `number` divided by zero does not stop: `1.0 / 0.0` is `inf`, `-1.0 / 0.0` is `-inf`, and
  `0.0 / 0.0` is `nan` ("not a number"). See [below](#number-in-detail-precision-infinity-nan).

```aevium
try {
    const zero = 0
    print(10 / zero)
} catch (e) {
    print(e.message)
}
print(1.0 / 0.0, -1.0 / 0.0, 0.0 / 0.0)
```

```text
attempt to divide by zero
inf -inf nan
```

## Remainder `%`

`a % b` is what is left after dividing `a` by `b` as whole numbers. The result has the **sign of
`a`** (the left side): `-7 % 3` is `-1`, `7 % -3` is `1`. So `n % 2 == 1` is false for negative
odd numbers; test oddness with `n % 2 != 0`. `%` also works on `number`s (`7.5 % 2.0` is `1.5`).

```aevium
print(7 % 3, -7 % 3, 7 % -3, -7 % -3, 7.5 % 2.0, -7 % 2 != 0)
```

```text
1 -1 1 -1 1.5 true
```

For a remainder that is never negative (as on a clock), write `((a % n) + n) % n`.

## Power `**`

`a ** b` is `a` multiplied by itself `b` times.

- On `integer`s the result is an `integer`; `0 ** 0` is `1`. A negative exponent stops the
  program (`cannot raise an integer to a negative power (-1)`): the result would not be whole.
  A result too large for 64 bits wraps around like other `integer` arithmetic.
- On `number`s it works for any exponent, including fractions (`2.0 ** 0.5` is the square root of
  2) and negative ones.
- `**` works on `integer` and `number` only, not on the sized types. `Math.pow(a, b)` of two
  whole numbers is `a ** b`; with a `number` among them it gives a `number`.

```aevium
print(2 ** 10, 3 ** 0, 0 ** 0, (-2) ** 3)
print(2.0 ** 0.5, 2.0 ** -1.0, 10.0 ** 3.0, Math.pow(2, 8))
```

```text
1024 1 1 -8
1.4142135623730951 0.5 1000.0 256
```

## Comparing numbers

`==`, `!=`, `<`, `<=`, `>`, `>=` compare two numbers and give a `boolean`. A number written in
the program adapts as usual, so `1 == 1.0` is `true`. An `integer` can be compared with a
`number`: the whole number is taken as a `number`.

Numbers with a fraction are often not exactly what they look like (see the next section), so do
not compare them with `==` after calculating; compare the difference with a small tolerance:

```aevium
print(0.1 + 0.2 == 0.3, Math.abs((0.1 + 0.2) - 0.3) < 1e-9)
```

```text
false true
```

`nan` is not equal to anything, not even itself: `x != x` is `true` exactly when `x` is `nan`
(or use `Math.isNan(x)`).

## `integer` in detail: range and overflow

An `integer` is a whole number from -9223372036854775808 to 9223372036854775807 (−2^63 to
2^63−1). When a result does not fit, it **wraps around**: going past the largest value continues
from the smallest, as a car's odometer goes from 999999 to 000000. No error is reported. That
includes `-x`, `Math.abs(x)` and `x / -1` of the smallest one, which stay the smallest.

```aevium
const largest = 9223372036854775807
print(largest + 1)
print(-largest - 2)
print(3037000500 * 3037000500)
```

```text
-9223372036854775808
9223372036854775807
-9223372036709301616
```

On the JS and wasm targets this is different: there an `integer` is exact only up to 2^53
(9007199254740992), and larger results are rounded instead of wrapping (`largest + 1` prints
`9223372036854776000`). See [targets](targets.md). If your values can get that large, check
before calculating, or use `number`.

Whole numbers of unlimited size are the type `bigint`, written `123n` (no import; see [internal.bigint](internal-bigint.md#literals-and-the-bigint-type)): `2n ** 100n` is `1267650600228229401496703205376`.

## `number` in detail: precision, infinity, NaN

A `number` is a 64-bit floating-point number (the "double" of other languages). It holds about
15 to 16 significant digits. Most decimal fractions cannot be stored exactly, because the computer
stores numbers in binary, just as 1/3 cannot be written exactly in decimal:

```aevium
print(0.1 + 0.2, 1.0 / 3.0 * 3.0, 100.0 / 3.0)
print(9007199254740993.0, 12345678901234567890.0)
```

```text
0.30000000000000004 1.0 33.333333333333336
9007199254740992.0 12345678901234567168.0
```

For money, count whole cents with `integer`s instead.

Three special values exist:

| Value | Printed | Comes from |
|---|---|---|
| infinity | `inf` | `1.0 / 0.0`, a result too large (`1e300 * 1e10`), `Math.INFINITY` |
| minus infinity | `-inf` | `-1.0 / 0.0` |
| not a number | `nan` | `0.0 / 0.0`, `Math.sqrt(-1.0)`, `Math.NAN` |

There is also `-0.0`, which prints as `-0.0` and is equal to `0.0`. `Math.isNan(x)` and
`Math.isFinite(x)` test for the special values ([Math](internal-math.md)).

## How numbers are printed

- An `integer` prints its digits: `42`, `-7`.
- A `number` always shows a decimal point, even when whole, so that you can tell the two types
  apart: `3.0`, `-0.5`.
- A `number` is printed with the fewest digits that read back as exactly the same value:
  `0.1` prints as `0.1`, not `0.1000000000000000055511151231257827`.
- Very large and very small `number`s use the `e` form: from `1e21` up, and below `0.000001`
  (`1e-7`). In between, all digits are written out.

```aevium
print(3, 3.0, 0.1, 1e20, 1e21, 0.000001, 0.0000001, 1.5e-10)
```

```text
3 3.0 0.1 100000000000000000000.0 1e+21 0.000001 1e-7 1.5e-10
```

To choose the number of digits after the point, use `text.format(x, digits)`; see
[formatting](#formatting-numbers-as-text).

<a id="sized-number-types"></a>

## Sized number types

`i8`, `i16`, `i32`, `u8`, `u16`, `u32`, `u64` and `f32` hold numbers of an exact size (8, 16,
32 or 64 bits; `i` means signed, `u` unsigned). They behave like `integer` and `number` with
these rules:

- **A value is always in the type's range.** A number written in the program that does not fit is
  error E0373. (Exception: a `u64` above 9223372036854775807 must be written in hexadecimal,
  `0xFFFF_FFFF_FFFF_FFFF`.)
- **Arithmetic wraps around at the type's size**, as the machine does: for a `u8`, 250 + 10 is 4;
  for an `i8`, 127 + 1 is -128; `0 - 1` as a `u64` is 18446744073709551615.
- **Nothing mixes on its own**, except that the whole-number types of up to 32 bits become a
  `number` where one is expected (below). `a + b` needs both sides of the same type; convert with
  the type's name. A number written in the program adapts: in `b + 1` with `b: u8`, `1` is a `u8`.
  So does a top-level `const` whose value is a whole number written out (`const LIMIT = 4`):
  `b + LIMIT` is a `u8`, and `const x: u8 = LIMIT` is fine (E0373 when it does not fit). A
  variable never adapts.
- **Division of sized whole numbers** drops the fraction like `integer` division (or is exact
  with exact division).
- **`usize`** is an unsigned number the size of the machine's pointers, for C declarations
  ([low-level](low-level.md)): 64 bits on 64-bit systems, 32 on 32-bit ones in native code
  (C `uintptr_t`). On the interpreter, JS and wasm it is held like a `u64`. `usize(x)` converts
  to it, `integer(n)` back.

```aevium
const a: u8 = 250
print(a + 10, a * 2, -a)
let c: i8 = 127
c += 1
print(c)
const zero: u64 = 0
print(zero - 1)
const b: u8 = 200
print(b / 3, b % 7, integer(b) * 1000)
const third: f32 = 1.0
print(third / 3.0, number(third / 3.0))
```

```text
4 244 6
-128
18446744073709551615
66 4 200000
0.33333334 0.3333333432674408
```

The last line shows the precision of an `f32`: about 7 digits. Converted to a `number`, the extra
digits show what the `f32` really holds.

**What sized types cannot do yet:** `**` (convert to `integer` or `number` first); be keys of a
`Map` or items of a `Set`; be filled in by a typed `json.parse`; `min()` / `max()` of an array of
them (use `reduce`); `sum()` of a `u64[]`. The `sum()` of other sized whole numbers is an
`integer`, so it does not wrap. The bit operators work on them ([operators](operators.md)).

In native code each sized type takes exactly its size in memory, which is what makes them useful
for file formats and hardware (see [low-level](low-level.md)).

### Checked overflow

Wrapping around is what the machine does, and what checksums and hashes want. Where a result that
does not fit is a mistake, a project can ask for it to stop the program instead:
`overflow = "check"` under `[language]` in `control/config.avc`, or the line
`"use checked overflow"` at the top of one file (`"use wrapping overflow"` turns it off for one
file). Then `+`, `-`, `*`, `/` and unary `-` on the sized whole numbers (`i8` ... `u64`), and
`+=`, `++` and the other short forms, stop with a message that shows the operation:

```aevium fails
"use checked overflow"

let level: u8 = 250
level += 5
print(level)
level += 10
print(level)
```

```text
255

panic: integer overflow: 255 + 10 does not fit in u8
 --> main.av:6:1
   |
 6 | level += 10
   | ^^^^^

stack trace (most recent call first):
    0: <top level>      at main.av:6:1
```

- The message is the same on every target, and the error can be caught with `try` like any
  other panic.
- `integer` itself is not affected: it is 64 bits wide in the interpreter and in native code,
  but exact only up to 2^53 in JavaScript ([integer in detail](#integer-in-detail-range-and-overflow)).
- The bit operators (`&`, `|`, `^`, `~`, `<<`, `>>`, `>>>`) and conversions such as `u8(300)`
  never check: they work on bits. A shift count wraps at the width of the left side: `u8(1) << 8`
  is `1`, where JavaScript's `1 << 8` is 256. For the wide result convert
  first: `u16(x) << 8` ([operators](operators.md#bit-operators)).
- `/` overflows only for `MIN / -1` of a signed type (`i8(-128) / -1`); dividing by zero stops the
  program whatever the setting is.

## Conversions

The name of a number type, used like a function, converts to that type:

| Call | From | Result |
|---|---|---|
| `integer(x)` | `number` | the whole part: the fraction is dropped toward zero (`integer(-3.99)` is `-3`) |
| `integer(x)` | a sized whole number | the same value |
| `integer(s)` | `string` | the number written in the text ([text to number](#text-to-number)) |
| `number(x)` | `integer` or sized | the same value as a `number` (rounded above 2^53) |
| `number(s)` | `string` | the number written in the text |
| `u8(x)`, `i32(x)`, ... | any whole number | the lowest 8, 32, ... bits: `u8(300)` is `44`, `u8(-1)` is `255`, `i8(200)` is `-56` |
| `u8(x)`, ... | `number` | the fraction is dropped first, then the low bits are kept (`inf` and `nan` give 0) |
| `f32(x)` | `number` or whole | the nearest 32-bit value |
| `number(b)` | `bigint` | the nearest `number` |
| `string(x)` | any | the text `print` would show: `string(2.0)` is `"2.0"` |

```aevium
print(integer(3.99), integer(-3.99), number(7), u8(300), u8(-1), i8(200), i32(4294967297))
print(integer(Math.round(2.5)), string(1.5) + "!", f32(0.1))
```

```text
3 -3 7.0 44 255 -56 1
3 1.5! 0.1
```

A `number` too large for an `integer` (or `inf`, or `nan`) stops the program in
`integer(...)`: `cannot convert this number to an integer (not finite or out of range)`.

### Whole numbers where a `number` is expected

Since language 0.4 an `integer` value, or a literal such as `1`, can be used wherever a `number`
is expected: a variable or field declared `number`, a `number` parameter or result, the items of
a `number[]`, and next to a `number` in arithmetic and comparisons (`count * price` is a
`number`). It is converted as by `number(...)`, which is exact up to 2^53. The sized whole numbers
of up to 32 bits (`i8` ... `i32`, `u8` ... `u32`) convert the same way; `u64` does not (it may not
fit exactly), and neither does `f32`. The other direction, `number` to `integer`, is always
written out (`integer(x)`, `integer(Math.round(x))`), because it drops the fraction.

```aevium
function area(w: number, h: number): number => w * h

const count = 3
const price = 2.5
const small: i32 = 4
const total: number = count
print(count * price, area(count, 2), total, [1, count, 2.5], small < 4.5)
print(Math.max(count, 0.5), Math.sqrt(count + 1))
```

```text
7.5 6.0 3.0 [1.0, 3.0, 2.5] true
3.0 2.0
```

- What is converted is a whole number's *value*: in `const half: number = n / 2` (with `n` an
  `integer`), `n / 2` is a division of two whole numbers as always, and its result is converted
  (7 gives `3.0`; write `n / 2.0` for `3.5`, or use [exact division](#division)). Numbers written
  in the program adapt before anything is computed, as they always did: `const h: number = 7 / 2`
  is `3.5`.
- `Math.min(a, b)` / `Math.max(a, b)` with a whole number and a `number` give a `number`.
- In a generic function, `T` is taken from the first argument that decides it: `f(1.5, n)` makes
  `T` a `number` and converts `n`; `f(n, 1.5)` makes it an `integer`, and `1.5` is then an error.
- An `if` whose branches give an `integer` and a `number` converts only where the
  result is expected to be a `number` (`const x: number = if (...) { n } else { 0.5 }`).

<a id="text-to-number"></a>

## Text to number

`integer(text)` and `number(text)` read a number from a string. Spaces around it are ignored. If
the text is not a number, the program stops with `cannot parse "..." as an integer` (or `as a
number`); catch it with `try` when the text comes from a user or a file.

| Text | `integer(text)` | `number(text)` |
|---|---|---|
| `"42"`, `" 42 "`, `"+42"`, `"007"` | 42, 42, 42, 7 | 42.0, ... |
| `"-0"` | 0 | -0.0 |
| `"1.5"`, `"1e3"` | error | 1.5, 1000.0 |
| `".5"`, `"5."` | error | 0.5, 5.0 |
| `"1_000"`, `""`, `"abc"` | error | error |
| `"0x10"` | error | error |
| `"inf"`, `"nan"`, `"Infinity"` (any capitals, with a sign) | error | inf, nan, inf |
| `"9223372036854775808"` (too large) | error | 9223372036854775808.0 |

Every target reads text the same way.

```aevium
function readAge(s: string): integer {
    try {
        return integer(s)
    } catch (e) {
        print(e.message)
        return -1
    }
}
print(readAge(" 36 "), readAge("+5"), readAge("1.5"), readAge("thirty"))
```

```text
cannot parse "1.5" as an integer
cannot parse "thirty" as an integer
36 5 -1 -1
```

For other bases, `text.fromBase("ff", 16)` and `text.fromHex(...)`
([internal.text](internal-text.md)).

## Rounding and other number functions

`Math` is a global, as in JavaScript ([Math](internal-math.md)):

| Function | Gives | Notes |
|---|---|---|
| `Math.round(x)` | nearest whole number, as a `number` | halves go away from zero: `Math.round(2.5)` is `3.0`, `Math.round(-2.5)` is `-3.0` |
| `Math.floor(x)` | the whole number at or below, as a `number` | `Math.floor(-1.5)` is `-2.0` |
| `Math.ceil(x)` | the whole number at or above, as a `number` | `Math.ceil(-1.5)` is `-1.0` |
| `Math.abs(x)` | the value without its sign | keeps the type: `Math.abs(-5)` is `5`, `Math.abs(-2.5)` is `2.5` |
| `Math.min(a, b)`, `Math.max(a, b)` | the smaller / larger | keeps the type: `Math.max(3, 9)` is `9` |
| `Math.pow(a, b)` | `a` to the power `b` | whole numbers give a whole number (like `**`), otherwise a `number` |
| `Math.sqrt(x)` | square root, as a `number` | `Math.sqrt(-1.0)` is `nan` |
| `div(a, b)` | whole-number division (built in) | see [division](#division) |

`Math.round`, `Math.floor` and `Math.ceil` give a `number`; wrap them in `integer(...)` for an
`integer`. They also accept an `integer` (`Math.round(3)` is `3.0`).

```aevium
print(Math.round(2.5), Math.round(-2.5), Math.floor(-1.5), Math.ceil(-1.5), integer(Math.round(9.5)))
print(Math.abs(-5), Math.abs(-2.5), Math.min(3, 9), Math.max(2.5, 1.0), Math.pow(2, 10), Math.sqrt(16.0))
```

```text
3.0 -3.0 -2.0 -1.0 10
5 2.5 3 2.5 1024 4.0
```

[Math](internal-math.md) has the rest: `trunc`, `sign`, `clamp`, `hypot`, logarithms,
trigonometry, `gcd`, `lcm`, `powMod` and the constants `PI`, `E`, `TAU`.

## Formatting numbers as text

- `string(x)` and `${x}` give the same text as `print`.
- `x.toFixed(digits)` is the same as `text.format(x, digits)`, written as in TypeScript (it works on a
  `number` and on an `integer`, with no import): `(3.14159).toFixed(2)` is `"3.14"`. The digits are
  those of JavaScript's `toFixed` on every target: the exact value of the stored number is rounded
  to `digits` places, a half going away from zero (`(2.5).toFixed(0)` is `"3"`, `(-2.5).toFixed(0)`
  is `"-3"`, `(1.45).toFixed(1)` is `"1.4"` because `1.45` is stored a little below). `digits` is
  0 to 20. `NaN` and infinity are written `nan`, `inf`, `-inf`, as `print` does. A number of
  1e21 or more is written with all its digits (JavaScript switches to exponent text there).
  `toPrecision` does not exist: use `toFixed`, or `text.format` after scaling.
- `text.format(x, digits)` writes `x` with exactly `digits` digits after the point, rounding
  halves away from zero: `text.format(3.14159, 2)` is `"3.14"`, `text.format(2.0, 0)` is `"2"`.
- `s.padStart(width)` lines numbers up in columns ([strings](strings.md#spadstartlength-fill-and-spadendlength-fill)).
- `text.toBase(255, 16)` is `"ff"`; `text.toHex(bytes)` writes bytes in hexadecimal.

```aevium
import * as text from internal.text

const price = 1234.5
print(text.format(price, 2), text.format(0.125, 2), text.format(-0.5, 0), text.format(5, 2))
print(`[${text.format(3.14159, 3).padStart(8)}]`, text.toBase(255, 16), text.toBase(5, 2))
```

```text
1234.50 0.13 -1 5.00
[   3.142] ff 101
```

Note `text.format(1.005, 2)` is `"1.00"`, not `"1.01"`: `1.005` is really stored as
1.00499999999999989...

```aevium
const total = 1234.5
print(total.toFixed(2), (0.125).toFixed(2), (-0.5).toFixed(0), (1.005).toFixed(2))
print(`[${(3.14159).toFixed(3).padStart(8)}]`, "7".padStart(3, "0"), "ab".padEnd(4, ".") + "|")
```

```text
1234.50 0.13 -1 1.00
[   3.142] 007 ab..|
```

## Number settings: exact division, single floats

Two settings change how numbers work in a file (see
[projects and settings](projects-and-settings.md) for where to put them):

**Exact division** (`division = "exact"`, or the line `"use exact division"`): `/` on two whole
numbers gives a `number` with the fraction: `7 / 2` is `3.5`. `div(a, b)` still gives whole
division. `%` does not change. Dividing a whole number by zero still stops the program. `x /= n`
on a whole-number variable becomes error E0391, because the result is not whole: write
`x = div(x, n)`.

```aevium
"use exact division"

print(7 / 2, -7 / 2, 6 / 3)
print(div(7, 2), div(-7, 2), 7 % 2)
const pages: u8 = 200
print(pages / 16, div(pages, 16))
```

```text
3.5 -3.5 2.0
3 -3 1
12.5 12
```

**Single floats** (`float = "single"`, or the line `"use single floats"`): a number written with
a fraction, like `0.1`, is an `f32` instead of a `number` where nothing else decides its type.
Where a `number` is expected (a variable declared `number`, a `number` parameter, next to a
`number`), it is still a `number`.

```aevium
"use single floats"

const x = 0.1                      // f32
const y: number = 0.1              // number
print(x + 0.2, y + 0.2, 1.0 / 3.0)
```

```text
0.3 0.30000000000000004 0.33333334
```

Settings belong to the file: a function from a file with exact division divides exactly even
when called from a file with whole division. The opposite lines (`"use whole division"`,
`"use double floats"`) turn a project setting off for one file.

## Coming from TypeScript: where results differ

Every row below was run: the result in Aevium, on the interpreter and in native code (the JS and
wasm targets differ only where the last column says so).

| Expression | TypeScript | Aevium | Note |
|---|---|---|---|
| `7 / 2` | `3.5` | `3` | whole numbers divide as whole numbers, toward zero (`-7 / 2` is `-3`); write `7.0 / 2.0` or `number(a) / number(b)` for `3.5` |
| `-7 % 3`, `7 % -3` | `-1`, `1` | `-1`, `1` | the same: the result has the sign of the left side |
| `9223372036854775807 + 1` | `9223372036854776000` (rounded) | `-9223372036854775808` | an `integer` is 64 bits and wraps; no error. On the JS and wasm targets it is rounded like TypeScript's number, exact only up to 2^53 |
| `u8(250) + u8(10)` | (no such type) | `4` | sized types wrap at their own size ([sized number types](#sized-number-types)) |
| `u8(1) << 8` | `256` | `1` | a shift count wraps at the width of the left side ([operators](operators.md#bit-operators)) |
| `integer(1e19)` | (no such type) | stops: `cannot convert this number to an integer (not finite or out of range)` | |
| `integer(2n ** 63n)` | `BigInt` has no limit | stops: `bigint: 9223372036854775808 does not fit in an integer` | `integer(big)` is exact for every value an `integer` holds (-2^63 up to 2^63 - 1); on the JS and wasm targets the limit is 2^53, where their numbers stop being exact; `bigint(n)` the other way works for every `integer` |

```aevium
try {
    print(integer(2n ** 63n))
} catch (e) {
    print(e.message)
}
print(integer(2n ** 52n), 7 / 2, -7 / 2, -7 % 3, 7 % -3, 7.0 / 2.0)
const largest = 9223372036854775807
print(largest + 1)
```

```text
bigint: 9223372036854775808 does not fit in an integer
4503599627370496 3 -3 -1 1 3.5
-9223372036854775808
```

## Differences between targets

| | Interpreter, own backends (`av build`) | JS / wasm | Native (through C) |
|---|---|---|---|
| `integer` beyond 2^53 | exact, wraps at 2^63 | rounded, does not wrap | exact, wraps at 2^63 |
| `u64` | exact | exact (held as a BigInt) | exact |
| an `f32` held in an `any`, printed | `0.1` | all digits (`0.10000000149011612`) | all digits |

Everything else is the same to the last bit on every target but Python: `+`, `-`, `*`, `/`, `%`, `**`, all functions of
[`Math`](internal-math.md#how-exact-the-results-are), reading a number from text and writing it. Python uses the functions of
its own `math` ([targets](targets.md#known-differences-between-targets)).

## What Aevium does not have yet

- Decimal numbers (exact decimal fractions), 128-bit integers.
- Number literals with a point but no digit on one side (`.5`, `2.`).
- Format patterns such as `"%8.2f"` (use `text.format` and `padStart`).

## Common mistakes

**Putting a `number` where an `integer` is wanted.** A whole number becomes a `number` by
itself, but not the other way round: that would drop the fraction without saying so.

```aevium fails
const price = 2.5
const count: integer = price * 2
```

```text
error[E0301]: mismatched types
  --> main.av:2:24
   |
 2 | const count: integer = price * 2
   |                        ^^^^^^^^^ expected `integer`, found `number`
   |              ------- expected because of this annotation
   |
   = help: convert it with `integer(...)` (truncates) or `integer(Math.round(...))`
```

Write `integer(price * 2)` (which drops the fraction), or `integer(Math.round(price * 2))` to round.

**Expecting a fraction from whole-number division.** `5 / 2` is `2`. Write `5.0 / 2.0`, or
`number(a) / number(b)` for variables, or use exact division.

**Mixing sized types.**

```aevium fails
const b: u8 = 3
let n = 4
print(b + n)
```

```text
error[E0304]: cannot apply `+` to `u8` and `integer`
  --> main.av:3:7
   |
 3 | print(b + n)
   |       ^^^^^ invalid operands
   |       - this is a `u8`
   |           - this is an `integer`
   |
   = help: sized numbers never convert on their own: convert one side, e.g. `u8(...)` or `integer(...)`
```

**A value that does not fit its type.**

```aevium fails
const b: u8 = 300
```

```text
error[E0373]: `300` does not fit in `u8`
  --> main.av:1:15
   |
 1 | const b: u8 = 300
   |               ^^^ `u8` holds 0 to 255
   |
   = help: use a larger type, or convert a computed value with `u8(...)`, which keeps only the low 8 bits
```

**Dividing by a zero you did not expect.** A whole-number division by a variable that can be
zero stops the program; check first (`if (count != 0)`) or use `number`s.

See also: [operators](operators.md), [built-in functions](builtins.md),
[Math](internal-math.md), [internal.bits](internal-bits.md),
[internal.text](internal-text.md), [low-level](low-level.md).
