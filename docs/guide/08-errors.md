# Chapter 8: When things go wrong

Programs meet situations they cannot handle: a name that is not in the list, text that is not a
number, a file that does not exist. A good program expects these and deals with them calmly. In
this chapter you will learn Aevium's two tools for that: `null`, for "there is no answer", and
**errors** (`throw`, `try` and `catch`), for "something went wrong". You will also learn to read a
stack trace, which tells you where a problem happened.

## Two kinds of problems, again

In chapter 1 you saw that problems show up at two different times:

- **Compile errors** are found by Aevium *before* the program runs: a misspelled name, a `string`
  where an `integer` belongs, a forgotten `switch` case. They have codes like `E0301`. Nothing runs
  until they are fixed. That is good news: each one is a bug that will never reach a user.
- **Runtime errors** happen *while* the program runs, because of the values it meets: an index past
  the end of an array, a division by zero, `integer("forty")`. The program stops with a message and
  a stack trace, unless the program catches the error (see below).

Aevium's types are designed to move as many problems as possible into the first group. `null` is
the best example.

## `null`: when there may be no value

You met `null` in chapter 6: `find` and `Map.get` give `null` when there is nothing to give. Your
own functions can do the same. The return type `string || null` means "a `string`, or `null`":

```aevium
function nickname(name: string): string || null {
    if (name == "Robert") {
        return "Bob"
    }
    if (name == "Elizabeth") {
        return "Liz"
    }
    return null
}

print(nickname("Robert"), nickname("Ada"))
```

```text
Bob null
```

The important part: a plain `string` can **never** be `null`. Only a type that says `|| null` can
hold it. So when a value might be missing, the type says so, and Aevium makes sure you deal with it
(`nick.av`):

```text
function nickname(name: string): string || null {
    if (name == "Robert") {
        return "Bob"
    }
    return null
}

const nick = nickname("Ada")
print(nick.toUpperCase())
```

```text
error[E0364]: this value might be `null`
  --> nick.av:9:7
   |
 9 | print(nick.toUpperCase())
   |       ^^^^ this is a `string || null`
   |
   = help: use `?.toUpperCase()` to get `null` instead of an error, or check first: `if (x != null) { ... }`
```

In many languages this mistake is only discovered when the program crashes, sometimes years later.
The inventor of `null`, Tony Hoare, called it his "billion-dollar mistake". In Aevium it is a
compile error.

There are three ways to deal with a value that might be `null`.

**1. Check it.** Inside `if (x != null) { ... }`, Aevium knows `x` is not `null`, and you can use it
as a plain value. The same is true after `if (x == null) { return ... }`, because the rest of the
function only runs when `x` is not `null`:

```aevium
function nickname(name: string): string || null {
    if (name == "Robert") {
        return "Bob"
    }
    return null
}

function greet(name: string): string {
    const nick = nickname(name)
    if (nick == null) {
        return `Hello, ${name}.`
    }
    return `Hi, ${nick.toUpperCase()}!`      // here nick is a plain string
}

print(greet("Robert"))
print(greet("Ada"))
```

```text
Hi, BOB!
Hello, Ada.
```

**2. Give a fallback with `??`.** `a ?? b` is `a`, or `b` when `a` is `null`:

```aevium
const ages: Map<string, integer> = new Map()
ages.set("Ada", 36)
const ada = ages.get("Ada") ?? 0
const bob = ages.get("Bob") ?? 0
print(ada + 1, bob + 1)
```

```text
37 1
```

**3. Pass the `null` along with `?.`.** `x?.method()` calls the method when `x` is not `null`, and
otherwise is just `null`:

```aevium
const names = ["Ada", "Grace"]
const g = names.find(n => n.startsWith("G"))
const z = names.find(n => n.startsWith("Z"))
print(g?.toUpperCase(), z?.toUpperCase())
print(z?.length ?? 0)
```

```text
GRACE null
0
```

## Throwing errors

`null` is for an answer that is normally allowed to be missing. Sometimes, though, a function is
asked to do something that simply makes no sense, like charging a negative amount or reading a
price that does not exist. Then the function can **throw** an error: it stops at once and hands
the problem back to whoever called it.

```text
throw new Error("a description of the problem")
```

If nobody deals with the error, the whole program stops and Aevium prints the message and a stack
trace. Here is `shop.av`:

```text
function priceOf(item: string): integer {
    if (item == "apple") {
        return 3
    }
    if (item == "bread") {
        return 5
    }
    throw new Error(`no price for ${item}`)
}

function total(items: string[]): integer {
    let sum = 0
    for (const item of items) {
        sum += priceOf(item)
    }
    return sum
}

print(total(["apple", "bread"]))
print(total(["apple", "milk"]))
print("done")
```

