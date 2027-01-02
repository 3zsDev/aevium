# Math

> **In short.** `Math` is a global, as in JavaScript (there is no `internal.math` to import):
> mathematical functions and constants: trigonometry, logarithms, rounding, `clamp`, `hypot`, and
> on whole numbers `gcd`, `lcm`, `powMod`. `Math.sin(x)`, `Math.PI`. The functions take and give
> `number` (except `gcd`, `lcm`, `powMod`, which use `integer`, and `abs`, `min`, `max`, `pow`,
> which keep whole numbers whole); whole numbers written in the program adapt (`Math.sqrt(2)`
> works). The names are camelCase: `isNan`, `isFinite`, `powMod`.

**On this page**

- [Constants](#constants): `PI`, `TAU`, `E`, `INFINITY`, `NAN`
- [Trigonometry](#mathsinx-mathcosx-mathtanx): `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`
- [Powers and logarithms](#mathexpx): `exp`, `log`, `log2`, `log10`, `sqrt`, `cbrt`, `pow`, `hypot`
- [Rounding and signs](#mathfloorx-mathceilx-mathroundx-mathtruncx): `floor`, `ceil`, `round`, `trunc`, `sign`, `abs`, `clamp`, `min`, `max`
- [Special values](#mathisnanx-and-mathisfinitex): `isNan`, `isFinite`
- [Hyperbolic functions](#mathsinhx-mathcoshx-mathtanhx): `sinh`, `cosh`, `tanh`, `asinh`, `acosh`, `atanh`
- [Whole numbers](#mathgcda-b-and-mathlcma-b): `gcd`, `lcm`, `powMod`
- [Random](#mathrandom): `random`
- [`Math` and the built-ins](#math-and-the-built-ins)
- [How exact the results are](#how-exact-the-results-are)
- [Differences between targets](#differences-between-targets)

Angles are in **radians**: a full turn is `TAU` (2π, about 6.28), a half turn `PI`. To convert
degrees: `degrees * Math.PI / 180.0`.

## Constants

| Constant | Value |
|---|---|
| `PI` | 3.141592653589793 (π: a circle's circumference divided by its diameter) |
| `TAU` | 6.283185307179586 (2π: a full turn in radians) |
| `E` | 2.718281828459045 (the base of natural logarithms) |
| `INFINITY` | `inf` (`-Math.INFINITY` is `-inf`) |
| `NAN` | `nan`, "not a number" ([numbers](numbers.md#number-in-detail-precision-infinity-nan)) |

```aevium
print(Math.PI, Math.TAU, Math.E, Math.INFINITY, -Math.INFINITY, Math.NAN)
```

```text
3.141592653589793 6.283185307179586 2.718281828459045 inf -inf nan
```

## Trigonometry

### `Math.sin(x)`, `Math.cos(x)`, `Math.tan(x)`

`sin(x: number): number`, `cos(x: number): number`, `tan(x: number): number`: sine, cosine and
tangent of an angle `x` in radians. Results are as exact as a `number` allows, so values that
"should" be 0 or 1 can be a tiny bit off (`sin(PI)` is `1.2246467991473532e-16`, not `0.0`).

### `Math.asin(x)`, `Math.acos(x)`, `Math.atan(x)`

`asin(x: number): number` and `acos(x: number): number`: the angle whose sine / cosine is `x`;
`x` must be from -1 to 1, otherwise the result is `nan`. `asin` gives -π/2 to π/2, `acos` 0 to π.
`atan(x: number): number`: the angle whose tangent is `x`, from -π/2 to π/2.

### `Math.atan2(y, x)`

`atan2(y: number, x: number): number`: the angle from the positive x axis to the point (x, y),
from -π to π. Unlike `atan(y / x)`, it knows which quarter the point is in and works for `x = 0`.
Note the order: `y` first.

```aevium
print(Math.sin(Math.PI / 2.0), Math.cos(0.0), Math.tan(Math.PI / 4.0), Math.sin(Math.PI))
print(Math.asin(1.0), Math.acos(1.0), Math.atan(1.0), Math.asin(2.0))
print(Math.atan2(1.0, -1.0), Math.atan2(1.0, 0.0))
print(Math.sin(30.0 * Math.PI / 180.0))
```

```text
1.0 1.0 0.9999999999999999 1.2246467991473532e-16
1.5707963267948966 0.0 0.7853981633974483 nan
2.356194490192345 1.5707963267948966
0.49999999999999994
```

## Powers and logarithms

### `Math.exp(x)`

`exp(x: number): number`: `E` to the power `x`.

### `Math.log(x)`, `Math.log2(x)`, `Math.log10(x)`

`log(x: number): number` is the natural logarithm (base `E`); `log2` base 2; `log10` base 10.
`log(0.0)` is `-inf`; the logarithm of a negative number is `nan`. For another base `b`:
`Math.log(x) / Math.log(b)`.

### `Math.sqrt(x)` and `Math.cbrt(x)`

`sqrt(x: number): number`: square root (`nan` for negative `x`). `cbrt(x: number): number`: cube
root, which works for negative numbers (`cbrt(-27.0)` is `-3.0`).

### `Math.pow(base, exponent)`

`pow(base, exponent)`: the same as `base ** exponent`: given two whole numbers it gives a whole
number (`Math.pow(2, 10)` is `1024`; a negative exponent then stops the program), otherwise a
`number` (`Math.pow(2.0, 10.0)` is `1024.0`, `Math.pow(2, -1.0)` is `0.5`).

### `Math.hypot(a, b)`

`hypot(a: number, b: number): number`: `sqrt(a*a + b*b)`, the length of the diagonal of an `a` by
`b` rectangle (the distance between two points), computed without overflow for very large
values.

```aevium
print(Math.exp(1.0), Math.log(Math.E), Math.log(0.0), Math.log(-1.0), Math.log2(8.0), Math.log10(1000.0))
print(Math.sqrt(2.0), Math.sqrt(-1.0), Math.cbrt(-27.0), Math.pow(2.0, 10.0))
print(Math.hypot(3.0, 4.0), Math.hypot(1e200, 1e200))
```

```text
2.718281828459045 1.0 -inf nan 3.0 3.0
1.4142135623730951 nan -3.0 1024.0
5.0 1.414213562373095e+200
```

## Rounding and signs

### `Math.floor(x)`, `Math.ceil(x)`, `Math.round(x)`, `Math.trunc(x)`

All take a `number` and give a whole `number` (still a `number`; use `integer(...)` for an
`integer`):

- `floor`: down, toward minus infinity (`floor(-2.5)` is `-3.0`);
- `ceil`: up, toward plus infinity (`ceil(-2.5)` is `-2.0`);
- `round`: to the nearest, halves away from zero (`round(-2.5)` is `-3.0`, `round(2.5)` is `3.0`);
- `trunc`: drops the fraction, toward zero (`trunc(-2.7)` is `-2.0`).

### `Math.sign(x)`

`sign(x: number): number`: `-1.0` for negative, `1.0` for positive, and `0.0` for zero (`-0.0` for
`-0.0`).

### `Math.abs(x)`

`abs(x)`: `x` without its sign, of the same type: `Math.abs(-5)` is `5`, `Math.abs(-2.5)` is
`2.5`.

### `Math.clamp(x, min, max)`

`clamp(x: number, min: number, max: number): number`: `x` if it is between `min` and `max`,
otherwise the nearer limit. If `min` is greater than `max`, the result is `max`; if one of the three is
`nan`, it is `nan`.

### `Math.min(a, b)` and `Math.max(a, b)`

`min(a, b)`, `max(a, b)`: the smaller / larger of two numbers of the same type, keeping the
type (`Math.max(2, 3)` is `3`, `Math.max(2.0, 3.0)` is `3.0`).

```aevium
print(Math.floor(-2.5), Math.ceil(-2.5), Math.round(-2.5), Math.round(2.4999), Math.trunc(-2.7))
print(Math.sign(-3.0), Math.sign(0.0), Math.abs(-0.5))
print(Math.clamp(5.0, 0.0, 3.0), Math.clamp(-1.0, 0.0, 3.0), Math.clamp(1.0, 3.0, 0.0))
print(Math.min(1.0, -1.0), Math.max(2, 3), integer(Math.floor(7.9)))
```

```text
-3.0 -2.0 -3.0 2.0 -2.0
-1.0 0.0 0.5
3.0 0.0 0.0
-1.0 3 7
```

## Special values

### `Math.isNan(x)` and `Math.isFinite(x)`

`isNan(x: number): boolean`: whether `x` is `nan` (the only way to test it: `nan == nan` is
`false`). `isFinite(x: number): boolean`: whether `x` is an ordinary number, neither infinite
nor `nan`.

```aevium
const bad = 0.0 / 0.0
print(Math.isNan(bad), bad == bad, Math.isNan(1.0), Math.isFinite(1.0 / 0.0), Math.isFinite(1.5))
```

```text
true false false false true
```

## Hyperbolic functions

### `Math.sinh(x)`, `Math.cosh(x)`, `Math.tanh(x)`

Hyperbolic sine, cosine and tangent of `x` (a `number`).

### `Math.asinh(x)`, `Math.acosh(x)`, `Math.atanh(x)`

Their inverses. `acosh` is `nan` below 1; `atanh` is `nan` outside -1 to 1 (and infinite at
exactly ±1).

```aevium
print(Math.sinh(1.0), Math.cosh(0.0), Math.tanh(100.0))
print(Math.asinh(1.0), Math.acosh(0.5), Math.atanh(2.0))
```

```text
1.1752011936438014 1.0 1.0
0.881373587019543 nan nan
```

## Whole numbers

### `Math.gcd(a, b)` and `Math.lcm(a, b)`

`gcd(a: integer, b: integer): integer`: the greatest common divisor, the largest whole number that
divides both; never negative; `gcd(0, 0)` is `0`, `gcd(0, n)` is `abs(n)`.
`lcm(a: integer, b: integer): integer`: the least common multiple, the smallest positive number
both divide; `0` if either is `0`; never negative.

### `Math.powMod(base, exponent, modulus)`

`powMod(base: integer, exponent: integer, modulus: integer): integer`: `base ** exponent %
modulus`, computed without overflow even for huge exponents (as used in cryptography and hashing).
The result is from `0` to `modulus - 1`, also for a negative `base`. A negative `exponent` or a
`modulus` of 0 or less stops the program: `powMod needs an exponent of 0 or more and a modulus
above 0 (got -1 and 5)`.

```aevium
print(Math.gcd(12, 18), Math.gcd(-12, 18), Math.gcd(0, 0), Math.gcd(0, -5))
print(Math.lcm(4, 6), Math.lcm(0, 6), Math.lcm(-4, 6))
print(Math.powMod(2, 100, 1000000007), Math.powMod(7, 0, 13), Math.powMod(-2, 3, 5))
```

```text
6 6 0 5
12 0 12
976371285 1 2
```

## Random

### `Math.random()`

`random(): number`: a random number from `0.0` (included) to `1.0` (excluded), from the operating
system's cryptographic generator: the same as `random.random()` of [internal.random](internal-random.md),
which has more (whole numbers in a range, choosing, shuffling, repeatable numbers).

```aevium
const r = Math.random()
print(r >= 0.0 && r < 1.0)
```

```text
true
```

## `Math` and the built-ins

`Math` is this module, always available: `Math.PI`, `Math.sqrt(2.0)`. The built-in functions
`abs`, `min`, `max`, `round`, `floor`, `ceil`, `sqrt`, `pow` ([built-ins](builtins.md)) need no
prefix; `abs`, `min` and `max` keep whole numbers whole, while the `Math.` versions always give a
`number`.

## How exact the results are

Most exact results have endless digits, so a `number` can only come near them. The error is counted
in units of the last digit (*ulp*): the distance between a `number` and the next one. The nearest
`number` is never more than 0.5 ulp away from the exact value, and nothing can do better.

| Function | Largest error measured | Not the nearest `number` |
|---|---|---|
| `sqrt` | 0.5 ulp | never |
| `sin`, `cos`, `tan` | 0.501 ulp | 1 in 10 000 |
| `asin`, `acos`, `atan`, `atan2` | 0.501 ulp | less than 1 in 10 000 |
| `log`, `log2`, `log10` | 0.501 ulp | less than 1 in 10 000 |
| `exp` | 0.507 ulp | 1 in 1000 |
| `pow`, `**` | 0.506 ulp | 1 in 1000 |
| `sinh`, `cosh` | 0.513 ulp | 2 in 1000 |
| `tanh` | 0.53 ulp | 2 in 1000 |
| `asinh`, `atanh` | 0.501 ulp | 1 in 10 000 |
| `acosh` | 0.516 ulp | 1 in 10 000 |
| `cbrt`, `hypot` | 0.501 ulp | 1 in 10 000 |

**How this was measured.** Each function was called with 36 000 to 60 000 random arguments, a million in
all: evenly spread ones in the usual ranges and ones of every size a `number` can have. Each result was compared with the
exact value worked out with whole numbers of any size to more than 30 digits. These are the largest errors found, not a
proof that no argument anywhere gives a larger one. `tools/maths/measure.av` in Aevium's source
does it again.

Some results are exact where the exact value is a `number`, tested one by one: `log2` of every power of two,
`log10` of every power of ten from 1e-307 to 1e308, `10.0 ** n` for the same `n` (the `number` you get by
writing `1e23` is the one `10.0 ** 23.0` gives), `cbrt` of cubes and `sqrt` of squares of the whole numbers up to 2000. Arguments of any size
work: `Math.sin(1e22)` is as exact as `Math.sin(1.0)`.

What is not exact is the argument: `0.1` is not quite one tenth, and `Math.PI` not quite π. That is why
`Math.sin(Math.PI)` is not `0.0`: it is the right sine of the `number` `Math.PI`.

## Differences between targets

The functions give the same bits on every target but Python, which uses the C library of the
system it runs on. `pow(1.0, nan)` and `pow(1.0, inf)` are 1.0 on every target, as the standard for numbers
(IEEE 754) has it; in JavaScript itself, `Math.pow` gives `NaN` there. Values beyond 2^53 (such as `gcd` of the smallest `integer`) are rounded on JS and wasm, as everywhere
([numbers](numbers.md#differences-between-targets)).

See also: [numbers](numbers.md), [built-in functions](builtins.md), [internal.random](internal-random.md),
[internal.bits](internal-bits.md).
