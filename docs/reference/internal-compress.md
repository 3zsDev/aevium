# internal.compress

> **In short.** Compression of bytes (`u8[]`): `deflate` and `inflate` (raw DEFLATE), the zlib
> wrapper (`zlibCompress`, `zlibDecompress`), gzip (`gzip`, `gunzip`) and ZIP archives (`zip`,
> `unzip`, `ZipEntry`), plus the `adler32` checksum. Written in Aevium; works the same on every
> target.

**On this page**: [gzip](#compressgzipdata-level) · [zlib](#compresszlibcompressdata-level) ·
[raw DEFLATE](#compressdeflatedata-level) · [Brotli](#compressbrotlidecompressdata-limit) · [ZIP](#compresszipentries-level) ·
[`ZipEntry`](#zipentry) · [`adler32`](#compressadler32data) · [levels](#levels) ·
[errors](#errors) · [limits](#limits)

All three formats hold the same compressed data, DEFLATE (RFC 1951), in a different wrapper:

| Format | Functions | Used by |
|---|---|---|
| gzip (RFC 1952) | `gzip`, `gunzip` | `.gz` files, HTTP `Content-Encoding: gzip` |
| zlib (RFC 1950) | `zlibCompress`, `zlibDecompress` | PNG images, HTTP `deflate`, many file formats |
| raw DEFLATE | `deflate`, `inflate` | inside ZIP archives and other formats that add their own header |
| ZIP | `zip`, `unzip` | `.zip` files: several named files in one |

```aevium
import * as compress from internal.compress
import * as text from internal.text

const data = text.toBytes("to be or not to be, that is the question; ".repeat(20))
const packed = compress.gzip(data)
print(data.length, packed.length)
print(text.fromBytes(compress.gunzip(packed)).slice(0, 18))
```

```text
840 66
to be or not to be
```

## gzip

### `compress.gzip(data, level)`

`gzip(data: u8[], level: integer = 6): u8[]`: the data compressed in the gzip format: a 10-byte
header (no file name, no time), the DEFLATE data, then the CRC-32 and the size of the data. The
same data and level always give the same bytes. `level` is described [below](#levels).

### `compress.gunzip(data, limit?)`

`gunzip(data: u8[], limit: integer = 0): u8[]`: the data of a gzip file, checked against its CRC-32 and size. The
optional parts of the header (file name, comment, extra field, header CRC) are skipped. Several
gzip members one after the other (what `cat a.gz b.gz` makes) give their data one after the other.
With `limit` above 0, data that unpacks to more than `limit` bytes in all is an error, raised before
the memory fills up: DEFLATE can turn 1 MB into 1 GB, so give a limit for data that comes from outside.

```aevium
import * as compress from internal.compress
import * as text from internal.text

const both = compress.gzip(text.toBytes("one ")).concat(compress.gzip(text.toBytes("two")))
print(text.fromBytes(compress.gunzip(both)))
```

```text
one two
```

## zlib

### `compress.zlibCompress(data, level)`

`zlibCompress(data: u8[], level: integer = 6): u8[]`: the data in the zlib format: 2 bytes of
header, the DEFLATE data, and the [Adler-32](#compressadler32data) of the data.

### `compress.zlibDecompress(data, sizeHint?, limit?)`

`zlibDecompress(data: u8[], sizeHint: integer = 0, limit: integer = 0): u8[]`: the data of a zlib stream, checked
against its Adler-32. With `limit` above 0, data that unpacks to more than `limit` bytes is an error, raised
before the memory fills up. A stream that needs a preset dictionary is an error. Bytes after the end of
the stream are ignored. When the caller knows the size of the result (a PNG decoder does),
`sizeHint` makes room for it at once, which saves copying and memory; it changes nothing else.

```aevium
import * as compress from internal.compress
import * as text from internal.text

// What Python's zlib.compress(b"hello") gives.
const z: u8[] = [0x78, 0x9c, 0xcb, 0x48, 0xcd, 0xc9, 0xc9, 0x07, 0x00, 0x06, 0x2c, 0x02, 0x15]
print(text.fromBytes(compress.zlibDecompress(z)))
print(compress.zlibCompress(text.toBytes("hello")))
```

```text
hello
[120, 156, 203, 72, 205, 201, 201, 7, 0, 6, 44, 2, 21]
```

### `compress.zlibDecompressAt(data, start, limit?)`

`zlibDecompressAt(data: u8[], start: integer, limit: integer = 0): (u8[], integer)`: the data of
the zlib stream that starts at `data[start]`, and the position just after the stream, for formats
that put such streams one after the other without their lengths (git's pack files). With `limit`
above 0, a stream that unpacks to more than `limit` bytes is an error, raised before the memory
fills up.

```aevium
import * as compress from internal.compress
import * as text from internal.text

const one = compress.zlibCompress(text.toBytes("one"))
const two = compress.zlibCompress(text.toBytes("two"))
const (first, next) = compress.zlibDecompressAt(one.concat(two), 0)
const (second, end) = compress.zlibDecompressAt(one.concat(two), next)
print(text.fromBytes(first), text.fromBytes(second), end == one.length + two.length)
```

```text
one two true
```

## Raw DEFLATE

### `compress.deflate(data, level)`

`deflate(data: u8[], level: integer = 6): u8[]`: the data as DEFLATE blocks, without any header
or checksum. The compressor finds repeats with hash chains (LZ77), then writes each block of
about 16000 matches and literals in whichever form is smallest: with the fixed Huffman code,
with a Huffman code made for that block, or stored as it is.

### `compress.inflate(data, limit?)`

`inflate(data: u8[], limit: integer = 0): u8[]`: the data of DEFLATE blocks (stored, fixed and dynamic Huffman).
Bytes after the last block are ignored. With `limit` above 0, data that unpacks to more than `limit` bytes is an
error, raised before the memory fills up.

```aevium
import * as compress from internal.compress

const data: u8[] = []
for (const i of 0..1000) {
    data.push(u8(i % 10))
}
for (const level of [0, 1, 9]) {
    const packed = compress.deflate(data, level)
    print(level, packed.length, compress.inflate(packed) == data)
}
```

```text
0 1005 true
1 20 true
9 20 true
```

## Brotli

### `compress.brotliDecompress(data, limit?)`

`brotliDecompress(data: u8[], limit: integer = 0): u8[]`: the data of a Brotli stream (RFC 7932: the `br` content
encoding, WOFF2 fonts), with the static dictionary and its word transforms. With `limit` above 0, data that unpacks to more
than `limit` bytes is an error, raised before the memory fills up. Damaged or truncated data is an error that names what is
wrong. There is no Brotli compressor.

```aevium
import * as compress from internal.compress
import * as text from internal.text

const packed: u8[] = [27, 16, 0, 248, 141, 148, 110, 222, 68, 85, 134, 150, 108, 32, 111, 1, 79, 28, 96, 28]
print(text.fromBytes(compress.brotliDecompress(packed)))
```

```text
hello hello hello
```

## ZIP

### `compress.zip(entries, level)`

`zip(entries: ZipEntry[], level: integer = 6): u8[]`: a ZIP archive of the entries, in their
order. Each one is deflated at `level`, or stored when that would not be smaller (level 0
stores all of them). Names are written as UTF-8. Every entry gets the date 1980-01-01 00:00 (the
earliest ZIP knows), so the same entries always give the same bytes. A name ending in `/` is a
folder.

### `compress.unzip(archive, limit?)`

`unzip(archive: u8[], limit: integer = compress.UNZIP_LIMIT): ZipEntry[]`: every entry of a ZIP archive, in the order of its central
directory, decompressed and checked against its CRC-32 and size. Folders are entries too (their
names end in `/` and they have no data). An entry whose name is absolute (`/etc/x`, `\x`), has a
drive letter (`C:x`), a `..` part (with either slash) or a NUL character is an error, so that
`folder + "/" + entry.name` never leaves `folder`; an entry that unpacks to more than its size
field says is stopped there. So is an archive whose entries share the same bytes. An archive whose entries are together
larger than `limit` bytes (by their size fields; 1 GiB unless you give another number, 0 for no limit) is an error before
anything is unpacked past it.

`compress.UNZIP_LIMIT` is that default, 1 GiB (1,073,741,824).

```aevium
import * as compress from internal.compress
import { ZipEntry } from internal.compress
import * as fs from internal.fs
import * as text from internal.text

const archive = compress.zip([
    new ZipEntry("readme.txt", text.toBytes("Hello from a zip file.\n")),
    new ZipEntry("data/", []),
    new ZipEntry("data/numbers.bin", [1, 2, 3, 4]),
])
fs.writeBytes("example.zip", archive)
for (const e of compress.unzip(fs.readBytes("example.zip"))) {
    print(e.name, e.data.length)
}
```

```text
readme.txt 23
data/ 0
data/numbers.bin 4
```

## `ZipEntry`

`new ZipEntry(name: string, data: u8[])`: one file of a ZIP archive.

- `name: string`: its path inside the archive, folders separated by `/`.
- `data: u8[]`: its bytes, uncompressed.

## `compress.adler32(data)`

`adler32(data: u8[]): u32`: the Adler-32 checksum, the one at the end of zlib data. The CRC-32
that gzip, ZIP and PNG use is [`hash.crc32`](internal-hash.md#hashcrc32data).

```aevium
import * as compress from internal.compress
import * as hash from internal.hash
import * as text from internal.text

print(hash.hex32(compress.adler32(text.toBytes("Wikipedia"))))
```

```text
11e60398
```

## Levels

`level` goes from 0 to 9; anything else is an error.

- **0**: no compression: the data is copied into stored blocks (5 bytes added per 65535).
- **1 to 3**: fast: few earlier places are tried for each repeat.
- **4 to 9**: also try whether starting a repeat one byte later gives a longer one; more places
  tried as the level goes up. **6** (the default) is a good balance; **9** is the smallest and
  slowest.

On native code, for a 330 KB source file: level 1 takes about 25 ms and gives 27% of the size,
level 6 about 65 ms (23%), level 9 about 145 ms (22.7%); `gunzip` takes about 10 ms.

## Errors

Damaged data throws an `Error` that names the function and what is wrong, and can be caught
with `try`:

```aevium
import * as compress from internal.compress

try {
    compress.gunzip([0x1f, 0x8b, 8, 0, 0, 0, 0, 0, 0, 255, 0x4b, 0x04])
} catch (e) {
    print(e.message)
}
try {
    compress.inflate([0x07])
} catch (e) {
    print(e.message)
}
```

```text
compress.gunzip: the data is too short for gzip data
compress.inflate: invalid block type 3
```

## Limits

- **No encryption**: an encrypted ZIP entry is an error.
- **No ZIP64**: archives and entries up to 4 GB and 65535 entries. Larger ones are an error.
- ZIP entries must be stored or deflated (methods 0 and 8); others (bzip2, LZMA, ...) are an error.
- Everything happens in memory: the whole input and the whole output are arrays.
- A zlib stream with a preset dictionary is not supported.
