# internal.bits

> **In short.** Operations on the bits of an `integer` (64 bits): `band`, `bor`, `bxor`, `bnot`,
> `shl`, `shr`, `ushr` (the bit operators as functions), `popcount`, `leadingZeros`,
> `trailingZeros`, `rotateLeft`, `rotateRight`, and `floatBytes` / `floatFromBytes` to see
> the bytes of a `number`. The operators `& | ^ ~ << >> >>>` do the first group directly and also
> work on the sized types ([operators](operators.md#bit-operators)).

**On this page**: [`band` `bor` `bxor` `bnot`](#bitsbanda-b-bitsbora-b-bitsbxora-b-bitsbnota) ·
[`shl` `shr` `ushr`](#bitsshla-n-bitsshra-n-bitsushra-n) · [`popcount`](#bitspopcounta) ·
[`leadingZeros` `trailingZeros`](#bitsleadingzerosa-and-bitstrailingzerosa) ·
[`rotateLeft` `rotateRight`](#bitsrotatelefta-n-and-bitsrotaterighta-n) ·
[`floatBytes` `floatFromBytes`](#bitsfloatbytesx-and-bitsfloatfrombytesdata)

All functions take and give `integer`s, seen as 64 bits in two's complement (negative numbers
have the top bit set: `-1` is 64 ones). Convert sized numbers with `integer(...)` first.

### `bits.band(a, b)`, `bits.bor(a, b)`, `bits.bxor(a, b)`, `bits.bnot(a)`

`band(a, b)` is `a & b` (bits set in both), `bor(a, b)` is `a | b` (in either), `bxor(a, b)` is
`a ^ b` (in exactly one), `bnot(a)` is `~a` (every bit flipped: `bnot(0)` is `-1`).

### `bits.shl(a, n)`, `bits.shr(a, n)`, `bits.ushr(a, n)`

`shl(a, n)` is `a << n`: shifted left, bits falling off the top are lost. `shr(a, n)` is `a >> n`:
shifted right keeping the sign. `ushr(a, n)` is `a >>> n`: shifted right, filling with zeros. Only
the low 6 bits of `n` are used, so `n` counts modulo 64: `shl(1, 64)` is `1`, and `shl(1, -1)` is
`shl(1, 63)`.

```aevium
import * as bits from internal.bits

print(bits.band(12, 10), bits.bor(12, 10), bits.bxor(12, 10), bits.bnot(0))
print(bits.shl(1, 10), bits.shl(1, 64), bits.shr(-16, 2), bits.ushr(-16, 60))
```

```text
8 14 6 -1
1024 1 -4 15
```

### `bits.popcount(a)`

`popcount(a: integer): integer`: how many of the 64 bits are 1 (`popcount(-1)` is 64).

### `bits.leadingZeros(a)` and `bits.trailingZeros(a)`

`leadingZeros(a)`: how many 0 bits come before the highest 1 (from the top); `trailingZeros(a)`:
how many 0 bits come after the lowest 1 (from the bottom). Both are 64 for `0`. `63 -
leadingZeros(a)` is the position of the highest set bit.

### `bits.rotateLeft(a, n)` and `bits.rotateRight(a, n)`

Like a shift by `n` (modulo 64), but the bits that fall off one end come back in at the other.

```aevium
import * as bits from internal.bits

print(bits.popcount(255), bits.popcount(-1), bits.leadingZeros(1), bits.leadingZeros(0))
print(bits.trailingZeros(8), bits.trailingZeros(0), bits.rotateLeft(1, 65), bits.rotateRight(2, 1))
```

```text
8 64 63 64
3 64 2 1
```

### `bits.floatBytes(x)` and `bits.floatFromBytes(data)`

`floatBytes(x: number): u8[]`: the 8 bytes that store `x` in memory (IEEE 754 double precision),
lowest byte first. `floatFromBytes(data: u8[]): number` turns 8 such bytes back into the number;
any other count stops the program (`floatFromBytes needs 8 bytes, but got 2`). Useful for binary
file formats.

```aevium
import * as bits from internal.bits

print(bits.floatBytes(1.0), bits.floatFromBytes(bits.floatBytes(2.5)))
```

```text
[0, 0, 0, 0, 0, 0, 240, 63] 2.5
```

## Differences between targets

The same everywhere, except that results beyond 2^53 (such as `shl(1, 63)`) are rounded on the
JS and wasm targets, as for all `integer`s there ([numbers](numbers.md#differences-between-targets)).

See also: [operators](operators.md#bit-operators), [numbers](numbers.md), [low-level](low-level.md).
