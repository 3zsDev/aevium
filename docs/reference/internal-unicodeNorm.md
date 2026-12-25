# internal.unicodeNorm

> **In short.** Unicode normalization (UAX #15): the NFC, NFD, NFKC and NFKD forms of a string, from the
> decompositions, combining classes and compositions of the Unicode Character Database 18.0.0. Written in Aevium;
> works on every target and in every task. internal.jsBuiltins (`String.prototype.normalize`, Intl.Collator) and
> internal.cookies (host names) use it.

```aevium
import * as un from internal.unicodeNorm

const s = "Bu\u{308}cher"
print(un.normalizeText(s, "NFC") == "B\u{FC}cher", un.normalizeText("\u{FB01}", "NFKC"))
print(un.decompose("\u{E9}", false), un.combiningClass(0x301))
```

```text
true fi
[101, 769] 230
```

**On this page**

- [`normalizeText`](#unnormalizetexts-form) · [`decompose`](#undecomposes-compat) · [`combiningClass`](#uncombiningclassc) · [`tableEntry`](#untableentrytable-key) · [`hexValue`](#unhexvalues)

The tables are constant strings, read where they are (a binary search on the first entry of each chunk): nothing is
built at the start or on first use, so importing the module costs nothing until a string is normalised, and a task
other than the main one may normalise too. A string whose code points are all below U+0300 is its own NFC and is
given back as it is.

### `un.normalizeText(s, form)`

`s` in the normalization form `form`: `"NFC"` (canonical decomposition, then composition), `"NFD"` (canonical
decomposition), `"NFKC"` or `"NFKD"` (the same with the compatibility decompositions too). Another form is taken as
NFC.

### `un.decompose(s, compat)`

The code points of the NFD form of `s` (with `compat`, of NFKD): every code point decomposed fully (Hangul syllables by
arithmetic), then each run of combining marks put in the canonical order (by combining class, stable).

### `un.combiningClass(c)`

The canonical combining class of the code point `c` (0 for starters, which most code points are; 230 for marks
above, 220 for marks below, ...).

### `un.tableEntry(table, key)`

The search the generated tables of this module and of [internal.idna](internal-idna.md) share: a table is a list of
chunks, each `;`-separated entries in the order of the hexadecimal number they start with; the result is the entry
with the largest such number at most `key`, or `""` when every one is larger.

### `un.hexValue(s)`

The value of the hexadecimal digits (`0`-`9`, `A`-`F`, `a`-`f`) at the start of `s`; 0 when it starts with none.

## The data

Generated between `BEGIN GENERATED UNICODE NORMALIZATION` and `END GENERATED UNICODE NORMALIZATION` at the end of
lib/text/unicodeNorm.av by `av run tools/genUnicodeNorm.av -- <ucd folder>` from UnicodeData.txt and
DerivedNormalizationProps.txt (Unicode License V3, lib/THIRD_PARTY_NOTICES.md): `NORM_DECOMP` (one-level
decompositions, canonical `=` or compatibility `~`), `NORM_CCC` (combining class ranges) and `NORM_COMPOSE` (the
primary composites, keyed by first * 2^21 + second). Regenerate it together with [internal.idna](internal-idna.md),
internal.bidi and internal.jsRegExp's property data when Unicode moves.