```text
8

error: no price for milk
 --> shop.av:8:11
   |
 8 |     throw new Error(`no price for ${item}`)
   |           ^^^

stack trace (most recent call first):
    0: priceOf          at shop.av:8:11
    1: total            at shop.av:14:16
    2: <top level>      at shop.av:20:7
```

### Reading a stack trace

When a function calls another function, which calls another, the computer keeps a list of the
calls that are still in progress: who called whom, and from which line. This list is called the
**call stack** (think of a stack of plates: each new call is put on top, and taken off when it
returns). A **stack trace** is a printout of that list at the moment of the error. Read it from
the top:

- `0: priceOf at shop.av:8:11`: the error happened in `priceOf`, at line 8. This is where the
  `throw` is.
- `1: total at shop.av:14:16`: `priceOf` had been called by `total`, from line 14.
- `2: <top level> at shop.av:20:7`: and `total` had been called from the main part of the file,
  line 20.

So the story is: line 20 asked for the total of `["apple", "milk"]`, the total asked for the price
of `milk`, and there is no price for milk. The top line tells you *where* the error was noticed;
the lines below tell you *how the program got there*. Often the real mistake is further down: here
it is the call on line 20 with an item that has no price, not the `throw` itself.

Also notice that the first `print` worked, and `"done"` never printed: the program stopped at the
error.

## Catching errors: `try` and `catch`

To deal with an error instead of stopping, put the code that might fail in a `try` block, and the
code that handles the failure in a `catch` block:

```aevium
function priceOf(item: string): integer {
    if (item == "apple") {
        return 3
    }
    throw new Error(`no price for ${item}`)
}

for (const item of ["apple", "milk"]) {
    try {
        const p = priceOf(item)
        print(`${item} costs ${p}`)
    } catch (e) {
        print(`sorry: ${e.message}`)
    }
}
print("done")
```

```text
apple costs 3
sorry: no price for milk
done
```

When something in the `try` block throws, the rest of the `try` block is skipped and the `catch`
block runs, with `e` holding the error. `e.message` is the text it was created with. After the
`catch` block, the program carries on normally. If nothing throws, the `catch` block is skipped.

Runtime errors from Aevium itself can be caught the same way:

```aevium
const inputs = ["42", "seven", "-3"]
for (const text of inputs) {
    try {
        const n = integer(text)
        print(`${text} doubled is ${n * 2}`)
    } catch (e) {
        print(`"${text}" is not a number (${e.message})`)
    }
}

const xs = [1, 2, 3]
try {
    print(xs[10])
} catch (e) {
    print("caught:", e.message)
}
```

```text
42 doubled is 84
"seven" is not a number (cannot parse "seven" as an integer)
-3 doubled is -6
caught: index out of bounds: the length is 3 but the index is 10
```

A `try`/`catch` is often wrapped in a small function that turns an error into a fallback value:

```aevium
function toInteger(text: string, fallback: integer): integer {
    try {
        return integer(text)
    } catch (e) {
        return fallback
    }
}

print(toInteger("12", 0), toInteger("twelve", 0))
```

```text
12 0
```

### `finally`

A `finally` block runs at the end in every case: after the `try` block finishes, after a `catch`,
and even when the code leaves with `return` or `break`. It is the place for clean-up that must
always happen:

```aevium
function attempt(text: string): string {
    try {
        return `got ${integer(text)}`
    } catch (e) {
        return "failed"
    } finally {
        print(`(finished with "${text}")`)
    }
}

print(attempt("5"))
print(attempt("five"))
```

```text
(finished with "5")
got 5
(finished with "five")
failed
```

### `null` or an error?

A rule of thumb:

- Use `T || null` when "no answer" is a normal, expected outcome: looking up a name that may not be
  there, finding the first item that matches.
- Throw an error when something is truly wrong and the function cannot sensibly continue: bad
  input, a missing file, a broken rule.

And catch an error only where you can do something useful about it (try again, use a default,
explain the problem to the user). Catching every error everywhere just hides bugs.

## Your own kinds of errors

A message is enough for a person, but a program that wants to *react* to an error needs to know
what kind it is. `Error` is a class (chapter 7), so you can **extend** it: a new class for each
kind of problem, with its own fields for the details.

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
    if (name != "notes.txt") {
        throw new NotFound(name)
    }
    return "the notes"
}

for (const name of ["notes.txt", "draft.txt", ""]) {
    try {
        print(open(name))
    } catch (e: NotFound) {
        print(`creating ${e.path} because it does not exist yet`)
    } catch (e) {
        print("giving up:", e.message)
    }
}
```

```text
the notes
creating draft.txt because it does not exist yet
giving up: no name given
```

Three new things:

- `class NotFound extends Error` makes a kind of error. `super(...)` in its constructor passes the
  message on to `Error`, which stores it in `message`.
- **`catch (e: NotFound)`** catches only errors of that kind, and inside it `e` is a `NotFound`, so
  `e.path` is there. You can write several `catch` blocks; the first one that fits runs.
- A `catch (e)` without a type catches everything else. It must come last. If you leave it out,
  an error that fits none of the blocks carries on as if the `try` were not there: to the next
  `try` around it, or, if there is none, it stops the program.

### One error because of another

Often an error is the result of another one: saving failed *because* the file was not found. Pass
the first error along as the **cause**, so that neither message is lost:

```aevium
class NotFound extends Error {}
class SaveFailed extends Error {}

