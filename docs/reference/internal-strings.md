# internal.strings

> **In short.** What the string methods lack: `stripPrefix` and `stripSuffix` (cut a known start or
> end off), `splitOnce` (cut at the first separator), `indexFrom` (find from a position), and
> `u64ToBase` / `u64FromBase` (digits of an unsigned 64-bit number: `text.toBase` takes an
> `integer`, which stops at 2^63). Written in Aevium; works on every target.

```aevium
import * as strings from internal.strings

print(strings.stripPrefix("--release", "--"), strings.splitOnce("key=value", "="))
print(strings.u64ToBase(0xDEAD_BEEF_CAFE_F00D, 16))
```

```text
release ("key", "value")
deadbeefcafef00d
```

**On this page**

- [`stripPrefix`](#stringsstripprefixs-prefix) · [`stripSuffix`](#stringsstripsuffixs-suffix) · [`splitOnce`](#stringssplitonces-separator) · [`indexFrom`](#stringsindexfroms-needle-from) · [`u64ToBase`](#stringsu64tobasen-base-digits) · [`u64FromBase`](#stringsu64frombases-base)

Positions count characters, like every string position in the language.

### `strings.stripPrefix(s, prefix)`

`s` without `prefix` at its start, or `null` when `s` does not start with it.

### `strings.stripSuffix(s, suffix)`

`s` without `suffix` at its end, or `null` when `s` does not end with it.

### `strings.splitOnce(s, separator)`

`s` cut at the first `separator`: a tuple of the text before and the text after it, or `null` when
`separator` does not occur.

### `strings.indexFrom(s, needle, from)`

The position of the first `needle` at or after position `from`, or -1. A `from` below 0 counts as
0; a `from` past the end finds nothing. It copies the rest of the string, so it is not for a
scan that restarts at every character.

### `strings.u64ToBase(n, base, digits?)`

The `u64` `n` written in a base from 2 to 36 (lower-case letters), with zeros in front up to
`digits` digits. Any other base is an error.

### `strings.u64FromBase(s, base)`

The `u64` written in `s` (digits in a base from 2 to 36, either case), or `null` when `s` is
empty, has another character, or the number does not fit in a `u64`.

### `strings.percentEncode(s)`

`s` as it may stand inside a web address, for example as a value after `?q=`: every byte of its
UTF-8 form but letters, digits and `-_.~` is written `%XX`.

### `strings.percentDecode(s)`

`s` with every `%XX` read back, or `null` when a `%` has no two hex digits after it or the bytes
are not UTF-8. A `+` stays a `+`.

```aevium
import * as strings from internal.strings

const q = strings.percentEncode("tea & milk")
print(`https://example.com/?q=${q}`)
print(strings.percentDecode(q) ?? "not readable")
```

```text
https://example.com/?q=tea%20%26%20milk
tea & milk
```
