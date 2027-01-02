# Strings

> **In short.** A string is a piece of text, of type `string`. Write it in
> double quotes `"..."`, single quotes `'...'`, or backticks `` `...` `` (a *template string*,
> which can hold `${values}` and span several lines). Strings never change: every method gives
> back a new string. Positions and lengths count characters, not bytes, from 0. Join strings with
> `+`; build text from other values with a template string.

**On this page**

- [Writing strings](#writing-strings)
- [Special characters (escapes)](#special-characters-escapes)
- [Template strings](#template-strings)
- [Joining and comparing](#joining-and-comparing)
- [Characters and positions](#characters-and-positions)
- [Strings never change](#strings-never-change)
- [Turning values into text and back](#turning-values-into-text-and-back)
- [All methods at a glance](#all-methods-at-a-glance)
- [Size: `length`, `isEmpty`](#size)
- [Searching: `includes`, `startsWith`, `endsWith`, `indexOf`, `lastIndexOf`](#searching)
- [Parts: `slice`, `at`, `chars`, `codePointAt`](#parts)
- [Cutting up: `split`, `lines`](#cutting-up)
- [Changing (new strings): `toUpperCase`, `toLowerCase`, `trim`, `trimStart`, `trimEnd`, `replaceAll`, `repeat`, `padStart`, `padEnd`](#changing)
- [More text tools](#more-text-tools)
- [What strings cannot do yet](#what-strings-cannot-do-yet)
- [Differences between targets](#differences-between-targets)
- [Common mistakes](#common-mistakes)

## Writing strings

```aevium
const a = "double quotes"
const b = 'single quotes: "quotes" inside need no backslash'
const c = `backticks`
const empty = ""
print(a)
print(b)
print(c, empty.length)
```

```text
double quotes
single quotes: "quotes" inside need no backslash
backticks 0
```

Double and single quotes mean exactly the same; choose whichever saves a backslash. A quoted
string must end on the line where it starts (error E0001 otherwise). Backtick strings can span
lines, and the line breaks become part of the text:

```aevium
const poem = `Roses are red,
  violets are blue.`
print(poem)
```

```text
Roses are red,
  violets are blue.
```

(The spaces at the start of the second line are kept too.)

## Special characters (escapes)

Inside any kind of string, a backslash `\` starts a special character:

| Write | Get |
|---|---|
| `\n` | a line break |
| `\t` | a tab |
| `\r` | a carriage return (the first half of a Windows line break, `\r\n`) |
| `\0` | the character with code 0 |
| `\\` | one backslash |
| `\"` `\'` `` \` `` | a quote or backtick that does not end the string |
| `\$` | a `$` that does not start `${` in a template string |
| `\u{1F600}` | the character with that Unicode number, written in hexadecimal (1 to 6 digits) |
| `\x41` | the character with that number, exactly two hexadecimal digits (`\xE9` is é, as in JavaScript) |
| `\u0041` | the character with that number, exactly four hexadecimal digits |

```aevium
print("one\ttwo\nthree")
print("a \\ b, \"q\", \u{41}\u{e9}\u{1F600}")
print("\x41\x42 \u00e9 \u20AC")
```

```text
one	two
three
a \ b, "q", Aé😀
AB é €
```

Any other letter after `\` is error E0004, and so are `\x` and `\u` with the wrong number of
digits:

```aevium fails
print("\x4")
```

```text
error[E0004]: invalid escape `\x4`
  --> main.av:1:8
   |
 1 | print("\x4")
   |        ^^^
   |
   = help: write exactly two hex digits, as in `\x41`; for other characters use `\u20AC` or `\u{1F600}`
```

### Raw strings: `r"..."`

A string with an `r` right before its opening quote is *raw*: a backslash in it is an ordinary
character, and nothing in it is replaced. It is the easy way to write Windows paths and regular
expressions. A raw string is written in double or single quotes and ends on its line; it cannot
contain its own quote character.

```aevium
print(r"C:\Users\ada\new")
print(r'\d+\.\d+' == "\\d+\\.\\d+")
```

```text
C:\Users\ada\new
true
```

(`r` alone, followed by a space and a string, is still a variable named `r`.)

## Template strings

A string in backticks is a *template string*: each `${expression}` in it is replaced by the
value of the expression, turned into text as `print` would show it.

```aevium
const name = "Ada"
const items = [1, 2]
print(`Hello ${name}, you have ${items.length + 1} messages`)
print(`list: ${items}, half: ${1.0 / 2.0}, none: ${null}, yes: ${true}`)
print(`price: \${not replaced}`)
```

```text
Hello Ada, you have 3 messages
list: [1, 2], half: 0.5, none: null, yes: true
price: ${not replaced}
```

Any expression works inside `${...}`, including calls and other strings. Inside an array, a
string is shown in quotes; on its own, it is not (`${"b"}` gives `b`, `${["b"]}` gives `["b"]`).

`${...}` does nothing inside quotes; Aevium warns you, and prints the text as it is:

```aevium name=quotes.av
print("total: ${1 + 1}")
```

```text
total: ${1 + 1}
```

The warning (shown when the program is checked or run):

```text
warning[W0002]: `${...}` only works inside backtick strings
  --> quotes.av:1:15
   |
 1 | print("total: ${1 + 1}")
   |               ^^ this is plain text in a quoted string
   |
   = help: use backticks to insert a value: `total: ${total}`
```

## Joining and comparing

`a + b` joins two strings. Both sides must be strings: `"age " + 36` is error E0304, whose help
points to template strings. `s += "more"` adds to a `let` variable.

`==` and `!=` compare the text: two strings with the same characters are equal, however they were
made. `<`, `<=`, `>`, `>=` compare by the Unicode number of each character, from the first
character on (the same order as [`sort`](arrays.md#xssort-and-xssortcompare)): `"B" < "a"`,
because all capital letters come before the small ones, and `"é" > "z"`.

```aevium
let s = "con"
s += "cat"
print(s, s == "concat", "apple" < "banana", "Zebra" < "apple", "a" <= "a")
```

```text
concat true true true true
```

For long texts built in many steps, collect the pieces in a `string[]` and `join("")` them at
the end: `s += x` in a loop copies the whole string each time on the interpreter (compiled code
is fast either way).

## Characters and positions

A string is a sequence of **characters**. Aevium counts characters as Unicode code points: `"é"`
is one character, `"😀"` is one character, although they take 2 and 4 bytes in the computer's
memory. `length`, positions, `slice` and `indexOf` all count characters.

- `s[i]` is the character at position `i`, as a one-character `string`. Positions start at 0.
  A position outside `0` to `s.length - 1` (including negative ones) stops the program with
  `string index out of bounds`.
- `for (const ch of s)` goes through the characters, each a one-character `string`.
- There is no separate "character" type.

```aevium
const word = "héllo"
print(word.length, word[0], word[1], word[word.length - 1])
for (const ch of "a😀b") {
    print(ch)
}
```

```text
5 h é o
a
😀
b
```

What a reader sees as one letter can be several code points: `"e\u{301}"` (an `e` followed by a
combining accent) looks like `é` but has `length` 2, and some emoji with a skin tone count as 2.

## Strings never change

No method changes a string; `toUpperCase()`, `replaceAll()` and the others give back a new one. A variable
declared with `let` can be given a new string (`s = s.toUpperCase()`), and that is how text "changes".

So `s[0] = "x"` is an error (E0321): build a new string instead, `s = "x" + s.slice(1)`.

## Turning values into text and back

- `string(value)` gives the text `print` would show: `string(42)` is `"42"`, `string(1.5)` is `"1.5"`.
- `integer(text)` and `number(text)` read a number from text, ignoring spaces around it. Text that
  is not a number stops the program (`cannot parse "abc" as an integer`). See
  [numbers](numbers.md#text-to-number) for the exact rules and [built-in functions](builtins.md).

```aevium
print(string(42) + "!", string(2.0), string(true), string([1, 2]))
print(integer(" 42 ") + 1, number("2.5") * 2.0, number("1e3"))
```

```text
42! 2.0 true [1, 2]
43 5.0 1000.0
```

## All methods at a glance

A method is called with a dot after the string: `s.trim()`. `s.length` is a property, read
without `()`. None of them changes the string.

| Method | Gives back |
|---|---|
| [`length`](#slength) (a property) | number of characters |
| [`isEmpty()`](#sisempty) | whether it is `""` |
| [`includes(text)`](#sincludestext) | `boolean` |
| [`startsWith(text)`](#sstartswithtext-and-sendswithtext) / [`endsWith(text)`](#sstartswithtext-and-sendswithtext) | `boolean` |
| [`indexOf(text)`](#sindexoftext) / [`lastIndexOf(text)`](#slastindexoftext) | a position, or `-1` |
| [`slice(start, end?)`](#sslicestart-end) | part of the string |
| [`at(index)`](#satindex) | one character, counting from the end when negative |
| [`chars()`](#schars) | the characters, as a `string[]` |
| [`codePointAt(index)`](#scodepointatindex) | the Unicode number of one character |
| [`split(separator)`](#ssplitseparator) | the pieces, as a `string[]` |
| [`lines()`](#slines) | the lines, as a `string[]` |
| [`toUpperCase()`](#stouppercase-and-stolowercase) / [`toLowerCase()`](#stouppercase-and-stolowercase) | capitals / small letters |
| [`trim()`](#strim-strimstart-strimend) / [`trimStart()`](#strim-strimstart-strimend) / [`trimEnd()`](#strim-strimstart-strimend) | without spaces around |
| [`replaceAll(from, to)`](#sreplaceallfrom-to) | every `from` replaced |
| [`repeat(times)`](#srepeattimes) | the string several times |
| [`padStart(length, fill?)`](#spadstartlength-fill-and-spadendlength-fill) / [`padEnd(length, fill?)`](#spadstartlength-fill-and-spadendlength-fill) | filled up to a length |

<a id="size"></a>

## Size

### `s.length`

`s.length: integer`: the number of characters (see [above](#characters-and-positions)). `""` has
length 0. It is a property: it is read without `()` and cannot be assigned. It counts code
points, not UTF-16 units as in TypeScript: `"😀".length` is 1 here.

```aevium
print("Ada".length, "".length, "héllo".length, "😀".length)
```

```text
3 0 5 1
```

For the number of bytes the text takes in UTF-8, use `text.toBytes(s).length`
([internal.text](internal-text.md)).

### `s.isEmpty()`

`s.isEmpty(): boolean`: `true` only for `""`. A string of spaces is not empty; check
`s.trim().isEmpty()` for "blank".

```aevium
print("".isEmpty(), " ".isEmpty(), " ".trim().isEmpty())
```

```text
true false true
```

<a id="searching"></a>

## Searching

All searches are exact: capitals and small letters differ (`"Hello".includes("hello")` is
`false`). To ignore case, compare `toLowerCase()` versions. For patterns, use
[internal.regex](internal-regex.md).

### `s.includes(text)`

`s.includes(text: string): boolean`: whether `text` occurs anywhere in `s`. Every string contains
`""`.

### `s.startsWith(text)` and `s.endsWith(text)`

`s.startsWith(text: string): boolean` and `s.endsWith(text: string): boolean`: whether `s`
begins or ends with `text`. Both are `true` for `""`.

```aevium
const file = "report.final.PDF"
print(file.includes("final"), file.includes("Final"), file.toLowerCase().endsWith(".pdf"))
print(file.startsWith("rep"), file.startsWith(""), "".includes(""))
```

```text
true false true
true true true
```

### `s.indexOf(text)`

`s.indexOf(text: string): integer`: the position (in characters) where the first `text` starts,
or `-1` if `text` does not occur. `indexOf("")` is `0`.

### `s.lastIndexOf(text)`

`s.lastIndexOf(text: string): integer`: the position where the last `text` starts, or `-1`.
`lastIndexOf("")` is `s.length`.

```aevium
const path = "docs/guide/intro.md"
print(path.indexOf("/"), path.lastIndexOf("/"), path.indexOf("x"))
print(path.slice(path.lastIndexOf("/") + 1))
print("héllo".indexOf("l"), "abc".indexOf(""), "abc".lastIndexOf(""))
```

```text
4 10 -1
intro.md
2 0 3
```

There is no search starting from a given position; search in a `slice` and add the offset.

<a id="parts"></a>

## Parts

### `s.slice(start, end?)`

`s.slice(start: integer, end?: integer): string`: the characters from position `start` up to,
**but not including**, position `end`; without `end`, up to the end. It works exactly like
[`slice` on arrays](arrays.md#xsslicestart-end):

- a negative position counts from the end (`-1` is the last character);
- positions past either end are moved to the end, so `slice` never stops the program;
- when `start` is at or after `end`, the result is `""`.

```aevium
const s = "Hello, world"
print(s.slice(0, 5))
print(s.slice(7))
print(s.slice(-5))
print(s.slice(0, -7))
print("[" + s.slice(5, 2) + "]", s.slice(-100, 2), s.slice(3, 1000))
```

```text
Hello
world
world
Hello
[] He lo, world
```

`s[start..end]` is the same as `s.slice(start, end)`, and `s[start..=last]` includes the
character at `last`; either bound may be left out (`s[2..]`, `s[..3]`). See
[ranges](ranges.md#slices-xsab).

```aevium
const s = "Hello, world"
print(s[0..5], s[7..], s[..=4], s[-5..])
```

```text
Hello world Hello world
```

### `s.at(index)`

`s.at(index: integer): string`: the character at `index`, like `s[index]`, except that a
negative index counts from the end: `s.at(-1)` is the last character. An index outside the
string stops the program with `string index out of bounds`.

```aevium
const word = "héllo"
print(word.at(0), word.at(-1), word.at(-2))
```

```text
h o l
```

### `s.chars()`

`s.chars(): string[]`: the characters as an array of one-character strings. `"".chars()` is
`[]`. Useful for the array methods (`reverse`, `filter`, ...).

```aevium
const letters = "stressed".chars()
letters.reverse()
print("héllo".chars(), letters.join(""))
```

```text
["h", "é", "l", "l", "o"] desserts
```

### `s.codePointAt(index)`

`s.codePointAt(index: integer): integer`: the Unicode number (code point) of the character at
`index`: `65` for `"A"`, `233` for `"é"`. Unlike TypeScript's `codePointAt`, it never gives
`undefined`: an index outside the string stops the program with
`string index out of bounds`. There is no `charCodeAt`. The opposite is `text.fromCode(65)`, which gives `"A"`
([internal.text](internal-text.md)).

```aevium
print("A".codePointAt(0), "abc".codePointAt(2), "é".codePointAt(0), "😀".codePointAt(0))
```

```text
65 99 233 128512
```

<a id="cutting-up"></a>

## Cutting up

### `s.split(separator)`

`s.split(separator: string): string[]`: cuts `s` at every `separator` and gives the pieces in
between, without the separators. It is the opposite of [`join`](arrays.md#xsjoinseparator).

- Two separators next to each other give an empty piece: `"a,,b"` gives `["a", "", "b"]`.
  A separator at the start or end gives an empty first or last piece.
- When `separator` does not occur, the result is `[s]`; `"".split(",")` is `[""]` (one empty
  piece, not none).
- `split("")` cuts between every two characters, like `chars()`.
- Splitting on spaces does not merge several spaces: `"a  b".split(" ")` has an empty piece in
  the middle. Use `filter` to drop empty pieces, or [internal.regex](internal-regex.md)'s `split`
  with `\s+`.

```aevium
print("a,b,c".split(","))
print("a,,b,".split(","))
print("abc".split(""), "abc".split("-"), "".split(","))
print("a  b".split(" "), "a  b".split(" ").filter(w => !w.isEmpty()))
```

```text
["a", "b", "c"]
["a", "", "b", ""]
["a", "b", "c"] ["abc"] [""]
["a", "", "b"] ["a", "b"]
```

### `s.lines()`

`s.lines(): string[]`: cuts the text into lines, at `\n` and at `\r\n` (so files written on
Windows work too). The line breaks are not part of the lines. A final line break does not add an
empty line at the end; `"".lines()` is `[]`.

```aevium
print("one\ntwo\r\nthree\n".lines())
print("".lines(), "\n\n".lines(), "no break".lines())
```

```text
["one", "two", "three"]
[] ["", ""] ["no break"]
```

<a id="changing"></a>

## Changing

These give back a new string; `s` itself stays as it was.

### `s.toUpperCase()` and `s.toLowerCase()`

`s.toUpperCase(): string` and `s.toLowerCase(): string`: the text in capital or small letters. Letters with
accents and other alphabets are handled (`"é"` becomes `"É"`); characters without a case stay as
they are. One character can become two: `"straße".toUpperCase()` is `"STRASSE"`.

```aevium
print("Hello, Wörld!".toUpperCase(), "ÀB C".toLowerCase(), "straße".toUpperCase())
```

```text
HELLO, WÖRLD! àb c STRASSE
```

### `s.trim()`, `s.trimStart()`, `s.trimEnd()`

`s.trim(): string` removes white space (spaces, tabs, line breaks) at both ends;
`trimStart()` only at the start, `trimEnd()` only at the end. Space in the middle stays.

```aevium
const s = "  \t two  words \n"
print("[" + s.trim() + "]", "[" + s.trimStart() + "]", "[" + s.trimEnd() + "]")
```

```text
[two  words] [two  words 
] [  	 two  words]
```

### `s.replaceAll(from, to)`

`s.replaceAll(from: string, to: string): string`: a copy with **every** `from` replaced by `to`.
There is no `replace` that changes only the first one. When `from` does not occur, the copy is the same text. Matching is exact; for
patterns use `regex.replace` ([internal.regex](internal-regex.md)).

```aevium
print("a-b-c".replaceAll("-", " + "), "aaa".replaceAll("aa", "b"), "abc".replaceAll("x", "y"))
print("Hello".replaceAll("l", ""))
```

```text
a + b + c ba abc
Heo
```

(`"aaa".replaceAll("aa", "b")` gives `"ba"`: after a match, the search goes on after it.)

An empty `from` gives different results on different targets (see
[below](#differences-between-targets)); do not use it.

### `s.repeat(times)`

`s.repeat(times: integer): string`: `s` written `times` times in a row. `repeat(0)` is `""`. A
negative count stops the program: `cannot repeat a string a negative number of times (-1)`.

```aevium
print("ab".repeat(3), "[" + "x".repeat(0) + "]", "-".repeat(10))
```

```text
ababab [] ----------
```

### `s.padStart(length, fill?)` and `s.padEnd(length, fill?)`

`s.padStart(length: integer, fill?: string): string` adds `fill` in front until the string is
`length` characters long; `padEnd` adds it at the back. Without `fill`, a space is used.

- When `s` is already `length` characters or longer, it is given back unchanged (never cut).
- A `fill` of several characters is repeated and cut to fit: `"7".padStart(6, "ab")` is
  `"ababa7"`.
- An empty `fill` adds nothing.

```aevium
print("7".padStart(3, "0"), "42".padStart(5) + "|", "ab".padEnd(5, ".") + "|")
print("12345".padStart(3, "0"), "7".padStart(6, "ab"), "7".padStart(3, ""))
```

```text
007    42| ab...|
12345 ababa7 7
```

This is how to line up columns: `name.padEnd(10)` and `string(price).padStart(8)`.

## More text tools

- [internal.text](internal-text.md): bytes (`toBytes`, `fromBytes`), a character from its
  number (`fromCode`), number formatting (`format(x, digits)`), bases (`toBase`, `toHex`),
  Base64, UTF-16, and character tests (`isDigit`, `isLetter`, `isSpace`, ...).
- [internal.regex](internal-regex.md): patterns (`test`, `find`, `findAll`, `replace`, `split`).
- [internal.json](internal-json.md): text to and from JSON.
- [Arrays](arrays.md#xsjoinseparator): `join` puts strings together.

## What strings cannot do yet

Aevium has no ... yet:

- a "character" type: one character is a one-character `string`;
- negative indexes `s[-1]` (use `s.at(-1)`);
- `reverse()` and `count(text)` on strings (use `chars()` with `reverse()` and `join("")`, or
  `split(text).length - 1`);
- searching from a position (`indexOf(text, from)`), and case-insensitive search;
- raw template strings (raw strings are written in quotes: `r"..."`);
- formatting with a pattern such as `"%5.2f"` (use template strings, `padStart` and
  `text.format`);
- a string builder type (collect pieces in an array and `join("")`).

## Differences between targets

Every target gives the same text, but for `toUpperCase` and `toLowerCase`: on firmware (`-t thumb`, `-t riscv`) they use a
smaller table, and on JS, wasm and Python an older Node, browser or Python does not know the case of the newest letters
([targets](targets.md#known-differences-between-targets)).

An empty search text changes nothing: `s.replaceAll("", x)` is `s` (JavaScript puts `x` between all characters).

## Common mistakes

**Joining a string and a number with `+`.**

```aevium fails name=age.av
const age = 36
print("I am " + age + " years old")
```

```text
error[E0304]: cannot apply `+` to `string` and `integer`
  --> age.av:2:7
   |
 2 | print("I am " + age + " years old")
   |       ^^^^^^^^^^^^^ invalid operands
   |       ------- this is a `string`
   |                 --- this is an `integer`
   |
   = help: to build a string from other values, use a template string: `text ${value}`
```

Write `` `I am ${age} years old` ``, or `"I am " + string(age)`.

**Assigning the length.** `length` is read-only; a string is a value, so build a new one.

```aevium fails
let s = "hello"
s.length = 3
```

```text
error[E0321]: cannot assign to `s.length`
  --> main.av:2:1
   |
 2 | s.length = 3
   | ^^^^^^^^ the length is read-only
   |
   = note: an array's length changes with `push`, `pop`, `insert`, `remove` and `clear`; a string is a value
   = help: to keep the first `n` elements write `xs = xs.slice(0, n)`; to empty it, `xs.clear()`
```

Calling it is a mistake too: `s.length()` is error E0317 (`length` is a property, not a method).

**Reading past the end.** The last character is `s[s.length - 1]`.

```aevium fails
const s = "abc"
print(s[3])
```

```text

panic: string index out of bounds: the length is 3 but the index is 3
 --> main.av:2:7
   |
 2 | print(s[3])
   |       ^

stack trace (most recent call first):
    0: <top level>      at main.av:2:7
```

**Expecting a method to change the string.** `name.toUpperCase()` alone does nothing useful: it makes
a new string and throws it away. Write `name = name.toUpperCase()` (with `let name`), or use the
result directly.

See also: [arrays](arrays.md), [internal.text](internal-text.md),
[internal.regex](internal-regex.md), [numbers](numbers.md).
