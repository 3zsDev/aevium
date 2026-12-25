# internal.text

> **In short.** Helpers for text that go beyond the [string methods](strings.md): text and bytes
> (`toBytes`, `fromBytes`, `toUtf16`, `fromUtf16`), characters and their numbers
> (`fromCode`), numbers in other bases (`toBase`, `fromBase`), hexadecimal and Base64 for
> bytes, character tests (`isDigit`, `isLetter`, ...), and `format(x, digits)` for numbers.

**On this page**

- [Bytes and encodings](#bytes-and-encodings): [`toBytes`](#texttobytess-and-textfrombytesdata), [`fromBytes`](#texttobytess-and-textfrombytesdata), [`toUtf16`, `fromUtf16`](#texttoutf16s-and-textfromutf16units), [`fromCode`](#textfromcodecode)
- [Bases](#bases): [`toBase`](#texttobasen-base-digits), [`fromBase`](#textfrombasetext-base), [`toHex`, `fromHex`](#texttohexdata-and-textfromhextext), [`toBase64`, `fromBase64`](#texttobase64data-and-textfrombase64text)
- [Character tests](#character-tests): [`isDigit` ... `isLower`](#textisdigits-textisletters-textisalphanumerics-textisspaces-textisuppers-textislowers)
- [Numbers as text](#numbers-as-text): [`format`](#textformatx-digits)

## Bytes and encodings

Computers store text as bytes. Aevium strings use **UTF-8**, where plain English letters take one
byte each and other characters two to four.

<a id="texttobytess-and-textfrombytesdata"></a>

### `text.toBytes(s)` and `text.fromBytes(data)`

`toBytes(s: string): u8[]`: the UTF-8 bytes of the string. `fromBytes(data: u8[]): string`: the
string those bytes spell; bytes that are not valid UTF-8 become `�` (the replacement character).

### `text.toUtf16(s)` and `text.fromUtf16(units)`

`toUtf16(s: string): u16[]`: the string in UTF-16, the form Windows and JavaScript use inside
(characters beyond the first 65536, like emoji, take two units). `fromUtf16(units: u16[]):
string`: the reverse.

### `text.fromCode(code)`

`fromCode(code: integer): string`: the one-character string with this Unicode number:
`fromCode(65)` is `"A"`. The reverse of [`s.codePointAt(i)`](strings.md#scodepointatindex). Numbers that
are not characters (negative, or 55296 to 57343, which UTF-16 reserves) stop the program:
`invalid character code -1`.

```aevium
import * as text from internal.text

print(text.toBytes("hé"), text.fromBytes([104, 195, 169]), text.toBytes("😀").length)
print(text.toUtf16("hé😀"), text.fromUtf16([104, 233]))
print(text.fromCode(65), text.fromCode(233), "A".codePointAt(0))
```

```text
[104, 195, 169] hé 4
[104, 233, 55357, 56832] hé
A é 65
```

## Bases

### `text.toBase(n, base, digits?)`

`toBase(n: integer, base: integer, digits?: integer): string`: `n` written in a base from 2 to
36, using `0-9` then `a-z`. With `digits`, zeros are added in front up to that many digits (never
cut). Negative numbers get a `-`. A base outside 2 to 36 stops the program (`toBase needs a base
from 2 to 36 (got 1)`).

### `text.fromBase(text, base)`

`fromBase(text: string, base: integer): integer`: reads a whole number written in a base from
2 to 36; capital and small letters both work, and a leading `-` is allowed. Anything else stops
the program: `` `12` is not a base-2 number ``.

```aevium
import * as text from internal.text

print(text.toBase(255, 16), text.toBase(5, 2, 8), text.toBase(-255, 16), text.toBase(35, 36))
print(text.fromBase("ff", 16), text.fromBase("FF", 16), text.fromBase("-101", 2), text.fromBase("z", 36))
try {
    print(text.fromBase("12", 2))
} catch (e) {
    print(e.message)
}
```

```text
ff 00000101 -ff z
255 255 -5 35
`12` is not a base-2 number
```

### `text.toHex(data)` and `text.fromHex(text)`

`toHex(data: u8[]): string`: the bytes as hexadecimal, two small-letter characters per byte.
`fromHex(text: string): u8[]`: the reverse; capitals work; an odd number of characters or a
non-hex character stops the program (`invalid hexadecimal text: it needs two characters per
byte`).

### `text.toBase64(data)` and `text.fromBase64(text)`

`toBase64(data: u8[]): string`: the bytes as Base64, the standard way to put binary data in text
(e-mail attachments, data URLs), with `=` padding. `fromBase64(text: string): u8[]`: the reverse;
invalid text stops the program (`invalid Base64 text`).

```aevium
import * as text from internal.text

print(text.toHex([72, 105, 10]), text.fromHex("48690A"))
print(text.toBase64(text.toBytes("Hi!")), text.toBase64(text.toBytes("Hi")), text.fromBytes(text.fromBase64("SGk=")))
```

```text
48690a [72, 105, 10]
SGkh SGk= Hi
```

## Character tests

### `text.isDigit(s)`, `text.isLetter(s)`, `text.isAlphanumeric(s)`, `text.isSpace(s)`, `text.isUpper(s)`, `text.isLower(s)`

Each takes a string and gives `true` when **every** character passes (and `false` for `""`), so
they work on single characters and on whole words:

| Test | Passes for |
|---|---|
| `isDigit` | `0` to `9` only |
| `isLetter` | letters of the Latin, Greek and Cyrillic alphabets, with accents |
| `isAlphanumeric` | letters and digits |
| `isSpace` | space, tab, line breaks |
| `isUpper` / `isLower` | capital / small letters (a digit is neither) |

Characters of other scripts (Chinese, Arabic digits) are not letters or digits for these tests.

```aevium
import * as text from internal.text

print(text.isDigit("123"), text.isDigit("12a"), text.isDigit(""), text.isLetter("héλЖ"), text.isLetter("中"))
print(text.isAlphanumeric("a1"), text.isSpace(" \t\n"), text.isUpper("AB"), text.isUpper("A1"), text.isLower("ab"))
const word = "R2D2"
print(word.chars().filter(c => text.isDigit(c)).join(""))
```

```text
true false false true false
true true true false true
22
```

## Numbers as text

### `text.format(x, digits)`

`format(x: number, digits: integer): string`: `x` with exactly `digits` digits after the decimal
point, rounding halves away from zero (an `integer` written in the program is accepted too). With
`0` digits, no point. A negative `digits` counts as `0`. See
[numbers](numbers.md#formatting-numbers-as-text) for more on formatting.

```aevium
import * as text from internal.text

print(text.format(3.14159, 2), text.format(2.0, 0), text.format(-1.005, 2), text.format(1e-10, 3), text.format(5, 1))
```

```text
3.14 2 -1.00 0.000 5.0
```

## Differences between targets

The same on all targets, except `text.format(1e21, 2)` (all digits on the interpreter and native,
`1e+21` on JS and wasm).

See also: [strings](strings.md), [numbers](numbers.md), [internal.fs](internal-fs.md),
[internal.regex](internal-regex.md).
