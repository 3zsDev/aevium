# What's new in Aevium 0.11

Version 0.11 lets a function say what it needs and what it promises, and checks it. The language version stays 0.9:
there is nothing to run after the update, and code for 0.10 works as it is.

What changed in 0.10 is on [its own page](whats-new-0.10.md).

## Contracts

```av
function withdraw(balance: integer, amount: integer): integer
    requires amount > 0 && amount <= balance
    ensures result >= 0
{
    return balance - amount
}
```

- `requires` says what must be true when the function is called, `ensures` what it promises when it returns. `result` is
  what it gives back, `old(x)` the value `x` had when it was called.
- A broken rule stops the program with an error. A call that can never be right, such as `withdraw(100, -5)`, does not
  even build.
- `contracts` in `control/config.avc` says what is checked: `"force"` (both), `"requires"`, or `"ignore"`, with nothing of
  the rules in the program. `av test` always checks both.

[All about contracts](../reference/contracts.md).

## A function that needs no memory

`allocates nothing` after a signature: the build stops when the function, or anything it calls, could ask for memory,
and shows the way there. For interrupt handlers, sound callbacks and everything else that must not wait.
[More](../reference/contracts.md#a-function-that-needs-no-memory-allocates-nothing).

## An enum's values by name

```av
switch (shape) {
    case Shape.Circle(radius: r): print(r)      // before: Shape.Circle(_, _, r, _)
    case Shape.Dot: print("dot")
}
```

The values you do not name are left out. The way with `_` still works. [More](../reference/pattern-matching.md#values-by-name).

## Tests: only what changed

`av test` leaves out the tests that passed and that nothing has changed for: their code, the files they read and the
settings are the same. `av test --all` runs every one. [More](../reference/tools.md#only-what-changed).

## Version 0.11.3

- `contracts = "prove"`: `av build` looks for a proof of each rule. A proved rule is not in the program, one that some values
  break is an error with such values, and the others are checked while the program runs, as before.
  `unproved = "error"` asks for a proof of every rule.
- `invariant <condition>` at the start of a loop's body: what is true at every turn.

[More, and what a proof does not say](../reference/contracts.md#rules-that-are-proved-prove).

Faster programs, without a change to them:

- In loops over arrays the check of an index goes when the compiler can show that the index is always inside. Where that depends on values known
  before the loop, they are tested once, and a second copy of the loop with its checks runs if they do not fit.
- `const (a, b) = (x, y)` and swaps such as `(a, b) = (b, a)` ask for no memory.
- Every build of a program gets this: `-t native`, `-t x86`, 32-bit and 64-bit.

Numbers that are right to the last digit:

- The functions of `Math` and `**` give the same bits on every target but Python: in the interpreter, in programs built with `-t native`,
  `-t x86` and for ARM and RISC-V, in JavaScript and WebAssembly. Before, each used what its system or processor has. They are nearer to the
  exact values too: nearly always the nearest `number` there is, and in a million measured results none was more than 0.53 units of
  the last digit away ([how](../reference/internal-math.md#how-exact-the-results-are)). `Math.atanh` could be off by more than 100 units, `**` in JavaScript by 500.
  In JavaScript `sin`, `log` and their relatives take two to three times as long as the browser's own for it, and without C `x ** 3.0` and `Math.hypot` are slower.
- `xs.sum()` of `number`s and `f32`s keeps what each addition rounds away: ten times `0.1` is `1.0`. In an `any` that holds whole numbers and
  numbers with a fraction, all of them count; before, the whole ones were left out.
- `number(b)` of a `bigint` gives the nearest `number`, whatever its size; before, one from 2^63 on was an error.
- `Math.clamp` of `NaN` is `NaN`, as with `Math.min` and `Math.max`.
- `u64(x)`, `i32(x)` and the other sized types take the low bits of a `number` of any size, as the reference says: `u64(1e19)` was
  9223372036854775807. Infinity and `NaN` give 0.
- `json.parse` reads `-0` as the `number` -0.0, and a number too large for a `number` as infinity, as `number(text)` does and JavaScript too.
- `json.stringify` of a `u64` writes every digit in older browsers and Node.js 20 too; there it was rounded as JavaScript's own numbers are.
- The smallest `integer` divided by -1 wraps around, as every other whole-number operation does. On some targets the program stopped.
- `int(min, max)` of `random.seeded(n)` stops for a range wider than 2^53, as `random.int` does; it could give numbers outside of the range.
- Wrong results that are mended: `**` of whole numbers with an exponent above 4294967295 and `number(x)` of some `u64` values in the interpreter,
  `f32(n)` of whole numbers from 2^53 on, texts with more than 768 digits in programs built with Microsoft's C compiler, reading numbers in native
  programs without an operating system, `123n` written only inside a text's `${...}`, and Python programs whose `main` takes arguments.

New and mended:

- `process.writeBytes(data)` writes bytes to the output as they are, for programs that make pictures or packed data.
- A function held in a tuple is called with `pair.0(x)`.
- `av` on Windows takes memory as it uses it. It asked for 1.6 GB at every start, also for a program of three lines.
- Programs built through gcc or clang: a variable changed inside a `try` through a `ref`, a field or a method could have its old value after the
  block had stopped. Please build such programs again.
- A generic function takes the types its call chose, also when they are wider than the arguments.
- `==` compares values, sized numbers and `null` inside of tuples, maps and enum values by their contents on every target.
- `integer(x)` takes -2^63, the least `integer`.
- `xs?.sum()` of `number`s was 0 with `av run` and in a `comptime const`, whose value is built into the program.
- JavaScript and WebAssembly: `text.fromBytes` and the functions of `internal.regex` keep a U+FEFF at the start of a text; they dropped it. Backspace and
  form feed inside a printed list are shown as `\u0008` and `\u000c`, as on the other targets.
- JavaScript and WebAssembly: a whole number is never -0. It could be, after `-n` or `n * -5` with `n` 0, and was seen as soon as it became a
  `number`: `1.0 / number(z)` was `-inf`.
- ARM64, firmware and RISC-V: an error that passes a `finally` stays the one it was when the `finally` block catches another one.
- A top-level `const` written as a plain value is there before any line runs. A function called above it found it empty or zero, and
  in JavaScript and Python the program stopped.
- `internal.http`: `Connections` keeps connections open between requests (HTTP/1.1 and HTTP/2), and `begin` sends a request whose answer is taken
  later with `send`.
- Apps: `window.picture(...)` gives what the window shows as a PNG, `window.zoom` shows the whole page larger or smaller, `document.typeKey(key)` is for
  keyboards drawn on the screen. New parts of a page are styled by themselves and no longer with the whole page.
- `internal.browser`: pages show before their late scripts ran; SVG in pages is drawn; answers packed with gzip, deflate or Brotli are read; names with a
  backslash in nested CSS rules, as Tailwind writes them, count; scripts run two to eight times as fast; ranges, selections, message channels,
  popovers, `FileReader`, `PerformanceObserver` and more are there.
- Python: sorting a list that the comparison changes gives what the other targets give.

## Version 0.11.2

A security update. Please update, also when nothing seems wrong.

- `av install npm:...` and `pylib:...` run no code of the packages when they are installed. A package that needs it says so;
  `av install --scripts npm:<name>` allows that one. [More](../reference/projects-and-settings.md)
- `av install` and `av fetch` start no program that came with the project: not its `npm`, not its Python, not one its `.npmrc` names.
  A Python environment that `av` did not make on this computer is made again.
- TLS refuses certificates below eight CA keys that became known in 2026, and everything Windows refuses, wherever it stands in the chain.
- Source with characters that turn the direction of text is an error (E0007); names with invisible letters or letters of several scripts
  get a warning (W0020, W0021).
- `unzip` refuses an archive whose entries share their bytes, and one that comes to more than 1 GiB unless the program allows more.
- `av serve` answers only `localhost`.
- Where `av` downloads Python or Node, it takes Python 3.14.11 and Node 24.24.0.
- Compile-time code has a limit for memory too.
- When two files import each other, `Math.max` could give a wrong number without a message in programs made by `av`'s own backends. It is right now:
  build such programs again.

## Version 0.11.1

- The compiler and the libraries now use contracts and `allocates nothing` themselves. A wrong call of a library function
  that has a rule is an error at that call, for example `daysInMonth(2026, 13)` of `internal.date` or a `count` over 8 for
  `put` of `internal.pack`; before, the result was wrong without a word.
- `parallel` uses every processor of a very large computer. On Windows it stopped at 64; on Linux, more than 1024 were not counted.
- `indexFrom` of `internal.strings` stays quick when it is called again and again on a long text.
