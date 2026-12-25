# internal.hpack

> **In short.** HPACK (RFC 7541), the header compression of HTTP/2, written in Aevium with no
> input or output of its own: a `Decoder` turns header blocks into `(name, value)` lists, an
> `Encoder` turns lists into blocks. [internal.http2](internal-http2.md) uses it; most programs
> never call it themselves.

```text
import * as hpack from internal.hpack

const enc = new hpack.Encoder()
const block = enc.encode([(":method", "GET"), (":path", "/"), ("user-agent", "aevium")])
const dec = new hpack.Decoder()
print(dec.decode(block))        // [(":method", "GET"), (":path", "/"), ("user-agent", "aevium")]
```

Each side keeps a dynamic table between blocks, so one `Encoder` and one `Decoder` belong to one
direction of one connection, and blocks must be decoded in the order they were made.

## `hpack.Decoder(maxTableSize?, maxListSize?)`

`new hpack.Decoder(maxTableSize: integer = 4096, maxListSize: integer = 65536)`: a decoder whose
dynamic table may hold at most `maxTableSize` bytes (what this side announced as
SETTINGS_HEADER_TABLE_SIZE; a size update above it is an error) and that takes header lists of at
most `maxListSize` bytes (name, value and 32 per field, as RFC 7541 4.1 counts).

### `decoder.decode(block)`

`decode(block: u8[]): (string, string)[]`: the fields of one header block, in order. A block that
breaks a rule throws an `Error` beginning with `hpack.`; the decoder's table is then not to be
trusted (HTTP/2 ends the connection with COMPRESSION_ERROR).

### `decoder.tableSize()` and `decoder.tableCount()`

`tableSize(): integer`: the bytes the dynamic table holds now. `tableCount(): integer`: its entries.

## `hpack.Encoder(maxTableSize?, huffman?)`

`new hpack.Encoder(maxTableSize: integer = 4096, huffman: boolean = true)`: an encoder with a
dynamic table of at most `maxTableSize` bytes; strings are Huffman-coded when that is not longer
(`huffman: false`: never).

### `encoder.encode(fields)`

`encode(fields: (string, string)[]): u8[]`: the block for `fields` (names should be lowercase, as
HTTP/2 wants). A field the tables hold whole is indexed; `authorization`, `cookie` and
`proxy-authorization` are never indexed (6.2.3); a field larger than the table is not indexed;
every other field is added to the table.

### `encoder.encodeWith(fields, modes)`

`encodeWith(fields: (string, string)[], modes: integer[]): u8[]`: the same with the way of each
field given: `hpack.INDEX` (added to the table), `hpack.NO_INDEX` (not added) or
`hpack.NEVER_INDEX` (not added, and no later hop may add it).

### `encoder.setMaxTableSize(n)`

`setMaxTableSize(n: integer)`: a new table size (the peer's SETTINGS_HEADER_TABLE_SIZE, or less),
sent as a size update at the start of the next block (with the smallest size in between first).
`encoder.tableSize()` gives the bytes its table holds.

## `hpack.encodeInteger(value, prefixBits, flags)`

`encodeInteger(value: integer, prefixBits: integer, flags: integer): u8[]`: an HPACK integer
(5.1) with a `prefixBits`-bit prefix; `flags` are the bits of the first byte above the prefix.
`encodeInteger(1337, 5, 0)` is `[0x1f, 0x9a, 0x0a]`.

## `hpack.decodeInteger(data, prefixBits)`

`decodeInteger(data: u8[], prefixBits: integer): (integer, integer)`: the integer at the start of
`data` and how many bytes it took.

## `hpack.huffmanEncode(data)`

`huffmanEncode(data: u8[]): u8[]`: the bytes in the Huffman code of Appendix B, padded with ones.
`huffmanLength(data: u8[]): integer` (heading below) gives the length without encoding.

## `hpack.huffmanLength(data)`

`huffmanLength(data: u8[]): integer`: how many bytes `huffmanEncode(data)` gives.

## `hpack.huffmanDecode(data)`

`huffmanDecode(data: u8[]): u8[]`: the reverse; refuses the EOS symbol, padding longer than 7 bits
and padding that is not all ones.

## `hpack.entrySize(name, value)`

`entrySize(name: string, value: string): integer`: the size of a table entry: the bytes of the
name and the value, and 32.

## Constants

`hpack.INDEX`, `hpack.NO_INDEX`, `hpack.NEVER_INDEX` (the modes of `encodeWith`),
`hpack.DEFAULT_TABLE_SIZE` (4096) and `hpack.DEFAULT_MAX_LIST_SIZE` (65536).

## Errors

Every error is an `Error` whose message begins with `hpack.` and a word: `hpack.index` (index 0
or past the tables), `hpack.truncated` (the block ends inside a field), `hpack.integer` (more than
5 continuation bytes, or above 2^30), `hpack.huffman` (EOS, bad padding), `hpack.sizeUpdate` (after
a field, or above the limit), `hpack.listSize` (the list is too large; checked while strings are
decoded), `hpack.encode` (a mode list of the wrong length).

## Limits

Checked against all examples of RFC 7541 Appendix C (C.1 to C.6, both ways, byte for byte) and
against every truncation and many byte changes of them (only `hpack.` errors). Not constant-time:
it is not meant to hide which headers were sent from someone who can measure.

See also: [internal.http2](internal-http2.md), [internal.http](internal-http.md).
