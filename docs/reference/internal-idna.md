# internal.idna

> **In short.** The tables of UTS 46 (Unicode IDNA Compatibility Processing) behind
> [internal.cookies](internal-cookies.md)'s `idnaToAscii`, `idnaToUnicode` and `hostToAscii`: each code point's
> status and mapping, the marks, the viramas and what NFC may join, for Unicode 18.0.0. Written in Aevium; works on
> every target and in every task.

```aevium
import * as idna from internal.idna

print(idna.idnaStatus(0x41), idna.idnaStatus(0x61), idna.idnaStatus(0xAD))
print(idna.isMark(0x301), idna.isVirama(0x94D), idna.mayCombine(0x301), idna.mayCombine(0x61))
```

```text
m61 v i
true true true false
```

**On this page**

- [`idnaStatus`](#idnaidnastatuscp) · [`isMark`](#idnaismarkcp) · [`isVirama`](#idnaisviramacp) · [`mayCombine`](#idnamaycombinecp)

The processing itself (mapping, NFC, the validity criteria, Punycode) is internal.cookies's; this module only
answers questions about one code point. The tables are constant strings read where they are
([internal.unicodeNorm](internal-unicodeNorm.md) `tableEntry`): nothing is built at the start.

### `idna.idnaStatus(cp)`

The UTS 46 status of the code point `cp`: `"v"` valid (a deviation too: there is no transitional processing), `"d"`
disallowed, `"i"` ignored, or `"m"` and the hexadecimal code points it is mapped to, `,`-separated (`"m61"` for `A`).

### `idna.isMark(cp)`

Whether `cp` is a mark (General_Category Mn, Mc or Me): a label may not start with one.

### `idna.isVirama(cp)`

Whether `cp` is a virama (Canonical_Combining_Class 9), after which ZERO WIDTH (NON-)JOINER may stand (RFC 5892).

### `idna.mayCombine(cp)`

Whether NFC may join `cp` to the code point before it (a combining class other than 0, the second code point of a
canonical pair, a Hangul vowel or final consonant): a string with none of them is in NFC when each of its code points
is.

## The data

Generated between `BEGIN GENERATED IDNA` and `END GENERATED IDNA` at the end of lib/net/idna.av by
`av run tools/genIdnaData.av -- <IdnaMappingTable.txt> <UnicodeData.txt>` (Unicode License V3,
lib/THIRD_PARTY_NOTICES.md): `IDNA_DATA`, `IDNA_MARKS`, `IDNA_VIRAMA`, `IDNA_COMBINING`.
