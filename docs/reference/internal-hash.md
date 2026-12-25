# internal.hash

> **In short.** Checksums and hashes: `crc32`, `crc32c`, `fnv1a32`, `fnv1a64`, `sha256`, `sha1`, `md5` and
> `hmacSha256`, over bytes (`u8[]`) or, with the `_text` functions, over the UTF-8 bytes of a
> string; `hex`, `hex32`, `hex64` write results as text. Written in Aevium; works on every target.
> SHA-256, SHA-1, MD5 and HMAC are calls into [internal.digest](internal-digest.md), the shared hash
> code that [internal.crypto](internal-crypto.md) calls too (one implementation of each, and no
> operating system needed, so `internal.hash` works in freestanding programs); CRC-32 and FNV-1a live here.

**On this page**: [which one to use](#which-one-to-use) · [SHA-256](#hashsha256data) ·
[HMAC](#hashhmacsha256key-data) · [MD5](#hashmd5data-hashmd5texts-hashmd5hexs) · [CRC-32](#hashcrc32data) ·
[FNV-1a](#hashfnv1a32data-and-hashfnv1a64data) · [writing results](#writing-results)

A *hash* turns any amount of data into a short fixed-size value; the same data always gives the
same value, and a tiny change gives a completely different one. Use it to check that data was not
changed, or to find data quickly.

## Which one to use

| Function | Result | Use |
|---|---|---|
| `sha256` | 32 bytes | checking that data was not changed, even by someone trying to; identifiers for content |
| `hmacSha256` | 32 bytes | proving a message comes from someone who knows a secret key |
| `md5` | 16 bytes | old file formats and checksums only: it is broken for security |
| `sha1` | 20 bytes | protocols that require it (WebSocket handshakes, git): broken for security |
| `crc32` | a `u32` | detecting accidental damage (zip, gzip, PNG use it); not for security |
| `fnv1a32`, `fnv1a64` | a `u32` / `u64` | fast hashes for hash tables; not for security |

## SHA-256

### `hash.sha256(data)`

`sha256(data: u8[]): u8[]`: the SHA-256 hash, 32 bytes.

### `hash.sha256Text(s)`

`sha256Text(s: string): u8[]`: `sha256` of the string's UTF-8 bytes.

### `hash.sha256Hex(s)`

`sha256Hex(s: string): string`: the same, as 64 hexadecimal characters.

## HMAC

### `hash.hmacSha256(key, data)`

`hmacSha256(key: u8[], data: u8[]): u8[]`: the HMAC-SHA256 (RFC 2104) of `data` with `key`, 32
bytes: a signature that only someone who knows the key can make.

### `hash.hmacSha256Hex(key, s)`

`hmacSha256Hex(key: string, s: string): string`: with a text key over text, as 64 hexadecimal
characters.

## MD5

### `hash.md5(data)`, `hash.md5Text(s)`, `hash.md5Hex(s)`

The MD5 hash: 16 bytes (`md5`, `md5Text`) or 32 hexadecimal characters (`md5Hex`).

## SHA-1

### `hash.sha1(data)`, `hash.sha1Text(s)`, `hash.sha1Hex(s)`

The SHA-1 hash: 20 bytes (`sha1`, `sha1Text`) or 40 hexadecimal characters (`sha1Hex`). Only
for formats and protocols that require it, such as the WebSocket handshake
([internal.websocket](internal-websocket.md)) and git object names: like MD5 it is broken for
security, so use `sha256` for anything new.

```aevium
import * as hash from internal.hash

print(hash.sha1Hex("abc"))
```

```text
a9993e364706816aba3e25717850c26c9cd0d89d
```

## CRC-32

### `hash.crc32(data)`

`crc32(data: u8[]): u32`: the CRC-32 checksum used by zip, gzip and PNG. `crc32([])` is 0.

### `hash.crc32Text(s)`

`crc32Text(s: string): u32`: of the string's UTF-8 bytes.

### `hash.crc32c(data)` and `hash.crc32cUpdate(seed, data, start?, count?)`

`crc32c(data: u8[]): integer`: the CRC-32C (Castagnoli) checksum used by iSCSI, ext4 and
btrfs: `crc32c(hash.utf8("123456789"))` is `0xE3069283`.
`crc32cUpdate(seed: integer, data: u8[], start = 0, count = -1): integer` is the raw register
after `count` bytes from `start` (-1: to the end), going on from `seed`, with nothing inverted
(start with `0xFFFFFFFF`, invert at the end for the usual value; ext4 stores the raw register).

## FNV-1a

### `hash.fnv1a32(data)` and `hash.fnv1a64(data)`

`fnv1a32(data: u8[]): u32` and `fnv1a64(data: u8[]): u64`: the 32- and 64-bit FNV-1a hashes.

### `hash.fnv1a32Text(s)` and `hash.fnv1a64Text(s)`

The same over a string's UTF-8 bytes.

## Writing results

### `hash.hex(data)`

`hex(data: u8[]): string`: bytes as lowercase hexadecimal, two characters per byte (the same as
`text.toHex`).

### `hash.hex32(x)` and `hash.hex64(x)`

`hex32(x: u32): string` and `hex64(x: u64): string`: a 32- or 64-bit result as 8 or 16
hexadecimal characters, with leading zeros.

### `hash.utf8(s)`

`utf8(s: string): u8[]`: the UTF-8 bytes of a string, which the `_text` functions hash (the same
as `text.toBytes`).

```aevium
import * as hash from internal.hash

print(hash.sha256Hex("abc"))
print(hash.hmacSha256Hex("key", "The quick brown fox jumps over the lazy dog"))
print(hash.md5Hex(""), hash.hex(hash.md5Text("a")))
print(hash.hex32(hash.crc32Text("123456789")), hash.crc32([]), hash.hex32(hash.fnv1a32Text("a")), hash.hex64(hash.fnv1a64Text("a")))
print(hash.sha256([1]).length, hash.hex(hash.sha256Text("")).length, hash.utf8("hé"), hash.fnv1a32([]))
```

```text
ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8
d41d8cd98f00b204e9800998ecf8427e 0cc175b9c0f1b6a831c399e269772661
cbf43926 0 e40c292c af63dc4c8601ec8c
32 64 [104, 195, 169] 2166136261
```

To hash a file: `hash.sha256(fs.readBytes(path))` ([internal.fs](internal-fs.md)).

See also: [internal.text](internal-text.md), [internal.random](internal-random.md) (`bytes` for
keys), [internal.pack](internal-pack.md).
