# Errors

> **In short.** Two kinds of things go wrong. **Compile errors** are found before the program
> runs: the program does not start, and the message says where and why (see
> [error codes](error-codes.md)). **Errors while running** stop the program: your own `throw`,
> `panic(...)` and failed `assert(...)`, and mistakes like dividing by zero or reading past the end
> of an array. Any of these can be caught with `try { ... } catch (e) { ... }`; `finally { ... }`
> runs either way. An error nobody catches prints its message, the line, and a stack trace, and
> ends the program with exit code 101. A function can also give an error back as its result
> (`integer || Error`), which the caller handles with `?`, `else` or `switch`.

**On this page**

- [What an uncaught error prints](#what-an-uncaught-error-prints)
- [`throw`](#throw)
- [`try` and `catch`](#try-and-catch)
- [`catch` with a type](#catch-with-a-type)
- [`finally`](#finally)
- [`try` as a value](#try-as-a-value)
- [The `Error` class](#the-error-class)
- [Your own error types](#your-own-error-types)
- [Errors as values: `T || Error`](#errors-as-values-t--error)
- [`panic` and `assert`](#panic-and-assert)
- [Errors the program makes while running](#errors-the-program-makes-while-running)
- [Exit codes](#exit-codes)
- [Differences between targets](#differences-between-targets)
- [What error handling cannot do yet](#what-error-handling-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## What an uncaught error prints

```aevium fails name=save.av
function save(name: string) {
    throw new Error(`disk full while saving ${name}`)
}
print("start")
save("notes.txt")
print("never printed")
```

```text
start

error: disk full while saving notes.txt
 --> save.av:2:11
   |
 2 |     throw new Error(`disk full while saving ${name}`)
   |           ^^^

stack trace (most recent call first):
    0: save             at save.av:2:11
    1: <top level>      at save.av:5:1
```

Reading it:

- `error:` (for a `throw`) or `panic:` (for `panic`, `assert` and the program's own mistakes),
  followed by the message.
- `-->` the file, line and column where the error started, and that line with the place marked.
- The **stack trace**: the chain of function calls that led there, the innermost first. Line 0 is
  where the error happened; each next line is where that function was called from. A very long
  chain (deep recursion) is shortened: `... the frame above repeats 19998 more times`.

The report goes to the error output (stderr); what the program printed before stays. The program
ends with exit code 101. The targets print the same report, but for what is listed [below](#differences-between-targets):
a program made by plain `av build` prints only the message and the place.

## `throw`

`throw value` stops the current function and hands `value` to the nearest `try` that catches it,
going outward through the calls. Usually the value is an `Error` (or your own error class), but
any value can be thrown:

```aevium fails
throw "plain text"
```

```text

error: uncaught value: "plain text"
 --> main.av:1:7
   |
 1 | throw "plain text"
   |       ^

stack trace (most recent call first):
    0: <top level>      at main.av:1:7
```

Throw `Error` objects: they carry a `message` that every catcher can read, and an optional
`cause`.

## `try` and `catch`

```aevium
function parseAge(text: string): integer {
    const n = integer(text)                 // stops on text that is not a number
    if (n < 0) {
        throw new Error("age cannot be negative")
    }
    return n
}

for (const input of ["42", "-1", "abc"]) {
    try {
        print(parseAge(input))
    } catch (e) {
        print("problem:", e.message)
    }
}
```

```text
42
problem: age cannot be negative
problem: cannot parse "abc" as an integer
```

- When anything in the `try` block throws (directly, or in a function it calls), the rest of the
  block is skipped and the `catch` block runs, with the thrown value in the name given (`e`).
- In `catch (e)` without a type, `e` is an `any`: it can be whatever was thrown. For errors the
  program makes itself (dividing by zero, an index past the end, a failed `assert`, `panic`), it is
  an `Error` whose `message` is the text the report would show.
- When nothing throws, the `catch` block does not run.
- After the `catch` block, the program continues after the whole `try`.
- A `catch` block can throw again (the same value, or a new error with the old one as its cause).
- `try` needs at least a `catch` or a `finally` (error E0119).

## `catch` with a type

`catch (e: SomeType)` catches only values of that type, and `e` has that type inside. Several
`catch` clauses can follow one `try`: they are tried from top to bottom and the first that fits
runs. A clause without a type catches everything and must come last (error E0120 otherwise). A
value that fits no clause carries on outward as if the `try` were not there.

```aevium
class NotFound extends Error {
    declare {
        path: string
    }

    constructor(path: string) {
        super(`no such file: ${path}`)
        self.path = path
    }
}

function open(name: string): string {
    if (name == "") {
        throw new Error("no name given")
    }
    if (name == "?") {
        throw 404
    }
    if (name != "notes.txt") {
        throw new NotFound(name)
    }
    return "the notes"
}

for (const name of ["notes.txt", "draft.txt", "", "?"]) {
    try {
        print(open(name))
    } catch (e: NotFound) {
        print("missing:", e.path)
    } catch (e: Error) {
        print("other error:", e.message)
    } catch (e) {
        print("not an error at all:", e)
    }
}
```

```text
the notes
missing: draft.txt
other error: no name given
not an error at all: 404
```

The type can be anything [`is`](type-tests.md) can test: a class (which also catches the classes
that extend it), an enum, `string`, `integer`, `number`, `boolean`, an interface.

<a id="finally"></a>

## `finally`

A `finally` block runs after the `try` (and the `catch`, if one ran) **in every case**: when
nothing went wrong, when an error was caught, when an error was not caught and goes on outward, and
when the `try` or `catch` leaves with `return`, `break` or `continue`. Use it for clean-up that
must happen.

```aevium
function read(): integer {
    try {
        return 1
    } finally {
        print("finally runs before the function returns")
    }
}
print(read())

for (const i of 0..3) {
    try {
        if (i == 1) {
            continue
        }
        print("working on", i)
    } finally {
        print("done with", i)
    }
}
```

```text
finally runs before the function returns
1
working on 0
done with 0
done with 1
working on 2
done with 2
```

A `return` inside `finally` replaces the value the `try` was returning; avoid it.

## `try` as a value

Where a value is expected, `try { ... } catch (e) { ... }` gives the value of the block that ran
last: the `try` block's last line when nothing went wrong, otherwise the last line of the
`catch` that took the error. Typed `catch` clauses and `finally` work as in the statement.

```aevium
class NotFound extends Error {}
function find(k: integer): integer {
    if (k > 2) {
        throw new NotFound("no such item")
    }
    return k * 10
}
const a = try { integer("12") } catch (e) { -1 }
const b = try { integer("twelve") } catch (e) { -1 }
const c = try { find(5) } catch (e: NotFound) { 0 } catch (e) { -2 }
print(a, b, c)
```

```text
12 -1 0
```

- The blocks must give the same type; a `catch` is required (without one, there would be no value
  when an error happens; E0119).
- The `try` and `catch` blocks of such a `try` run as a function of their own (a lambda called at
  once), so `return`, and a `break` / `continue` of a loop around the `try`, cannot be used in
  them (E0128). For that, use the statement form.

## The `Error` class

`Error` is a built-in class with two fields:

| Field | Type | Meaning |
|---|---|---|
| `message` | `string` | what went wrong |
| `cause` | `any` | what led to this error, or `null` |

Make one with `new Error(message)` or `new Error(message, cause: other_error)`. Printing an error
shows its fields, including the cause when there is one.

```aevium
function load(): string {
    try {
        throw new Error("file is locked")
    } catch (e) {
        throw new Error("could not load settings", cause: e)
    }
}

try {
    load()
} catch (e: Error) {
    print(e.message)
    print(e.cause)
    print(e)
}
```

```text
could not load settings
Error { message: "file is locked" }
Error { message: "could not load settings", cause: Error { message: "file is locked" } }
```

`Error` has no `stack` field: the stack trace is printed only when an error is not caught.
Reading a field an `Error` does not have is a compile error.

## Your own error types

Extend `Error` to make errors that carry more information and that a typed `catch` can pick out.
A class that adds no constructor gets `Error`'s (`new SaveFailed("message", cause: e)`).

```aevium
class ValidationError extends Error {
    declare {
        field: string
    }

    constructor(field: string, problem: string) {
        super(`${field}: ${problem}`)
        self.field = field
    }
}
class SaveFailed extends Error {}

function save(age: integer) {
    try {
        if (age < 0) {
            throw new ValidationError("age", "cannot be negative")
        }
        print("saved", age)
    } catch (e: ValidationError) {
        throw new SaveFailed("not saved", cause: e)
    }
}

for (const age of [30, -5]) {
    try {
        save(age)
    } catch (e: SaveFailed) {
        const why: any = e.cause
        print(e.message, "because", why.message)
    }
}
```

```text
saved 30
not saved because age: cannot be negative
```

An uncaught error of your own class is reported like any other: `error:` and its message (the
class name and the cause are not shown in the report).

<a id="errors-as-values"></a>

## Errors as values: `T || Error`

The other way to fail (language 0.4): a function *gives back* an error instead of throwing one,
and says so in its result type. The caller must then decide what an error means; the compiler
does not let it be forgotten.

```aevium
class NotFound extends Error {
    constructor(what: string) {
        super(`not found: ${what}`)
    }
}

function parsePort(text: string): integer || Error {
    const n = integer(text)?
    if (n < 1 || n > 65535) {
        return new Error("port out of range")
    }
    return n
}

function home(user: string): string || NotFound {
    if (user == "ada") {
        return "/home/ada"
    }
    return new NotFound(user)
}

for (const text of ["80", "http", "99999"]) {
    switch (parsePort(text)) {
        case n: integer:
            print("port", n)
            break
        case e: Error:
            print("bad:", e.message)
    }
}
print(parsePort("abc") else 8080, home("bob") else "/tmp")
```

```text
port 80
bad: cannot parse "http" as an integer
bad: port out of range
8080 /tmp
```

| Written | Means |
|---|---|
| `T \|\| Error`, `T \|\| MyError` | the result type: a `T`, or an error of that class (or one that extends it) |
| `return value` / `return Error("...")` | give back a value, or an error; both fit the result type as they are |
| `x?` | the value of `x`; when `x` is an error, the function returns it at once |
| `x else fallback` | the value of `x`, or `fallback` when it is an error (`fallback` runs only then) |
| `switch (x) { case n: integer: ... case e: Error: ... }` | each case, with the value or the error |

- `?` can only be used in a function whose result type is `... || Error` too (E0327): the error is
  passed up to its caller. In a function that cannot give back an error, handle it with `else`
  or `switch`.
- A result that may also be `null` is written `T || null || Error` or `T || Error || null` (one
  type: the order does not matter). `?` and `else` take out the error and give the `T || null`;
  `return null` gives back `null`, not an error.
- Using a `T || Error` result as a `T` without `?`, `else` or `switch` is error E0328, which says
  how to handle it. `print` and template strings show the value or the error as they are.
- `integer(text)` and `number(text)` stop the program when the text is not a number, as before.
  Followed by `?` or `else` they give the error as a value instead: `integer(text)?`,
  `number(text) else 0.0`. (So code written before keeps working, and code that wants the error
  as a value says so where it reads the text.)
- `Error("text")` makes an error object, as `new Error("text")` does; so does
  `NotFound("x")` for a class that extends `Error`.
- `T || Error` and `throw` work together: an error can be thrown with `throw e` after a `switch`,
  and a function that gives back errors can still throw when something unexpected happens.
- On a `T || Error`, `r?.field` and `r?.method()` pass the error up and use the value, as
  `(r?).field` does (there is no `null` to stop at). On a `T || null`, `x?.field` is the optional
  chaining of [null](null.md#reaching-through-). `?` followed by a value is the choice
  `cond ? a : b`.
- In `switch`, a case whose type is neither `T` nor the error type is E0328. With an error type
  that extends another (`case e: NotFound:` on a `T || Error`), add a `default:` case for the rest.

## `panic` and `assert`

These are built-in functions ([built-in functions](builtins.md)):

- `panic(message: string)` stops the program with `panic: message`. Use it for situations that
  "cannot happen": a bug, not a problem with the input. Its type is "never returns", so it can
  stand where a value is expected.
- `assert(condition: boolean)` and `assert(condition, message)` stop the program with
  `panic: assertion failed` (and `: message`) when the condition is `false`; otherwise they do
  nothing. Tests use them ([internal.test](internal-test.md)).

Both can be caught like other errors (`e.message` is `"gave up"` or `"assertion failed:
message"`), although they are meant to stop the program.

```aevium fails
const total = 2 + 2
assert(total == 5, "the total is wrong")
```

```text

panic: assertion failed: the total is wrong
 --> main.av:2:1
   |
 2 | assert(total == 5, "the total is wrong")
   | ^^^^^^

stack trace (most recent call first):
    0: <top level>      at main.av:2:1
```

## Errors the program makes while running

These stop the program with `panic:` unless caught. `e.message` in a `catch` is the text shown.

| Situation | Message |
|---|---|
| index past the end of an array | `index out of bounds: the length is 3 but the index is 5` |
| index past the end of a string | `string index out of bounds: the length is 3 but the index is 3` |
| whole-number division by zero | `attempt to divide by zero` |
| `%` by zero | `attempt to calculate the remainder with a divisor of zero` |
| `pop()` on an empty array | `cannot pop from an empty array` |
| `min()` / `max()` of an empty array | `cannot take the min of an empty array` |
| `integer("abc")` | `cannot parse "abc" as an integer` |
| `integer(1e30)`, `integer(nan)` | `cannot convert this number to an integer (not finite or out of range)` |
| `2 ** -1` | `cannot raise an integer to a negative power (-1)` |
| `"a".repeat(-1)` | `cannot repeat a string a negative number of times (-1)` |
| an `any` that holds the wrong type | `expected an integer, found a string` |
| too deep recursion | `stack overflow (too much recursion)` |
| library functions | their own messages, such as a file that cannot be read ([internal.fs](internal-fs.md)) |

## Exit codes

| How the program ends | Exit code |
|---|---|
| normally | 0 |
| an uncaught error or panic | 101 |
| `process.exit(n)` | `n` ([internal.process](internal-process.md)) |
| a compile error (`av run`, `av check`) | 1 |

## Differences between targets

The interpreter, JS, wasm and the C route print the same reports and stack traces. Programs of Aevium's own
backends (`-t x86`, `-t arm64`, `-t wasi` and firmware; plain `av build` uses them) print the message and the place,
without the source line and the stack trace. Other differences: the depth at which
recursion overflows differs; for some mistakes made through an `any` value (a missing field), the
JS target points at a different column; and the C route's stand-alone WebAssembly (`-t native --os wasi`) cannot catch errors at all
(`try` is refused when building, error E0926; `throw` and panics work). See [targets](targets.md).

## What error handling cannot do yet

Aevium has no ... yet: `return` / `break` / `continue` inside a `try` used as a value; a
`stack` field on errors; a
list of the errors a function can throw in its type (a result type `T || Error` names the ones it
gives back, see [errors as values](#errors-as-values-t--error)).

## Common mistakes

**A `catch` that can never run.**

```aevium fails
try {
    throw 1
} catch (e) {
    print(e)
} catch (e: Error) {
    print("never")
}
```

```text
error[E0120]: this `catch` can never run
  --> main.av:5:3
   |
 3 | } catch (e) {
   |   ----- a `catch` without a type catches everything
 4 |     print(e)
 5 | } catch (e: Error) {
   |   ^^^^^ comes after a `catch` that takes every error
   |
   = help: put the `catch` clauses with a type first, and the one without a type last
```

**`try` alone.**

```aevium fails
try {
    print(1)
}
```

```text
error[E0119]: `try` needs a `catch` or `finally` block
  --> main.av:3:2
   |
 3 | }
   |  ^ expected `catch` here
   |
   = help: write `try { ... } catch (e) { ... }`
```

**Reading `e.message` when anything can be thrown.** In `catch (e)`, `e` is an `any`. For a
thrown string or number, `e.message` happens to give the value itself (`throw 42` gives `42`), but
for an object of another class it stops the program (``panic: `P` has no field `message` ``).
Catch `(e: Error)` when you need the message, or throw only `Error`s.

See also: [error codes](error-codes.md), [type tests](type-tests.md), [classes](classes.md),
[internal.test](internal-test.md), [built-in functions](builtins.md).