function write(name: string) {
    throw new NotFound(`no folder for ${name}`)
}

function save(name: string) {
    try {
        write(name)
    } catch (e: NotFound) {
        throw new SaveFailed(`could not save ${name}`, cause: e)
    }
}

try {
    save("notes.txt")
} catch (e: SaveFailed) {
    const why: any = e.cause
    print(e.message)
    print("because:", why.message)
    print(e)
}
```

```text
could not save notes.txt
because: no folder for notes.txt
SaveFailed { message: "could not save notes.txt", cause: NotFound { message: "no folder for notes.txt" } }
```

`NotFound` and `SaveFailed` have nothing between their braces: they are `Error`s under another
name, which is all it takes to tell them apart in a `catch`. Every error has a `cause`; it is
`null` when you do not give one.

## Checks that should never fail: `assert` and `panic`

`assert(condition, message)` stops the program if the condition is false. Use it to state things
you believe are always true; if one ever fails, you have found a bug early, right where it is.
`panic(message)` stops the program unconditionally. Both print the message, the line and a stack
trace (`check.av`):

```text
const items = ["a", "b"]
assert(items.length == 3, "there should be three items")
```

```text

panic: assertion failed: there should be three items
 --> check.av:2:1
   |
 2 | assert(items.length == 3, "there should be three items")
   | ^^^^^^

stack trace (most recent call first):
    0: <top level>      at check.av:2:1
```

You will meet `assert` again in the next chapter, where it is the heart of automatic tests.

## Finding bugs

When a program runs but gives the wrong answer, there is no error message to help. Some habits
that work:

- **Print the values in the middle.** Add `print(...)` lines to see what your variables really are
  at each step. The bug is usually where reality first differs from what you expected.
- **Make the case smaller.** Find the smallest input that still goes wrong.
- **Read the error message again, slowly.** Especially the line and column, and the `help:` line.
- **Explain the code out loud**, line by line, to someone or something (programmers famously use a
  rubber duck). Saying what each line does often reveals the line that does not do it.

## Exercises

1. Write `findIndexOf(names: string[], wanted: string): integer || null` that returns the position
   of `wanted` in the array, or `null`. Print the result for a name that is there and one that is
   not, showing `not found` for `null`.
2. Write `safeDivide(a: integer, b: integer): integer` that throws an `Error` with the message
   `cannot divide by zero` when `b` is 0. Call it with `(10, 2)` and `(1, 0)` inside a
   `try`/`catch` that prints the message.
3. Given `const lines = ["3", "x", "10", "", "7"]`, add up the lines that are numbers and count the
   ones that are not. Print both.

<details>
<summary>Solution to exercise 1</summary>

```aevium
function findIndexOf(names: string[], wanted: string): integer || null {
    for (const i of 0..names.length) {
        if (names[i] == wanted) {
            return i
        }
    }
    return null
}

function describe(position: integer || null): string {
    if (position == null) {
        return "not found"
    }
    return `found at position ${position}`
}

const names = ["Ada", "Grace", "Alan"]
print(describe(findIndexOf(names, "Grace")))
print(describe(findIndexOf(names, "Linus")))
```

```text
found at position 1
not found
```

Why not simply `findIndexOf(names, "Linus") ?? "not found"`? Because the fallback after `??` must
have the same type as the value: an `integer` here, and `"not found"` is a `string`. Aevium
reports that as a mismatched type.

(The built-in `names.indexOf("Grace")` does the same job, but answers `-1` instead of `null`.)

</details>

<details>
<summary>Solution to exercise 2</summary>

```aevium
function safeDivide(a: integer, b: integer): integer {
    if (b == 0) {
        throw new Error("cannot divide by zero")
    }
    return a / b
}

try {
    print(safeDivide(10, 2))
    print(safeDivide(1, 0))
    print("not reached")
} catch (e) {
    print("error:", e.message)
}
```

```text
5
error: cannot divide by zero
```

</details>

<details>
<summary>Solution to exercise 3</summary>

```aevium
const lines = ["3", "x", "10", "", "7"]
let sum = 0
let bad = 0
for (const line of lines) {
    try {
        sum += integer(line)
    } catch (e) {
        bad += 1
    }
}
print(`sum ${sum}, ${bad} lines were not numbers`)
```

```text
sum 20, 2 lines were not numbers
```

</details>

Next: [Chapter 9: Bigger programs](09-bigger-programs.md)
