# internal.pack

> **In short.** Reading and writing binary data, as file formats and network messages need: a
> `Writer` appends numbers, booleans and strings to a `u8[]`, and a `Reader` takes them back out
> in the same order. Every integer size (`u8` ... `u64`, `i8` ... `i64`), `f32` and `f64`, in
> little-endian order (the default) or big-endian (network order). Reading past the end throws a
> `PackError` that says where. Written in Aevium; works on every target.

**On this page**: [`Writer`](#writer) · [`Reader`](#reader) · [byte order](#byte-order) ·
[`PackError`](#packerror) · [limits](#limits)

Import the classes by name (`import { Writer, Reader } from internal.pack`), or the module
(`import * as pack from internal.pack`, then `new pack.Writer()`).

## `Writer`

`new Writer(bigEndian: boolean = false)` starts with no bytes. Each method appends one value; the
field `bytes` holds the result, and `length` its length.

| Method | Appends |
|---|---|
| `u8(x)`, `u16(x)`, `u32(x)`, `u64(x)` | an unsigned integer of 1, 2, 4, 8 bytes |
| `i8(x)`, `i16(x)`, `i32(x)` | a signed integer of 1, 2, 4 bytes |
| `i64(x: integer)` | a signed 8-byte integer |
| `f32(x)`, `f64(x: number)` | a 4- or 8-byte floating-point number |
| `boolean(x)` | one byte, 1 or 0 |
| `string(s, prefix: integer = 4)` | the length in bytes (in a `prefix`-byte unsigned integer: 1, 2, 4 or 8), then the UTF-8 bytes |
| `raw(data: u8[])` | the bytes as they are |
| `put(x: u64, count: integer)` | the lowest `count` bytes of `x` (for 3-byte or other odd sizes) |

## `Reader`

`new Reader(data: u8[], bigEndian: boolean = false)` reads from the start. Each method takes the
next value and moves `pos` (the field holding the position of the next byte) past it.

| Method | Reads |
|---|---|
| `u8()`, `u16()`, `u32()`, `u64()`, `i8()`, `i16()`, `i32()`, `i64()`, `f32()`, `f64()`, `boolean()` | one value of that kind |
| `string(prefix: integer = 4): string` | a length-prefixed string, as `Writer.string` wrote it |
| `raw(count): u8[]` | the next `count` bytes |
| `take(count): u64` | an unsigned integer of `count` bytes (the reverse of `put`) |
| `skip(count)` | moves past `count` bytes |
| `seek(pos)` | moves to a position |
| `remaining(): integer`, `atEnd(): boolean` | bytes left; whether none are |
| `need(count)` | throws a `PackError` unless `count` bytes are left |

```aevium
import { Writer, Reader } from internal.pack

const w = new Writer()
w.u8(1)
w.u16(0x0203)
w.i32(-2)
w.f64(1.5)
w.string("hé")
w.boolean(true)
w.raw([9, 9])
print(w.length, w.bytes)

const r = new Reader(w.bytes)
print(r.u8(), r.u16(), r.i32(), r.f64(), r.string(), r.boolean(), r.remaining(), r.raw(2), r.atEnd())
```

```text
25 [1, 3, 2, 254, 255, 255, 255, 0, 0, 0, 0, 0, 0, 248, 63, 3, 0, 0, 0, 104, 195, 169, 1, 9, 9]
1 515 -2 1.5 hé true 2 [9, 9] true
```

## Byte order

Numbers of more than one byte can be stored lowest byte first (*little-endian*, what x86 and ARM
processors use; the default) or highest byte first (*big-endian*, the usual order in network
protocols and many file formats). Give `bigEndian: true` to both the writer and the reader.

```aevium
import { Writer, Reader } from internal.pack

const w = new Writer(bigEndian: true)
w.u16(0x0102)
w.u32(1)
w.string("ab", prefix: 1)
w.put(0x0A0B0C, 3)
print(w.bytes)

const r = new Reader(w.bytes, bigEndian: true)
print(r.u16(), r.u32(), r.string(prefix: 1), r.pos, r.take(3))
r.seek(0)
r.skip(1)
print(r.u8())
```

```text
[1, 2, 0, 0, 0, 1, 2, 97, 98, 10, 11, 12]
258 1 ab 9 658188
2
```

<a id="packerror"></a>

## `PackError`

Reading more bytes than are left throws a `PackError` (with `message` and `cause` like
[`Error`](errors.md#the-error-class)): ``need 8 bytes at position 6, but only 3 are left``.

```aevium
import { Reader, PackError } from internal.pack

const r = new Reader([1, 2, 3])
try {
    print(r.u64())
} catch (e: PackError) {
    print(e.message)
}
```

```text
need 8 bytes at position 0, but only 3 are left
```

## Limits

Aevium has no ... yet: reading a `class` / `raw class` type in one call (read field by field, or use
[`Type.at`](low-level.md#sizes-and-addresses-sizeof-at-address) in native code), bit fields,
or variable-length integer encodings.

See also: [internal.text](internal-text.md) (hex, Base64), [internal.fs](internal-fs.md)
(`readBytes`, `writeBytes`), [internal.bits](internal-bits.md), [low-level](low-level.md).
