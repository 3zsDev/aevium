# internal.term

> **In short.** The terminal: colors and styles (`red`, `bold`, `rgb`, ...), whether to use them
> (`colorEnabled`, `setColor`), clearing the screen or a line, moving the cursor, and a
> `ProgressBar`. Every function **gives back text** (with the terminal's escape codes inside) for
> you to `print` or `process.write`; colors are left out automatically when the output is not a
> terminal. Written in Aevium; works on every target.

**On this page**: [when colors are used](#when-colors-are-used) · [colors and styles](#colors-and-styles) ·
[measuring colored text](#measuring-colored-text) · [the cursor and the screen](#the-cursor-and-the-screen) ·
[`ProgressBar`](#progressbar)

```text
import * as term from internal.term

print(term.red("failed"), term.bold("important"), term.green("ok"))
```

(Where the output is not a terminal, such as a file, the words are printed without color.)

## When colors are used

### `term.colorEnabled(stream?)`

`colorEnabled(stream: integer = 1): boolean`: whether color and cursor codes are produced, for
standard output (or `2`, the error output). In this order: what `setColor` said, if it was
called; otherwise not when the environment variable `NO_COLOR` is set; otherwise yes when
`FORCE_COLOR` is set; otherwise only when the stream is a terminal (`process.isTerminal`) and
`TERM` is not `dumb`.

### `term.setColor(on)`

`setColor(on: boolean)`: turns codes on or off for the rest of the program, whatever the
terminal. The choice is one setting for every task ([concurrency](concurrency.md)).

### `term.detectColor()`

`detectColor()`: goes back to deciding by the rules above.

When colors are off, every function below gives its text unchanged (and the cursor functions give
`""`).

```aevium
import * as term from internal.term

print(term.colorEnabled(), term.red("plain here"))
term.setColor(true)
const r = term.red("err")
print(r.length, term.strip(r), term.visibleLen(r), term.colorEnabled())
term.detectColor()
print(term.colorEnabled())
```

```text
false plain here
13 err 3 true
false
```

## Colors and styles

### `term.red(text)`, `term.green(text)`, `term.yellow(text)`, `term.blue(text)`, `term.magenta(text)`, `term.cyan(text)`, `term.white(text)`, `term.black(text)`, `term.gray(text)`

The text in that color (`gray` is "bright black", which most terminals show as gray).

### `term.bold(text)`, `term.dim(text)`, `term.italic(text)`, `term.underline(text)`, `term.inverse(text)`

The text in that style (`inverse` swaps foreground and background). Not every terminal shows
`italic` and `dim`.

### `term.color(text, name)` and `term.background(text, name)`

`color(text: string, name: string): string` and `background(text, name)`: a foreground or
background color by name: `"red"`, `"bright_blue"`, `"gray"`, ...

### `term.rgb(text, r, g, b)`

`rgb(text: string, r: integer, g: integer, b: integer): string`: any color, as red, green and blue
from 0 to 255 (older terminals pick the nearest color).

### `term.style(text, start, end?)`

`style(text: string, start: string, end: string = "0"): string`: the text between raw SGR codes
(`"1"` is bold, `"31"` red, ...), for styles without a function. `term.ESC` is the escape
character that starts every code.

## Measuring colored text

### `term.strip(text)`

`strip(text: string): string`: the text without any terminal codes.

### `term.visibleLen(text)`

`visibleLen(text: string): integer`: how many characters show on the screen (`text.length` also
counts the invisible codes). Use it to line up colored columns.

```aevium
import * as term from internal.term

term.setColor(true)
const s = term.bold("a") + term.dim("b") + term.italic("c") + term.underline("d") + term.inverse("e") + term.black("f") + term.green("g") + term.yellow("h") + term.blue("i") + term.magenta("j") + term.cyan("k") + term.white("l") + term.gray("m")
print(term.strip(s), s.length, term.visibleLen(s))
print(term.style("a", "1").length, term.color("a", "bright_blue").length, term.background("a", "red").length, term.rgb("a", 1, 2, 3).length, term.ESC.length)
```

```text
abcdefghijklm 138 13
9 11 11 19 1
```

## The cursor and the screen

These give the codes as text; print them with `process.write` (no line break).

### `term.clearScreen()` and `term.clearLine()`

`clearScreen()`: clears the screen and puts the cursor at the top left. `clearLine()`: clears the
current line and puts the cursor at its start, to rewrite a line in place.

### `term.cursorUp(n?)`, `term.cursorDown(n?)`, `term.cursorLeft(n?)`, `term.cursorRight(n?)`

Move the cursor `n` (default 1) lines or columns.

### `term.moveTo(line, column)`

Puts the cursor at a line and column, both counted from 1 at the top left.

### `term.hideCursor()` and `term.showCursor()`

Hide the blinking cursor (during an animation) and show it again.

```aevium
import * as term from internal.term

term.setColor(true)
const codes = term.clearScreen() + term.clearLine() + term.cursorUp(2) + term.cursorDown() + term.cursorLeft() + term.cursorRight() + term.moveTo(1, 1) + term.hideCursor() + term.showCursor()
print(codes.length > 0, term.strip(codes) == "")
```

```text
true false
```

<a id="progressbar"></a>

(`strip` leaves one character here: `clearLine()` starts with a carriage return, `\r`, which is
not an escape code.)

## `ProgressBar`

`new ProgressBar(total: integer, width: integer = 30, label: string = "")` (import it:
`import { ProgressBar } from internal.term`). `update(done)` redraws it on its line of the error
output; `finish()` ends the line. `render(done)` gives the text alone; values above `total` show
100%.

```aevium
import { ProgressBar } from internal.term

const bar = new ProgressBar(100, width: 10, label: "copying")
print(bar.render(54))
print(bar.render(0))
print(bar.render(150))
```

```text
copying [=====>    ]  54% 54/100
copying [          ]   0% 0/100
copying [==========] 100% 100/100
```

See also: [internal.process](internal-process.md#processisterminalstream), [strings](strings.md).
