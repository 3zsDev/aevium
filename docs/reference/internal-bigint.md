# internal.bigint

> **In short.** Whole numbers of any size: `Big`, with `+ - * / %`, comparisons, shifts and bit
> operations, decimal and hexadecimal text, big-endian bytes, `modPow`, `modInverse`, `gcd`,
> square roots, primality tests and random numbers from the operating system. It is what the
> RSA and elliptic-curve code of [internal.crypto](internal-crypto.md) is built on, and gives the
> same results on the interpreter, JS, wasm and native code.

**On this page**: [literals and `bigint`](#literals-and-the-bigint-type) · [making numbers](#making-numbers) · [arithmetic](#arithmetic) ·
[bits](#bits) · [modular arithmetic](#modular-arithmetic) · [primes and random numbers](#primes-and-random-numbers) ·
[text and bytes](#text-and-bytes) · [Montgomery arithmetic](#montgomery-arithmetic) · [how it works](#how-it-works)

```aevium
import * as bi from internal.bigint

const a = bi.big(2).pow(100)
print(a, a.toHex(), a.bitLength())
print(a * a / bi.big(3) % bi.big(1000000007))
```

```text
1267650600228229401496703205376 10000000000000000000000000 101
499815026
```

> **`Big` is not constant-time.** The time its operations take depends on the values, so do not use them
> where an attacker can time secret numbers (see the warning of [internal.crypto](internal-crypto.md)).
> For secret numbers there is [`Mont`](#montgomery-arithmetic), whose steps depend on the sizes only.

## Literals and the `bigint` type

A whole number followed by `n` is a `bigint` literal, as in TypeScript: `123n`, `1_000_000n`,
`0xFFn` (decimal and hexadecimal; no octal or binary). `bigint` is the type (the library's `Big`),
and `bigint(x)` makes one from an `integer`. None of this needs an import: a file that writes
`123n` or `bigint` gets `internal.bigint` by itself (a program that names its own `bigint`, or
imports it with `as bigint`, keeps that).

- Operators: `+ - * / %` and `**` (the exponent is a `bigint` as well, 0 or more and small enough
  for an `integer`), `==  !=  <  <=  >  >=`, unary `-`, and `+=`, `-=`, `*=`, `/=`, `%=`.
  `/` rounds towards zero and `%` takes the sign of the left side, as for TypeScript's `BigInt`;
  dividing by zero is an error.
- A `bigint` and a number never mix (error E0301): write `bigint(n)` to go up and `integer(b)` or
  `number(b)` to go down. `integer(b)` is an error when the value does not fit (outside -2^63 to
  2^63 - 1; on the JS and wasm targets 2^53 or more, where their numbers stop being exact);
  `number(b)` gives the nearest `number`, whatever the size.
  `string(b)`, `print(b)` and `${b}` give the decimal digits.
- The same results on the interpreter, JS, wasm, native code and the x86 target. The type is
  `Big` in messages.

```aevium
const a = 2n ** 100n
const b: bigint = 123456789012345678901234567890n
print(a, b % 1000000007n)
print(bigint(7) * 6n, integer(40n + 2n), 0xFFn, -(2n ** 64n) / 3n)
```

```text
1267650600228229401496703205376 197434842
42 42 255 -6148914691236517205
```

### `bi.lit(s)`

`lit(s: string): Big`: the number of a literal; the compiler writes the call `lit("123")` for
`123n` (the text is digits, or `0x` and hexadecimal digits). It is the same as `parse` but stops
the program on text that is not a number instead of giving an `Error`.

## Making numbers

### `bi.big(n)`

`big(n: integer): Big`: the `Big` of an `integer` (any `integer`, the smallest one included).
The constants `ZERO` and `ONE` (`bi.ZERO`, `bi.ONE`) are 0 and 1.

```aevium
import * as bi from internal.bigint
print(bi.big(-42), bi.ZERO, bi.ONE + bi.ONE)
```

```text
-42 0 2
```

### `bi.parse(s)`

`parse(s: string): Big || Error`: the number written in `s`: decimal, or hexadecimal after
`0x`, with `-` or `+` in front if wanted and `_` between digits allowed. Anything else is an
error value ([errors as values](errors.md#errors-as-values-t--error)).

```aevium
import * as bi from internal.bigint
print(bi.parse("-123456789012345678901234567890") else bi.ZERO, bi.parse("0xff_ff") else bi.ZERO, bi.parse("12x") else bi.big(-1))
```

```text
-123456789012345678901234567890 65535 -1
```

### `bi.fromHex(s)`

`fromHex(s: string): Big`: the number written in hexadecimal, without a prefix (upper or lower
case, `-` in front for a negative one). Other text is an error.

```aevium
import * as bi from internal.bigint
print(bi.fromHex("FFFFFFFFFFFFFFFFFFFF"), bi.fromHex("-10"))
```

```text
1208925819614629174706175 -16
```

### `bi.fromBytes(bytes)`, `bi.fromBytesSigned(bytes)`

`fromBytes(bytes: u8[]): Big`: the number that big-endian bytes stand for (0 or more; no bytes
is 0). `fromBytesSigned(bytes: u8[]): Big` reads two's complement, as ASN.1 INTEGERs are
written: a first byte of 0x80 or more makes the number negative.

```aevium
import * as bi from internal.bigint
print(bi.fromBytes([1, 0, 0]), bi.fromBytesSigned([0xff, 0x7f]), bi.fromBytesSigned([0x00, 0x80]))
```

```text
65536 -129 128
```

## Arithmetic

A `Big` works with the usual operators: `a + b`, `a - b`, `a * b`, `a / b`, `a % b`, `-a`, and
the comparisons `==`, `!=`, `<`, `<=`, `>`, `>=`. Both sides must be `Big` (write `bi.big(3)` for
a small number). `/` rounds towards zero and `%` has the sign of the left side, as with JS's
BigInt; `mod` gives a remainder that is never negative. Dividing by zero is an error.
`print`, `${}` and `toString()` show the number in decimal.

```aevium
import * as bi from internal.bigint
const a = bi.big(-7)
const b = bi.big(2)
print(a / b, a % b, a.mod(b), a < b, a.compare(b), a.abs())
```

```text
-3 -1 1 true -1 7
```

### `x.divmod(other)`

`divmod(other: Big): (Big, Big)`: the quotient (rounded towards zero) and the remainder at once.

```aevium
import * as bi from internal.bigint
const (q, r) = bi.big(100).divmod(bi.big(7))
print(q, r)
```

```text
14 2
```

### `x.mod(m)`

`mod(m: Big): Big`: the remainder of dividing by `m` (above 0), from 0 to m - 1 even for a
negative number.

```aevium
import * as bi from internal.bigint
print(bi.big(-1).mod(bi.big(5)))
```

```text
4
```

### `x.pow(e)`

`pow(e: integer): Big`: the number to the power `e` (0 or more).

```aevium
import * as bi from internal.bigint
print(bi.big(10).pow(30))
```

```text
1000000000000000000000000000000
```

### `x.sqrt()`

`sqrt(): Big`: the whole part of the square root (for numbers of 0 or more).

```aevium
import * as bi from internal.bigint
print(bi.big(10).pow(31).sqrt())
```

```text
3162277660168379
```

### `x.gcd(other)`

`gcd(other: Big): Big`: the greatest common divisor (of the sizes; 0 only for gcd(0, 0)).

```aevium
import * as bi from internal.bigint
print(bi.big(1071).gcd(bi.big(462)))
```

```text
21
```

### `x.compare(other)`, `x.sign()`, `x.abs()`, `x.isZero()`, `x.isNegative()`, `x.isOdd()`, `x.isEven()`

`compare(other: Big): integer` is -1, 0 or 1; `sign(): integer` the same against 0; `abs(): Big`
the size without the sign; the `is_` methods say what their name says.

```aevium
import * as bi from internal.bigint
const x = bi.big(-6)
print(x.compare(bi.ZERO), x.sign(), x.abs(), x.isZero(), x.isNegative(), x.isOdd(), x.isEven())
```

```text
-1 -1 6 false true false true
```

### `x.toInt()`

`toInt(): integer`: the number as an `integer`, exact for every value an `integer` holds (-2^63
to 2^63 - 1); an error outside that. On the JS and wasm targets the limit is 2^53, where their
numbers stop being exact.

```aevium
import * as bi from internal.bigint
print((bi.big(2).pow(53) - bi.ONE).toInt())
```

```text
9007199254740991
```

### `x.toNumber()`

`toNumber(): number`: the nearest `number` (exactly between two: the even one), what `number(x)`
gives. From 2^1024 on that is infinity.

```aevium
import * as bi from internal.bigint
print(bi.big(10).pow(23).toNumber(), number(9007199254740993n), number(2n ** 2000n))
```

```text
1e+23 9007199254740992.0 inf
```

## Bits

### `x.bitLength()`, `x.bit(i)`

`bitLength(): integer`: how many bits the size takes (0 for 0, 8 for 255). `bit(i: integer):
boolean`: bit `i` of the size, 0 being the lowest.

```aevium
import * as bi from internal.bigint
print(bi.big(255).bitLength(), bi.big(256).bitLength(), bi.big(5).bit(0), bi.big(5).bit(1))
```

```text
8 9 true false
```

### `x.shl(n)`, `x.shr(n)`

`shl(n: integer): Big` multiplies by 2^n; `shr(n: integer): Big` divides by 2^n rounding down
(so `-1 >> 1` is -1, as with JS's BigInt).

```aevium
import * as bi from internal.bigint
print(bi.ONE.shl(100).toHex(), bi.big(-5).shr(1), bi.big(1000).shr(3))
```

```text
10000000000000000000000000 -3 125
```

### `x.bitAnd(other)`, `x.bitOr(other)`, `x.bitXor(other)`

Bit by bit and, or, exclusive or, for numbers of 0 or more (a negative one is an error).

```aevium
import * as bi from internal.bigint
const x = bi.fromHex("ff00ff")
const y = bi.fromHex("0ff0f0")
print(x.bitAnd(y).toHex(), x.bitOr(y).toHex(), x.bitXor(y).toHex())
```

```text
f00f0 fff0ff f0f00f
```

## Modular arithmetic

### `x.modPow(e, m)`

`modPow(e: Big, m: Big): Big`: x^e modulo `m` (above 0), from 0 to m - 1. A negative `e` uses
the inverse (an error when there is none). Odd moduli, as in RSA and elliptic curves, use
Montgomery multiplication; even ones ordinary division.

```aevium
import * as bi from internal.bigint
print(bi.big(4).modPow(bi.big(13), bi.big(497)), bi.big(3).modPow(bi.big(-1), bi.big(7)))
```

```text
445 5
```

### `x.modInverse(m)`

`modInverse(m: Big): Big || null`: the y from 1 to m - 1 with x * y = 1 (mod m), or `null` when
x and m have a common divisor. `m` must be above 1.

```aevium
import * as bi from internal.bigint
print(bi.big(17).modInverse(bi.big(3120)), bi.big(6).modInverse(bi.big(9)))
```

```text
2753 null
```

## Primes and random numbers

Random numbers come from the operating system, as all of [internal.random](internal-random.md). Random big
numbers are made there: `random.bits(count)` and `random.bigBelow(bound)`.

### `x.isProbablePrime(rounds?)`

`isProbablePrime(rounds: integer = 0): boolean`: trial division by the primes below 1000, then
`rounds` Miller-Rabin tests with random bases (0: as many as FIPS 186-5 asks for the size, which
leaves less than a 2^-100 chance of taking a composite number for a prime).

```aevium
import * as bi from internal.bigint
print((bi.ONE.shl(127) - bi.ONE).isProbablePrime(), bi.big(561).isProbablePrime())
```

```text
true false
```

### `bi.randomPrime(bits)`

`randomPrime(bits: integer): Big`: a random prime of exactly `bits` bits (16 or more) with its
top two bits set, so that the product of two of them has exactly 2 * bits bits, as RSA keys
need. 1024-bit primes take a few seconds on native code.

```aevium
import * as bi from internal.bigint
const p = bi.randomPrime(64)
print(p.bitLength(), p.isProbablePrime())
```

```text
64 true
```

## Text and bytes

### `x.toString()`, `x.toHex()`

`toString(): string`: decimal, with `-` for a negative number. `toHex(): string`: lowercase
hexadecimal without a prefix (`"0"` for 0).

```aevium
import * as bi from internal.bigint
print(bi.big(-255).toString(), bi.big(-255).toHex(), bi.ZERO.toHex())
```

```text
-255 -ff 0
```

### `x.toBytes(size?)`, `x.toBytesSigned()`

`toBytes(size: integer = 0): u8[]`: the size as big-endian bytes (for numbers of 0 or more): as
few as needed, or exactly `size` with zeros in front (an error when it does not fit).
`toBytesSigned(): u8[]`: two's complement in as few bytes as hold the number with its sign,
as ASN.1 INTEGERs are written.

```aevium
import * as bi from internal.bigint
print(bi.big(258).toBytes(), bi.big(258).toBytes(4), bi.big(128).toBytesSigned(), bi.big(-1).toBytesSigned())
```

```text
[1, 2] [0, 0, 1, 2] [0, 128] [255]
```

## Montgomery arithmetic

### `new bi.Mont(m)`

`Mont` does arithmetic modulo an odd `m` above 1 on fixed-size limb arrays in Montgomery form
(x * R mod m, with R = 2^(24 * size)), without making a `Big` for each step: the fast path of
`modPow`, and the field arithmetic of the curves in internal.crypto. It has `size` (limbs per
number), `one` (1 in Montgomery form), `toMont(x: Big): integer[]`, `toBig(a: integer[]): Big`,
`mul(out, a, b)`, `add(out, a, b)`, `sub(out, a, b)` (which write into `out`, which may be one of
the inputs), `pow(a: integer[], e: Big): integer[]`, `zero(): integer[]` and
`isZero(a: integer[]): boolean`. `equal(a, b)` compares two numbers, and `fromBytes(bytes)` and
`toBytes(a, length)` go between big-endian bytes and Montgomery form without a `Big`.

Except for `pow` (its steps depend on the exponent) and `toMont` / `toBig` (they use `Big`), the steps
do not depend on the numbers: no branch and no array index comes from them.

```aevium
import * as bi from internal.bigint
const ctx = new bi.Mont(bi.big(101))
const x = ctx.toMont(bi.big(7))
const y = ctx.zero()
ctx.mul(y, x, x)
print(ctx.toBig(y), ctx.toBig(ctx.pow(x, bi.big(100))))
```

```text
49 1
```

### `bi.limbsOf(bytes, size)`, `bi.bytesOf(limbs, length)`

Big-endian bytes as `size` limbs of 24 bits, least significant first, and back as `length` bytes. The
number must fit; the steps depend on the lengths only.

### `bi.window(limbs, i)`, `bi.pick(out, table, k)`

For a multiplication or a power by a secret number with fixed steps: `window` gives the 4 bits from bit
`i` on (a multiple of 4), and `pick` copies `table[k]` into `out` after reading every entry, so the memory
that is used does not show `k`. All arrays of the table are as long as `out`.

```aevium
import * as bi from internal.bigint
const k = bi.limbsOf([0x12, 0x34], 1)
const out = [0, 0]
bi.pick(out, [[1, 2], [3, 4], [5, 6]], bi.window(k, 8))
print(bi.window(k, 0), out, bi.bytesOf(k, 3))
```

```text
4 [5, 6] [0, 18, 52]
```

## How it works

A `Big` is `negative` (its sign) and `limbs`: the size in pieces of 24 bits, least significant
first, with no zero piece at the top, in an `integer[]`. With 24 bits, a product of two pieces
plus the carries stays below 2^50, so every step is exact on every target, including JS, whose
numbers are exact up to 2^53; the carries are taken with `/` and `%` by 2^24, which JS does with
its own numbers (bit operators on `integer` go through BigInt there and would be slow).
Multiplication is the schoolbook method, division Knuth's algorithm D, `modPow` Montgomery
multiplication (one pass that multiplies and reduces) with four bits of the exponent at a time.

Speed on native code (one desktop PC): a 2048-bit `modPow` with a 2048-bit exponent takes
about 280 ms, a 1024-bit one about 40 ms; a 1024-bit `randomPrime` one to five seconds. The
interpreter is about 500 times slower. The tests hold values worked out by hand or with Node's BigInt; while the module was written it
was also compared with Node's BigInt on 8,000 random cases (every operator, shifts, bit
operations, `modPow` with odd and even moduli, `modInverse`, `sqrt`, the text and byte forms).
