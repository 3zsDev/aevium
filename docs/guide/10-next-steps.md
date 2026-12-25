# Chapter 10: Where to go next

You now know the core of programming: values and variables, decisions, loops, functions,
collections, your own types, handling errors, and organizing a project with tests. Those ideas
carry over to every programming language you may learn later.

This last chapter is a tour of what lies beyond: the four ways Aevium can run your program, a
gentle first look at its low-level features, and where to read more.

## Four ways to run a program

Until now you have run programs with `av file.av`. Behind that command, Aevium's **interpreter**
reads your program and carries it out directly, step by step. That starts instantly, which is
ideal while you are writing and testing.

But Aevium can also **translate** (compile) your program into other forms, each of which runs
somewhere else. Take this program, `sum.av`:

```aevium
function main() {
    let total = 0
    for (const i of 1..=100) {
        total += i
    }
    print(`the sum of 1 to 100 is ${total}`)
}
```

```text
the sum of 1 to 100 is 5050
```

The `-t` option (short for `--target`) chooses how to run it:

```text
av run sum.av -t js
av run sum.av -t wasm
```

And `av build` makes a program of its own from it, which you can start without `av`:

```text
av build sum.av
```

```text
    Compiled `sum.av` -> dist
```

Each of them prints the same line, `the sum of 1 to 100 is 5050`. What differs is what happens
underneath:

