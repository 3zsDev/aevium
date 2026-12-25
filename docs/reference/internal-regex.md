# internal.regex

> **In short.** Regular expressions: patterns that describe text, such as "one or more digits"
> (`[0-9]+`). `test` asks whether a pattern occurs, `find` / `findAll` give the matching text,
> `groups` gives the parts in `( )`, `replace` replaces every match, and `split` cuts at every
> match. Patterns are strings, so a backslash is written twice: `"\\d+"`.

**On this page**: [writing patterns](#writing-patterns) · [`test`](#regextestpattern-text) ·
[`find`](#regexfindpattern-text) · [`findAll`](#regexfindallpattern-text) ·
[`groups`](#regexgroupspattern-text) · [`replace`](#regexreplacepattern-text-replacement) ·
[`split`](#regexsplitpattern-text) · [differences and limits](#differences-and-limits)

## Writing patterns

| Pattern | Matches |
|---|---|
| `abc` | the text `abc` |
| `.` | any one character (except a line break) |
| `[abc]`, `[a-z]`, `[^0-9]` | one of these characters / a range / anything but |
| `\d`, `\w`, `\s` | a digit, a "word" character (`a-z A-Z 0-9 _`), white space |
| `\D`, `\W`, `\S` | the opposites |
| `x*`, `x+`, `x?` | `x` zero or more times, one or more, optional |
| `x{3}`, `x{2,5}` | exactly 3, from 2 to 5 |
| `^`, `$` | the start / end of the text |
| `\b` | a word boundary |
| `a\|b` | `a` or `b` |
| `( ... )` | a group, for `groups` and `$1` in `replace` |
| `(?i)` at the start | ignore capitals |
| `\.`, `\(`, `\\` | a character that otherwise has a meaning |

Inside an Aevium string, each `\` of the pattern is written `\\`: the pattern `\d+` is the string
`"\\d+"`. An invalid pattern stops the program: ``invalid regular expression `(` ``.

### `regex.test(pattern, text)`

`test(pattern: string, text: string): boolean`: whether the pattern matches anywhere in the text.
Use `^...$` to require the whole text to match.

### `regex.find(pattern, text)`

`find(pattern: string, text: string): string || null`: the first matching text, or `null`.

### `regex.findAll(pattern, text)`

`findAll(pattern: string, text: string): string[]`: every match, in order, without overlaps.
`[]` when there is none.

```aevium
import * as regex from internal.regex

print(regex.test("[0-9]+", "abc123"), regex.test("^[0-9]+$", "abc123"), regex.test("(?i)HELLO", "hello"))
print(regex.find("[0-9]+", "ab12cd345"), regex.find("x", "abc"), regex.find("\\d{4}-\\d{2}", "on 2026-11 ok"))
print(regex.findAll("[0-9]+", "a1b22c333"), regex.findAll("x", "abc"), regex.find("\\bcat\\b", "concat, cat!"))
```

```text
true false true
12 null 2026-11
["1", "22", "333"] [] cat
```

### `regex.groups(pattern, text)`

`groups(pattern: string, text: string): string[] || null`: for the first match, an array with the
whole match followed by the text of each `( )` group, in order; `null` when there is no match. A
group that took part in nothing gives `""`.

```aevium
import * as regex from internal.regex

const g = regex.groups("(\\w+)@(\\w+)\\.com", "write to ada@site.com today")
if (g != null) {
    print(g, g[1], g[2])
}
print(regex.groups("(a)(b)?", "a"), regex.groups("z", "abc"))
```

```text
["ada@site.com", "ada", "site"] ada site
["a", "a", ""] null
```

### `regex.replace(pattern, text, replacement)`

`replace(pattern: string, text: string, replacement: string): string`: the text with **every**
match replaced. In `replacement`, `$1`, `$2`, ... stand for the groups and `$$` for one `$`.

### `regex.split(pattern, text)`

`split(pattern: string, text: string): string[]`: the pieces between matches, like the string
method [`split`](strings.md#ssplitseparator) but with a pattern. `split(",", "")` is `[""]`.

```aevium
import * as regex from internal.regex

print(regex.replace("(\\w+) (\\w+)", "hello world", "$2 $1"), regex.replace("o", "foo", "0"), regex.replace("a", "banana", "$$"))
print(regex.split("\\s*,\\s*", "a , b,c"), regex.split("\\s+", "one  two   three"))
```

```text
world hello f00 b$n$n$
["a", "b", "c"] ["one", "two", "three"]
```

## Differences and limits

- `\w`, `\d` and `\b` know only ASCII: `regex.find("\\w+", "héllo")` is `"h"`. Use a class such
  as `[a-zA-Zà-ÿ]` for accented letters.
- Lookahead (`(?=...)`, `(?!...)`), lookbehind (`(?<=...)`, `(?<!...)`) and backreferences
  (`\1`, `\k<name>`) are not supported: the program stops with
  ``invalid regular expression `a(?=b)` `` on every target. Atomic groups (`(?>...)`) and a
  count with no lower bound (`a{,3}`) are invalid too. Non-capturing groups `(?:...)` and lazy
  quantifiers (`a+?`) work.
- A pattern may not get too big: a count is at most 1000, a pattern at most a million steps when its
  counts are written out, and at most 100 operators may follow one another (`a****`).
- Named groups `(?<year>...)` are accepted but behave like plain groups: `groups` returns them
  by position and `replace` uses `$1`, `$2`; there is no lookup by name and no `$<year>`.
- Empty matches differ from JavaScript: `findAll("a*", "baac")` is `["", "aa", ""]` (JavaScript's
  `matchAll` gives four matches), and `split("x*", "abc")` is `["", "a", "b", "c", ""]` where
  JavaScript's `"abc".split(/x*/)` is `["a", "b", "c"]`. Avoid patterns that can match nothing.
- `.` matches one whole character, not half of a UTF-16 pair: `findAll(".", "😀")` is `["😀"]`
  (JavaScript without the `u` flag gives two pieces).
- A character can be written by its number: `\xHH` (two hex digits), `\uHHHH` (four) or
  `\u{H...}` (one to six), also inside a class: `[^\x00-\x7F]+` finds what is not ASCII.
  `\x{...}` is an invalid pattern; write `\u{...}`.
- Unicode property classes (`\p{L}`, `\P{N}`) are an invalid pattern on every target (the native
  engine has no Unicode tables). Use explicit ranges, such as `[a-zA-ZÀ-ɏ]`.
- A pattern is compiled again on every call; there is no compiled-pattern object yet. Named
  groups cannot be read by name.

See also: [strings](strings.md), [internal.text](internal-text.md).
