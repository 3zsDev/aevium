# Control flow

> **In short.** `if (condition) { ... } else { ... }` chooses; `while (condition) { ... }`
> repeats (`do { ... } while (condition)` at least once); `for (const x of things) { ... }`
> goes through an array, a string, a range or a map; `for (let i = 0; i < n; i++) { ... }`
> counts. `break` leaves a loop, `continue` skips to its next round (`break outer` and
> `continue outer` reach a loop labelled `outer:`), `return` leaves a function. `if` and `{ ... }` blocks are expressions (a `switch` is a statement): their
> value is their last line. Conditions are written in parentheses and must be booleans.

**On this page**

- [Statements and lines](#statements-and-lines)
- [`if` and `else`](#if-and-else)
- [`if` as a value](#if-as-a-value)
- [Blocks as values](#blocks-as-values)
- [`while`](#while)
- [`do ... while`](#do--while)
- [`for ... of`](#for--of)
- [Counting `for`](#counting-for)
- [`break` and `continue`](#break-and-continue), [labels](#labels-break-outer-continue-outer)
- [`return`](#return)
- [`defer`: cleanup when a block ends](#defer-cleanup-when-a-block-ends)
- [`using`: close a resource when a block ends](#using-close-a-resource-when-a-block-ends)
- [`switch`](#switch)
- [What Aevium does not have](#what-aevium-does-not-have)
- [Common mistakes](#common-mistakes)

## Statements and lines

A program is a list of statements, run from top to bottom. A statement ends at the end of its
line; a `;` is only needed to put two statements on one line. A statement continues onto the next
line when the line clearly is not finished (it ends with an operator, a comma or an open
bracket).

```aevium
const a = 1; const b = 2
const total = a +
    b
print(total)
```

```text
3
```

`//` starts a comment that runs to the end of the line; `/* ... */` comments can span lines (and
nest). `/** ... */` above a declaration is a documentation comment, written as in JSDoc, with
` * ` before each line ([tools](tools.md)); `///` is an ordinary comment (W0014 asks for `/** */`
when it sits directly above a declaration, and `av fix` rewrites it).

## `if` and `else`

```aevium
const temperature = 23
if (temperature > 30) {
    print("hot")
} else if (temperature > 20) {
    print("warm")
} else {
    print("cool")
}
```

```text
warm
```

- The condition goes in parentheses (error E0110 without them) and must be a `boolean`
  ([booleans](booleans-and-conditions.md#no-truthiness)).
- The braces are required, even for one statement.
- `else if` can be repeated; `else` is optional. There is no `elif` or `elseif` (error E0111).
- Inside `if (x != null)` and `if (x is Circle)`, the compiler knows more about `x`
  ([null](null.md), [type tests](type-tests.md)).

## `if` as a value

`if ... else` can give a value: the value of the branch that runs (its last line). Then both
branches must give the same type, and the `else` is required.

```aevium
const n = 7
const kind = if (n % 2 == 0) { "even" } else { "odd" }
const label = if (n > 100) { "huge" } else if (n > 5) { "big" } else { "small" }
print(kind, label)
```

```text
odd big
```

When one branch gives `null`, the value's type is `T || null`. The short form `cond ? a : b`
does the same for one-line choices ([booleans](booleans-and-conditions.md#choosing-a-value--)).

## Blocks as values

A block `{ ... }` used where a value goes runs its lines and gives the value of its last line.
Its variables exist only inside it. Function bodies work the same way.

```aevium
const area = {
    const w = 3
    const h = 4
    w * h
}
print(area)
```

```text
12
```

## `while`

`while (condition) { ... }` runs its body again and again as long as the condition is `true`. The
condition is checked before each round, so the body may not run at all.

```aevium
let n = 3
while (n > 0) {
    print(n)
    n -= 1
}
let tries = 0
while (true) {
    tries += 1
    if (tries == 4) {
        break
    }
}
print("tries:", tries)
```

```text
3
2
1
tries: 4
```

A `while` whose condition never becomes `false` runs forever; `while (true)` with a `break`
inside is the usual "loop until" form. A `while (true)` with no `break` of its own ends only by
`return` or an error, so a function may end with it: nothing has to follow.

## `do ... while`

`do { ... } while (condition)` checks the condition after each round, so the body always runs at
least once. `continue` goes on to the check of the condition. (`do` is a word only before `{`;
elsewhere it can be a name.)

```aevium
let n = 0
do {
    n += 1
} while (n < 3)
print(n)
let rounds = 0
do {
    rounds += 1
} while (false)
print(rounds)
```

```text
3
1
```

## `for ... of`

`for (const x of things) { ... }` runs its body once for each item, with `x` holding the item.

| `things` | `x` is |
|---|---|
| an array `T[]` | each item, in order ([arrays](arrays.md)) |
| a string | each character, as a one-character `string` ([strings](strings.md)) |
| a range `a..b` / `a..=b` (also with `step`) | each whole number from `a` up to `b` ([ranges](ranges.md)) |
| a map `Map<K, V>` | each entry as a tuple `(key, value)`, in the map's order ([maps](maps.md#looping-over-a-map)) |
| `map.keys()`, `map.values()`, `set.values()` | an array: each key or value ([maps](maps.md), [sets](sets.md)) |
| an iterator: an object with `next(): T \|\| null`, such as a [generator](functions.md#generators-function-and-yield) | each value `next()` gives, until it gives `null` ([below](#iterators-next)) |

```aevium
for (const word of ["red", "green"]) {
    print(word)
}
for (const ch of "hi") {
    print(ch)
}
for (const i of 0..3) {
    print(i)
}
for (const (name, age) of [("Ada", 36), ("Bob", 25)]) {
    print(name, age)
}
```

```text
red
green
h
i
0
1
2
Ada 36
Bob 25
```

- `const x` cannot be changed inside the body; `let x` can (changing it does not change the
  array).
- The variable can have its type written: `for (const x: integer of xs)` (with static typing it
  must, see [types](types.md#static-and-dynamic-typing)). A wider type takes each item converted:
  `for (const y: number of counts)`.
- Each round has its own `x`, so lambdas made in the loop keep their own value
  ([closures](functions.md#closures)).
- An item can be taken apart in the loop head, with any pattern of
  [destructuring](variables-and-constants.md#taking-values-apart-destructuring): a tuple
  `for (const (a, b) of pairs)`, an array `for (const [x, y] of rows)`, an object
  `for (const { name, age } of people)`.
- `for (const x in xs)` is an error (E0131): write `of`.
- Sets and objects cannot be looped over directly (error E0332); use `values()` for a set.
- For positions and items together, loop over `0..xs.length`.
- See [arrays](arrays.md#going-through-an-array) for what happens when the array changes during
  the loop.

### Iterators: `next()`

Any object whose type has a method `next()` that takes nothing and gives `T || null` can be
looped over: `for (const x of it)` calls `it.next()` before each round and stops when it gives
`null`. That is the one rule (there is no separate `Iterable`): a class becomes loopable by having
`next()`, or, for a collection that should be looped over many times, by a method that makes a
new iterator each time, most simply a [generator](functions.md#generators-function-and-yield)
method (`for (const x of list.items())`).

```aevium
class Countdown {
    declare {
        left: integer
    }
    function next(): integer || null {
        if (this.left == 0) {
            return null
        }
        this.left -= 1
        return this.left + 1
    }
}

for (const n of Countdown { left: 3 }) {
    print(n)
}
```

```text
3
2
1
```

- The loop uses the iterator up: looping over the same object again gives nothing more.
- When the type also has a method `close()` (every generator has one), the loop calls it when it
  is left from its body: `break`, `return`, an error thrown in the body (not when `next()` gave
  `null`). That is where an iterator lets go of what it holds
  ([generators](functions.md#generators-function-and-yield)).
- An interface with `function next(): integer || null` describes "any iterator of integers"; the
  values of a generator have the type `Iterator<integer>`.
- A `next` of another shape is error E0493; a type without `next` is E0332.

## Counting `for`

`for (start; condition; step) { ... }` is the counting loop of C and JavaScript: run `start` once,
then while `condition` is true run the body and then `step`.

```aevium
for (let i = 10; i > 0; i -= 3) {
    print(i)
}
for (let i = 0; i < 6; i += 2) {
    print(`even ${i}`)
}
```

```text
10
7
4
1
even 0
even 2
even 4
```

All three parts may be left out: `for (;;) { ... }` loops until `break`. (A range with a
[`step`](ranges.md#counting-down-and-in-steps-step) also counts down or in steps.)

**Several variables.** The start part can declare several variables, separated by commas, and the
step part can have several statements, run one after the other:

```aevium
for (let lo = 0, hi = 9; lo < hi; lo += 3, hi -= 3) {
    print(lo, hi)
}
```

```text
0 9
3 6
```

With one variable, each round has its own copy of it, so a lambda made in the loop keeps that
round's value (as in JavaScript). With several, they belong to the whole loop: a lambda sees
their value at the time it is called.

```aevium
let one: (() => integer)[] = []
for (let i = 0; i < 3; i++) {
    one.push(() => i)
}
let two: (() => integer)[] = []
for (let i = 0, j = 0; i < 3; i++, j++) {
    two.push(() => i)
}
print(one.map(f => f()), two.map(f => f()))
```

```text
[0, 1, 2] [3, 3, 3]
```

## `break` and `continue`

- `break` leaves the innermost loop at once; the program goes on after the loop.
- `continue` ends the current round of the innermost loop and goes on with the next one (in a
  counting `for`, the step still runs).
- Both are errors outside a loop (E0330).

```aevium
for (const i of 0..10) {
    if (i % 2 == 0) {
        continue
    }
    if (i > 7) {
        break
    }
    print(i)
}
```

```text
1
3
5
7
```

### Labels: `break outer`, `continue outer`

A name and a `:` before a loop give it a *label*. `break label` leaves that loop, and
`continue label` goes on with its next round, from any loop inside it (also from a `switch` or an
`if` there). The label is only known inside its own loop, not inside functions or lambdas written
there; a label that no loop around the statement has is error E0124.

```aevium
outer: for (const i of 0..4) {
    for (const j of 0..4) {
        if (j > i) {
            continue outer
        }
        if (i == 3) {
            break outer
        }
        print(i, j)
    }
}
```

```text
0 0
1 0
1 1
2 0
2 1
2 2
```

Any loop can have a label: `for`, `while`, `do ... while`, and a counting `for`. A plain
`break` / `continue` still means the innermost loop.

## `return`

`return value` leaves the current function with that value; `return` alone leaves a function that
gives nothing. It also leaves any loops the function is in. A `finally` block still runs on the
way out ([errors](errors.md#finally)). `return` outside a function is error E0331.

<a id="defer"></a>

## `defer`: cleanup when a block ends

`defer` followed by a call runs that call when the block it is written in ends, however it ends:
at the closing `}`, by `return`, by `break` or `continue` out of it, or because an error is thrown
through it. Several `defer`s in one block run the other way round (the last one first), so things
are undone in the opposite order to how they were set up.

```aevium
function log(text: string) {
    print(text)
}

function work(n: integer): integer {
    log("open")
    defer log("close")
    defer log("flush")
    if (n > 5) {
        return n * 2
    }
    log("working")
    n + 1
}

print(work(3))
print(work(9))
for (const i of 0..3) {
    defer log(`end of round ${i}`)
    if (i == 1) {
        continue
    }
    log(`round ${i}`)
}
```

```text
open
working
flush
close
4
open
flush
close
18
round 0
end of round 0
end of round 1
round 2
end of round 2
```

- **The block, not the function.** A `defer` belongs to the block it is written in (like Zig and
  Swift, unlike Go, where it waits for the end of the function): in a loop's body it runs at the
  end of every round; in an `if`, when the `if` is left.
- **When the arguments are worked out.** The whole call runs at the end, so its arguments are read
  then, not where `defer` is written: `defer log(count)` logs the last value of `count`.
- **The result comes first.** `return value` works the value out, then the deferred calls run,
  then the function returns it.
- **Errors.** A deferred call also runs when an error is thrown through the block, and the error
  then carries on outward unchanged (it can be caught further out). An error inside a deferred call
  itself goes outward like any other.
- Several statements: `defer { log("a"); log("b") }`.
- `defer` is followed by a call (or a `{ ... }` block): anything else is error E0129, and so is a
  `defer` at the top of a file, outside any function or block.
- A block that holds a `defer` gives its last expression as its value, as any block does: the
  value is worked out first, then the deferred calls run, then the value is used (`const x = {
  defer note("done"); 41 + 1 }` is 42, after `note` has run).
- `defer` is a word only at the start of a statement, before a name, `this` or `{`; elsewhere it
  can still be a name.

`defer` is the short form of `try { rest of the block } finally { call }`
([errors](errors.md#finally)).

<a id="using"></a>

## `using`: close a resource when a block ends

`using name = value` (language 0.7) is `const name = value` followed by `defer name.close()`: the
value's `close()` method runs when the block is left, however it is left, and several `using`s
close in the reverse order of their declaration. `close()` is the one name for it: the library's
types that hold something open (`sqlite`, `tls`, `websocket`, ...) already have it,
and your own class only needs a method `close`. A type without one is error E0310 ("no method
`close`"), pointing at the word `using`. `using` is not allowed at the top of a file (E0129).

```aevium
class Res {
    declare { name: string }
    function close() { print(`close ${this.name}`) }
}

function work(fail: boolean) {
    using a = Res { name: "a" }
    using b = Res { name: "b" }
    print("body")
    if (fail) { panic("boom") }
}

work(false)
try { work(true) } catch (e) { print(e.message) }
```

```text
body
close b
close a
body
close b
close a
boom
```

## `switch`

`switch (value) { case pattern: ... break }` compares a value against patterns and runs the
first case that fits, until `break`; `default:` runs when no case does. A case without `break` runs
on into the next one (as in JavaScript, with a warning). The cases take the patterns of
[pattern matching](pattern-matching.md). A `switch` is a statement: to get a value, set a variable
in each case (as below) or `return` from each case.

```aevium
const n = 2
let word: string
switch (n) {
    case 1:
        word = "one"
        break
    case 2:
        word = "two"
        break
    default:
        word = "many"
}
print(word)
```

```text
two
```

## What Aevium does not have

Aevium has no ... yet: `goto`; looping over a set or object directly (an object needs a `next()`
method, see [iterators](#iterators-next)); `yield` inside `catch`, `finally` or `switch`; a label on a block
that is not a loop.

## Common mistakes

**A condition without parentheses.**

```aevium fails
const x = 5
if x > 3 {
    print(x)
}
```

```text
error[E0110]: the `if` condition goes in parentheses
  --> main.av:2:4
   |
 2 | if x > 3 {
   |    ^^^^^ wrap this in `( )`
   |
   = help: write `if (condition) { ... }`
```

**An `if` without `else` used as a value.**

```aevium fails
const n = 2
const r = if (n > 5) { "big" }
```

```text
error[E0302]: `r` would hold no value
  --> main.av:2:11
   |
 2 | const r = if (n > 5) { "big" }
   |           ^^^^^^^^^^^^^^^^^^^^ this expression returns `void`
   |
   = note: a function without a return type (`: integer` after the parameters) returns nothing
```

Add an `else` branch. (The note about functions does not apply here.)

**`break` outside a loop.**

```aevium fails
const n = 1
if (n == 1) {
    break
}
```

```text
error[E0330]: `break` outside of a loop
  --> main.av:3:5
   |
 3 |     break
   |     ^^^^^ `break` can only be used inside `while` or `for`
```

See also: [ranges](ranges.md), [pattern matching](pattern-matching.md),
[booleans](booleans-and-conditions.md), [errors](errors.md), [functions](functions.md).