| Target | What Aevium makes | Where it runs | Needs |
|---|---|---|---|
| interpreter (`av file.av`) | nothing: it runs your code directly | your computer | nothing else |
| `-t js` | a **JavaScript** program | Node.js, or a web browser | [Node.js](https://nodejs.org/) to run it outside a browser |
| `-t wasm` | **WebAssembly**, a compact format that browsers run at near full speed | Node.js, or a web browser | the same |
| `av build file.av` | a stand-alone program (`.exe` on Windows) in your computer's own machine code | your computer, without `av` | nothing else |
| `-t native` | the same, made with the C compiler of your computer | your computer, without `av` | a C compiler (on Windows, Microsoft's C++ Build Tools; elsewhere clang or gcc) |

Why have so many? They trade convenience for reach and speed:

- The **interpreter** needs nothing and starts at once, but is the slowest.
- **JavaScript** and **WebAssembly** run in every web browser, so your program can become a web
  page. They also give access to the huge collection of JavaScript libraries on npm.
- **Stand-alone** programs are the fastest, and can be given to someone who does not have Aevium at all.

The important promise is that all of them print the same output and the same error messages. (When a program
made by `av build` stops with an error, it prints the message and the place, without the stack trace.) So you
can develop with the interpreter and switch targets at the end.

`av run` builds and runs in one go. `av build` only builds, and writes the result to a folder
named `dist`: after the command above it contains `sum.exe` (on Windows), a program you can run by itself. With
`-t wasm`, `dist` gets a `sum.html` page that runs the program in a browser. Browsers will
not load WebAssembly straight from a file on disk, so serve the folder with a small web server,
for example `python -m http.server -d dist`, then open the address it prints followed by
`/sum.html` (usually `http://localhost:8000/sum.html`).

## A first look under the hood: sized numbers

Everything in a computer's memory is stored as **bits**, each a 0 or a 1, grouped in **bytes** of
8 bits. One byte can hold 256 different patterns, so it can store a whole number from 0 to 255.

An `integer` uses 8 bytes (64 bits), which is enough for numbers up to about 9.2 quintillion
(9,223,372,036,854,775,807). That is plenty for nearly everything, which is why it is the default.
But when you work with files, images, network messages or hardware, the exact size of each number
matters, because the format says "this value is one byte". For that, Aevium has **sized number
types**:

| Type | Size | Range |
|---|---|---|
| `u8` | 1 byte | 0 to 255 |
| `i8` | 1 byte | -128 to 127 |
| `u16`, `i16` | 2 bytes | 0 to 65,535 / -32,768 to 32,767 |
| `u32`, `i32` | 4 bytes | 0 to about 4.3 billion / about ±2.1 billion |
| `u64` | 8 bytes | 0 to about 18.4 quintillion |
| `f32` | 4 bytes | a `number` with less precision |

`u` means **unsigned** (no minus sign, so only zero and up); `i` means signed (an integer that can
be negative). The digits are the size in bits.

The surprising part is what happens when a sized number goes past the end of its range: it **wraps
around**, like a car's odometer going from 999999 back to 000000:

```aevium
const level: u8 = 250
print(level + 10)          // 260 does not fit in a byte: it wraps to 4

let tiny: i8 = 127
tiny += 1
print(tiny)                // past the top of i8, it wraps to the bottom

print(u8(300), u8(-1))     // converting keeps only the lowest 8 bits
print(integer(level) + 10) // convert to integer for ordinary arithmetic
```

```text
4
-128
44 255
260
```

This is exactly how the computer's hardware behaves, which is why low-level code wants it. But it
is a classic source of bugs, so Aevium is strict about sized numbers in other ways:

- A number written in the program must fit. `const x: u8 = 300` is a compile error ("`300` does
  not fit in `u8`").
- Sized numbers never mix with other types on their own: a `u8` plus an `integer` is an error until
  you convert one side, for example with `integer(level)` or `u8(n)`.

### Bytes

An array of `u8` is a list of raw bytes. Text, for example, is stored as bytes: each simple letter
is one byte holding its code (`A` is 65, `a` is 97), and letters like `é` take two or more bytes, in
a scheme called **UTF-8**:

```aevium
import * as text from internal.text

const bytes = text.toBytes("Hi é")
print(bytes, bytes.length, "Hi é".length)
print(text.fromBytes([65, 101, 118, 105, 117, 109]))
print("A".codePointAt(0), text.fromCode(97))
```

```text
[72, 105, 32, 195, 169] 5 4
Aevium
65 a
```

`"Hi é"` has 4 characters but takes 5 bytes. `internal.fs` can read and write raw bytes too
(`fs.readBytes`, `fs.writeBytes`), which is how programs handle images, sounds and other files
that are not text.

### All the way down

Aevium can go much further: it can lay out objects in memory exactly as hardware expects, read and
write memory at a given address, call routines written in assembly language, and build programs
that run with no operating system at all, such as a small **kernel** (the core of an operating
system). Those features work in native programs only. They are described in
[section 19 of the language reference](../LANGUAGE.md#19-working-at-a-low-level), and the folder
[`examples/firmware`](../../examples/firmware) has programs for microcontrollers. You
do not need any of this to write useful programs, but it is good to know the same language goes
from web pages all the way down to the machine.

## What this guide did not cover

The [language reference](../LANGUAGE.md) describes everything Aevium has, briefly and precisely.
Now that you know the basics, you can read it. Some topics worth exploring next:

- **Interfaces** (section 12): describe what a type can do, such as "has an `area()` method", and
  write functions that work with any type that fits.
- **Generics** (section 13): functions and types that work with any element type, like the
  built-in arrays do. `function last<T>(xs: T[]): T` works for every kind of array.
- **Tuples** (section 14): group two or three values without defining a type, for example to
  return two results from a function: `return (lowest, highest)`.
- **`any`** (section 16): a value whose type is only checked while the program runs, used for JSON
  of unknown shape and for values from other languages.
- **JavaScript and Python libraries** (section 20): `import _ from npm.lodash` or
  `import * as np from py.numpy` gives your program access to thousands of existing libraries.
- **Bit operators** (section 4): `&`, `|`, `^`, `<<` and `>>` work on the individual bits of a
  number.
- **The pipe operator** (section 4): `x |> f(y)` means `f(x, y)`, which makes chains of steps read
  from left to right.

Other places to look:

- The [`examples`](../../examples) folder of the Aevium source has dozens of small programs, one per
  feature. Run them, change them, break them and read the errors.
- `av internal` and `av internal <module>` document the built-in library.
- `av explain <code>` explains any error code in detail.
- Typing just `av` starts the **REPL** (read-evaluate-print loop): a prompt where you type one line
  of Aevium at a time and see the result immediately. Type `:quit` to leave it.

The best way to keep learning is to build something you care about: a quiz, a budget tracker, a
small game, a tool that renames your photos. You will get stuck, read error messages, look things
up, and get unstuck. That *is* programming, at every level of experience.

## Exercises

1. Run the `sum.av` program from the start of this chapter on each target you can. Which ones work
   on your computer? For the ones that do not, what does the error message say is missing?
2. A `u8` counter starts at 0 and has 1 added 300 times. Predict what it ends at, then check your
   prediction with a program.
3. Write a function `checksum(data: u8[]): u8` that adds up all the bytes, letting the sum wrap
   around, and use it on the bytes of the text `"Aevium"`. (Simple checksums like this are used to
   detect damaged data.)

<details>
<summary>Solution to exercise 1</summary>

The interpreter always works. On a computer with Node.js installed, `-t js` and `-t wasm` work as
well (`av` runs them with the `node` program), and `-t native` works when a C compiler is
installed. Without a C compiler, `-t native` stops with error `E0920` ("No C compiler found"), and
`av explain E0920` says what to install. Every target that works prints:

```text
the sum of 1 to 100 is 5050
```

</details>

<details>
<summary>Solution to exercise 2</summary>

A `u8` holds 0 to 255. After 256 additions it is back at 0, so after 300 it is at 300 - 256 = 44,
the same as `u8(300)`.

```aevium
let counter: u8 = 0
for (const i of 0..300) {
    counter += 1
}
print(counter)
```

```text
44
```

</details>

<details>
<summary>Solution to exercise 3</summary>

```aevium
import * as text from internal.text

function checksum(data: u8[]): u8 {
    let sum: u8 = 0
    for (const b of data) {
        sum += b
    }
    return sum
}

const bytes = text.toBytes("Aevium")
const total = bytes.sum()
print(bytes, total, checksum(bytes))
```

```text
[65, 101, 118, 105, 117, 109] 615 103
```

Added up as `integer`s, the bytes make 615; in a `u8`, the sum wraps around twice (615 - 2 × 256 =
103). (`sum()` of an array of sized whole numbers is an `integer`, so it does not wrap.)

</details>

Back to the [table of contents](README.md).
