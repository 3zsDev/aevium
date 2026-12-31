# Functions

> **In short.** `function name(param: type, ...): result { ... }` declares a function; a body
> can also be `=> expression`. Parameters need types; they can have default values and be passed
> by name (`greet("Ada", greeting: "Hi")`). A *lambda* is a function written as a value,
> `x => x * 2`, often passed to other functions. Functions are values: they can be stored, passed
> and returned, and a lambda keeps access to the variables around it (a *closure*). `x |> f(y)`
> means `f(x, y)`. A function named `main` runs automatically.

**On this page**

- [Declaring a function](#declaring-a-function)
- [The result: `return` and the last line](#the-result-return-and-the-last-line)
- [Parameters](#parameters), [taking them apart](#taking-parameters-apart)
- [Rest parameters and spread arguments](#rest-parameters-and-spread-arguments)
- [Default values](#default-values)
- [Arguments by name](#arguments-by-name)
- [Lambdas](#lambdas)
- [Closures](#closures)
- [Function types](#function-types)
- [Functions as values](#functions-as-values)
- [The pipe `|>`](#the-pipe-)
- [Recursion](#recursion)
- [Functions inside functions](#functions-inside-functions)
- [`main`](#main)
- [`await`](#await)
- [Generators: `function*` and `yield`](#generators-function-and-yield)
- [What functions cannot do yet](#what-functions-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Declaring a function

```aevium
function add(a: integer, b: integer): integer {
    return a + b
}

function double(n: integer): integer => n * 2      // one expression: `=>`

function sayHello(name: string) {                  // no result type: gives back nothing
    print(`Hello, ${name}!`)
}

sayHello("Ada")
print(add(2, 3), double(add(1, 1)))
```

```text
Hello, Ada!
5 4
```

- The parts: `function`, the name, the parameters in parentheses (each `name: type`), then
  optionally `:` and the result type, then the body.
- Functions are declared at the top level of a file (or as methods in classes and enums).
  They can be declared in any order: a function can call one declared further down.
- A function can be declared inside another function (`function inner(x: integer) => x + 1`);
  it can use the variables around it (see below).
- Mark a function `export` to use it from other files ([modules](modules-and-imports.md)).
- A `/** ... */` comment just above a function is its documentation: editors show it, and `av doc`
  collects it ([tools](tools.md)).

## The result: `return` and the last line

A function with a result type must give back a value of that type on every path. There are two
ways: `return value`, which leaves the function at once, or ending the body with an expression
(without a `;`), which is the body's value, like in a block.

```aevium
function sign(n: integer): string {
    if (n < 0) {
        return "negative"
    }
    if (n == 0) {
        return "zero"
    }
    "positive"                  // the last line is the result
}

function describe(n: integer): string => if (n % 2 == 0) { "even" } else { "odd" }

print(sign(-4), sign(0), sign(9), describe(7))
```

```text
negative zero positive odd
```

- A function without a result type gives back nothing (`void`). `return` alone leaves it early;
  `return value` in it is error E0306.
- A function with a result type where some path reaches the end without a value is error E0305.
- The result of a call to a function that gives nothing cannot be used (E0302).

## Parameters

Each parameter has a name and a type. A call must give a value for every parameter that has no
default, in order (or [by name](#arguments-by-name)). Too many or too few arguments is error
E0315.

Arguments are passed as they are: numbers, strings and booleans are values, so the function
cannot change the caller's variable; arrays, maps, sets and objects are references, so the
function works on the caller's very object and can change it
([arrays](arrays.md#arrays-are-shared-not-copied)).

Parameters are like `const` variables: a function cannot assign to its own parameter. Copy it
into a `let` first.

A parameter written `ref` (`function add_one(ref n: integer)`, called as `add_one(ref k)`) is
the caller's own variable, array element or field: assigning to it changes the caller's place.
See [references](references.md).

### Taking parameters apart

A parameter can be a [pattern](variables-and-constants.md#taking-values-apart-destructuring)
instead of a name: a tuple `(a, b)`, an array `[first, ...rest]` or an object `{ x, y }`. The
type is written after the whole pattern; the function gets one variable per part.

```aevium
class Point {
    declare {
        x: integer
        y: integer
    }
}
function norm({ x, y }: Point): integer => x * x + y * y
function describe([head, ...tail]: string[]): string => `${head} and ${tail.length} more`
const add = ((a, b): (integer, integer)) => a + b
print(norm(Point { x: 3, y: 4 }), describe(["a", "b", "c"]), add((2, 5)))
```

```text
25 a and 2 more 7
```

## Rest parameters and spread arguments

`...name: T[]` as the **last** parameter takes all the arguments from there on, as an array (an
empty one when there are none). At a call, `...xs` passes the items of the array `xs` as such
arguments; plain and spread arguments can be mixed.

```aevium
function log(level: string, ...parts: string[]) {
    print(`[${level}]`, parts.length, parts.join(" "))
}
log("info", "starting", "now")
log("debug")
const words = ["a", "b"]
log("warn", ...words, "!")
log("error", parts: ["by", "name"])
```

```text
[info] 2 starting now
[debug] 0 
[warn] 3 a b !
[error] 2 by name
```

- The rest parameter needs an array type, has no default value, and only the last parameter can
  be one (E0123). Methods and constructors can have one too; lambdas cannot.
- The function always gets a new array: `f(...xs)` passes a copy of `xs`, so `f` cannot change
  the caller's array through it.
- `...xs` only goes to a rest parameter: a function without one, a built-in such as `print`, and
  a parameter before the rest parameter cannot receive it (E0396). Pass the array itself there.
- A function with a rest parameter, used as a value, has a function type that takes the array:
  `log` above is a `(string, string[]) => void`.

## Rules for calls and results

`requires` and `ensures` after the signature say what must be true when a function is called and when it returns:
see [contracts](contracts.md).

## Default values

`name: type = value` gives a parameter a value to use when the call leaves it out. Parameters
with defaults come after those without.

```aevium
function greet(name: string, greeting: string = "Hello", end: string = "!"): string {
    return `${greeting}, ${name}${end}`
}
function count(xs: integer[] = []): integer => xs.length

print(greet("Ada"))
print(greet("Bob", "Hi"))
print(count(), count([1, 2]))
```

```text
Hello, Ada!
Hi, Bob!
0 2
```

The default is worked out at each call that needs it. It cannot use other parameters
(`b: integer = a * 2` is error E0201); use a sentinel such as `-1` and work it out in the body.

### Optional parameters: `b?: T`

`b?: integer` is written for `b: integer || null = null`: the call may leave `b` out and the body
sees `null`. It is a trailing parameter: a parameter after it needs a default (or `?`) too, and
a `?` parameter has no other default (all error E0135). It works the same on methods and
constructors; an interface method has no default or optional parameters (E0135).

```aevium
function label(name: string, suffix?: string): string => name + (suffix ?? "")
print(label("a"), label("a", "b"))
```

```text
a ab
```

### Defaults in a lambda

A lambda takes defaults and `?` parameters the same way: `(a: integer, b = 2) => a + b`. The
rule is the simplest one that keeps the types honest: the type of the lambda is the full
`(integer, integer) => integer`, and the call may leave arguments out only when it names the
`const` that holds the lambda. A call through any function-typed value (a parameter, a field, a
`let`, a value passed on) gives every argument (error E0315 otherwise).

```aevium
const add = (a: integer, b = 2): integer => a + b
function twice(f: (integer, integer) => integer): integer => f(1, 2) + f(3, 4)
print(add(1), add(1, 5), twice(add))
```

```text
3 6 10
```

## Arguments by name

When calling a declared function, an argument can be given with its parameter's name: `name:
value`. Named arguments can come in any order and can skip parameters that have defaults. Write
positional arguments first, then named ones.

```aevium
function greet(name: string, greeting: string = "Hello", end: string = "!"): string {
    return `${greeting}, ${name}${end}`
}

print(greet("Cy", end: "?"))
print(greet(end: ".", name: "Di"))
print(greet("Ed", greeting: "Welcome", end: "!!"))
```

```text
Hello, Cy?
Hello, Di.
Welcome, Ed!!
```

Arguments are evaluated in the order they are **written**, whatever the order of the parameters,
and then the defaults of the parameters left out, in parameter order. (Before language 0.3 they
ran in parameter order; `av fix` lists the calls where the change matters.) The one exception
is a call through `?.` (`a?.m(...)`), which runs only when `a` is not null: its named arguments
are evaluated in parameter order.

```aevium
let order: string[] = []
function note(s: string): string {
    order.push(s)
    return s
}
function pair(first: string, second: string, third: string = note("default")): string => first + second + third
print(pair(second: note("b"), first: note("a")), order)
```

```text
abdefault ["b", "a", "default"]
```

Names work for functions, methods and constructors, and for the library's functions (but for
library functions built into the compiler (not written in Aevium), such as `process.exec`, a named argument cannot skip an earlier
optional parameter yet: E0315 asks for the skipped ones). They do not
work when calling a function *value* (a lambda in a variable or a parameter), because its
parameter names are not part of its type (error E0314).

```aevium fails
function f(a: integer, b: integer): integer => a - b
print(f(b: 1, 5))
```

```text
error[E0314]: positional argument after a named argument
  --> main.av:2:15
   |
 2 | print(f(b: 1, 5))
   |               ^ move this before the named arguments
```

## Lambdas

A *lambda* is a function without a name, written where a value goes:

| Form | Meaning |
|---|---|
| `x => x * 2` | one parameter, whose type is known from where the lambda is used |
| `(a, b) => a + b` | several parameters |
| `() => 42` | no parameters |
| `(x: integer) => x * 2` | parameter with its type written |
| `(x: integer): integer => x * 2` | with the result type written |
| `(x: integer) => { ... }` | a body with several lines; its value is the last line, or `return`; with a plain `return` in it, it gives nothing (`void`) |
| `function(x: integer): integer { ... }` | the long form |

```aevium
const square = (x: integer) => x * x
const describe = (x: integer) => {
    const doubled = x * 2
    if (doubled > 10) {
        return "big"
    }
    "small"
}
const say = () => print("hi")
const cube = (x: integer): integer => { return x * x * x }

say()
print(square(5), describe(3), describe(9), cube(2))
print([1, 2, 3].map(x => x * 10))
```

```text
hi
25 small big 8
[10, 20, 30]
```

**Parameter types.** When a lambda is passed straight to something that expects a function
(`xs.map(x => ...)`, a parameter of a function type), its parameter types are taken from there.
A lambda stored in a plain variable has no such hint, so its parameters need their types (error
E0308 otherwise). In a file with [static typing](types.md#static-and-dynamic-typing), lambda
parameters always need their types (E0392).

**Result type.** A lambda's result type is worked out from what it gives back, unless written.

## Closures

A lambda can use the variables around it, even after the function that made them has finished.
It does not take a copy: it uses the variable itself, so it sees later changes and can make
them. A lambda with this kind of memory is called a *closure*.

```aevium
function makeCounter(): () => integer {
    let count = 0
    return () => {
        count += 1
        count
    }
}

const c = makeCounter()
const d = makeCounter()
print(c(), c(), c(), d())

let k = 1
const readK = () => k
k = 5
print(readK())

const fs: (() => integer)[] = []
for (const i of 0..3) {
    fs.push(() => i * 10)
}
print(fs.map(f => f()))
```

```text
1 2 3 1
5
[0, 10, 20]
```

Each call of `makeCounter` makes a new `count`, so `c` and `d` count separately. A `for` loop
makes a new variable for each round, so each lambda keeps its own `i`.

## Function types

The type of a function is written `(parameter types) => result type`:

| Type | A function that ... |
|---|---|
| `() => integer` | takes nothing and gives an `integer` |
| `(string) => boolean` | takes a `string` and gives a `boolean` |
| `(integer, integer) => integer` | takes two `integer`s and gives an `integer` |
| `(string) => void` | takes a `string` and gives nothing |
| `((integer) => integer)[]` | (an array of functions: brackets around the function type) |

Use these for parameters, variables, fields and results.

```aevium
function applyTwice(f: (integer) => integer, x: integer): integer => f(f(x))
function makeAdder(n: integer): (integer) => integer => (x: integer) => x + n

const add5 = makeAdder(5)
const times: (integer, integer) => integer = (a, b) => a * b
print(applyTwice(add5, 1), applyTwice(x => x * 3, 2), times(3, 4))
```

```text
11 18 12
```

## Functions as values

A named function can be used as a value by writing its name without parentheses: it can be
stored, passed and put in arrays like a lambda.

```aevium
function double(n: integer): integer => n * 2
function negate(n: integer): integer => -n

const steps: ((integer) => integer)[] = [double, negate, double]
let x = 3
for (const step of steps) {
    x = step(x)
}
print(x, [1, 2].map(double))
```

```text
-12 [2, 4]
```

Methods are the exception: `obj.method` without parentheses is an error; wrap it in a lambda,
`() => obj.method()`. Built-in functions such as `print` and `Math.sqrt` cannot be used as values
either (error E0208); wrap them too: `x => Math.sqrt(x)`.

## The pipe `|>`

`value |> f(more)` means `f(value, more)`: the value on the left becomes the first argument of the
call on the right. `value |> f` (without parentheses) means `f(value)`. It lets a chain of steps be
read from left to right.

```aevium
function add(a: integer, b: integer): integer => a + b
function square(n: integer): integer => n * n

print(5 |> add(3) |> square, 5 |> square)
print(square(add(5, 3)))      // the same thing, read inside out
```

```text
64 25
64
```

## Recursion

A function can call itself. Each call has its own parameters and variables.

```aevium
function factorial(n: integer): integer => if (n <= 1) { 1 } else { n * factorial(n - 1) }
function fib(n: integer): integer => if (n < 2) { n } else { fib(n - 1) + fib(n - 2) }
print(factorial(10), fib(20))
```

```text
3628800 6765
```

Very deep recursion stops the program with `panic: stack overflow (too much recursion)`. How deep
is too deep depends on the target (about 20000 calls on the interpreter); for long chains, use a
loop, or give the program a larger stack with a first line `"use stack 1G"`
([settings](projects-and-settings.md)). A lambda stored in a `const` or `let` can call itself by that name when the types of its
parameters and its result are written (or the variable's type is):
`const fact = (n: integer): integer => if (n < 2) { 1 } else { n * fact(n - 1) }`. Without
them its own name is not known yet inside it (error E0201).

## Functions inside functions

A function can be declared inside another one. It is a constant that holds a lambda, so it can
use the variables and parameters around it, from the line where it is declared on:

```aevium
function totalPrice(prices: number[], tax: number): number {
    function withTax(p: number): number => p * (1.0 + tax)
    let sum = 0.0
    for (const p of prices) {
        sum += withTax(p)
    }
    return sum
}
print(totalPrice([10.0, 20.0], 0.5))
```

```text
45.0
```

It can call itself when the types of its parameters and its result are written (it is then a
variable that holds the function by the time it runs; like every function declared inside
another one it is a constant, E0320, and it can be sent to another task, see
[concurrency](concurrency.md#what-can-go-to-another-task)). Default values and `?` parameters work as
on a top-level function (`function step(a: integer, b = 2)`), except on a function that calls
itself. Being a lambda, it cannot have type parameters or a rest parameter (E0126): declare such
a function at the top of the file.

```aevium
function countDown(n: integer): string[] {
    const out: string[] = []
    function step(k: integer) {
        if (k > 0) {
            out.push(`${k}`)
            step(k - 1)
        }
    }
    function fib(k: integer): integer => if (k < 2) { k } else { fib(k - 1) + fib(k - 2) }
    step(n)
    out.push(`fib ${fib(n)}`)
    return out
}
print(countDown(5))
```

```text
["5", "4", "3", "2", "1", "fib 5"]
```

## `main`

A function named `main` runs automatically after all the top-level statements of the program's
file. It is optional: top-level code alone is a complete program. Do not call `main()` yourself
at the top level: it is called automatically, so an explicit call runs it a second time (on
every target).

```aevium
function main() {
    print("main runs second")
}
print("top-level code runs first")
```

```text
top-level code runs first
main runs second
```

`main` may take the command-line arguments, as `args: string[]` (the same as `process.args()`,
[internal.process](internal-process.md)), and may return an `integer`: the program's exit code.
0 means success; any other number ends the program with that code (as `process.exit(code)`
does). Anything else is error E0340. An imported file cannot have a `main` (E0407).

```aevium fails args=one,two
function main(args: string[]): integer {
    print(`${args.length} arguments: ${args}`)
    return if (args.length > 1) { 2 } else { 0 }
}
```

```text
2 arguments: ["one", "two"]
```

(This program ends with exit code 2.)

## `await`

`await` waits for a JavaScript promise: it is for values from npm and Node libraries, on the JS
and wasm targets ([modules](modules-and-imports.md#npm-node-and-python)). A function that uses
`await` becomes asynchronous by itself, and so do its callers; there is no `async` keyword.
`async` may still be written before `function` or a lambda, as in JavaScript (`async function
load()`, `async event => ...`): it changes nothing. Anywhere else `async` is an ordinary name.
Awaiting inside callbacks passed to `map` and friends is not supported yet on JS and wasm.

On the interpreter, the native target and the x86 target there are no promises: `await x` is the value of `x`,
and a call of a function that waits (for `sleep`, a channel or a task's `wait()`) runs to its end
before the program goes on, so `await slow_double(21)` gives 42. On native and x86 code such a
wait blocks only the calling thread; other [tasks](concurrency.md) go on. A program written this
way prints the same on the interpreter, JS, native code and x86 code (`examples/async_tasks.av`).

## Generators: `function*` and `yield`

A *generator* is a function that gives its values one at a time. It is written `function*`, its
result type is `Iterator<T>` (the type of the values it gives), and each `yield value` gives one
value. Calling it runs nothing yet: it makes an iterator, and each `next()` runs the body up to
the next `yield` and gives that value, or `null` once the body has ended. A `for of` loop calls
`next()` for you ([iterators](control-flow.md#iterators-next)).

```aevium
function* countdown(from: integer): Iterator<integer> {
    let n = from
    while (n > 0) {
        yield n
        n -= 1
    }
}

for (const n of countdown(3)) {
    print(n)
}
const it = countdown(1)
print(it.next(), it.next(), it.next())
```

```text
3
2
1
1 null null
```

- The variables and parameters keep their values between two `next()` calls; each call of the
  generator makes a new, independent iterator.
- `yield* other` gives every value of `other`: another generator, an array, a range or a string.
- `return` (without a value) ends the generator; so does the end of the body. An error thrown in
  the body reaches the caller of `next()`, and the generator is then finished.
- Methods can be generators too: `function* items(): Iterator<T>` in a class (also a generic
  one) gives the class a way to be looped over: `for (const x of list.items())`.
- Generic generators work: `function* pairs<T>(xs: T[]): Iterator<T>`.
- A parameter `it: Iterator<integer>` takes the result of any generator of integers.

```aevium
class Bag<T> {
    declare {
        items: T[]
    }
    function* backwards(): Iterator<T> {
        let k = this.items.length - 1
        while (k >= 0) {
            yield this.items[k]
            k -= 1
        }
    }
}

function* both(): Iterator<string> {
    yield* Bag { items: ["a", "b"] }.backwards()
    yield* ["x", "y"]
}

const all: string[] = []
for (const s of both()) {
    all.push(s)
}
print(all)
```

```text
["b", "a", "x", "y"]
```

**Where `yield` may stand.** `yield value` is a statement of its own. It may be written in the
blocks of `if` / `else`, `while`, `do ... while`, counting `for` and `for of` (with `break`,
`continue` and labels as usual), and in a `try` block, so also after a `defer` or `using` in the
same block. Statements without a `yield` can be anything (`try`, `switch`, lambdas). Not
supported, each with error E0492: a `yield` inside a `catch` or `finally` block (or a
`defer { ... }` block), or inside a `switch`; a
`for of` over an `any` value with a `yield` in it; `return`, `break` or `continue` that leave the
`finally` of a `try` holding a `yield`. A `yield` has no value: `const x = yield 1` is error E0101.

Each round of a loop has its own variables here too: a lambda made in a round and yielded keeps
that round's `i`, also when it is called after the generator has gone on.

**Cleanup and `close()`.** A generator can hold a resource across its `yield`s and still clean
up, however the loop over it ends:

```aevium
class Log {
    declare {
        name: string
    }
    function close() {
        print("closed", this.name)
    }
}

function* lines(name: string): Iterator<string> {
    using log = Log { name: name }
    try {
        for (const i of 0..10) {
            yield `${name} ${i}`
        }
    } finally {
        print("finally of", name)
    }
}

for (const line of lines("a")) {
    print(line)
    if (line == "a 1") {
        break
    }
}
const it = lines("b")
print(it.next())
it.close()
print(it.next())
```

```text
a 0
a 1
finally of a
closed a
b 0
finally of b
closed b
null
```

- An iterator may have a method `close()`; every generator has one. It runs the `finally`
  blocks (and the `defer` / `using` cleanups) around the `yield` the generator stopped at,
  inner first, and ends the generator. Closing one that has not started or has ended does
  nothing.
- `for (const x of it)` calls `it.close()` when the loop is left from its body: `break`, a
  labelled `break` / `continue` of an outer loop, `return`, an error thrown in the body. Not when
  `next()` gave `null` or threw. So a generator left with `break` is finished: a second loop over
  the same iterator gives nothing (as in JavaScript). `yield* other()` closes `other` the same way.
- `using it = gen()` closes the iterator when the block ends; use it to take a few values by hand.
- An error in the generator's body runs the `finally` blocks around it, keeps its place and
  stack trace, and reaches the caller of `next()`; the generator is then finished. A `catch`
  around a `yield` takes the errors of the generator's own code (not those of the loop's body).

**Limits of the values.** `null` is what `next()` gives at the end, so a generator cannot give
`T || null` or `any` values (E0491). Other errors: a `yield` outside a `function*` or inside a
lambda (E0490), `return value` in a generator, a missing `Iterator<T>` result type, a `function*`
declared inside another function, `ref` parameters (all E0491). `next()` takes no value (there is
no `next(v)` as in JavaScript); `close()` takes the place of `return()`, and there is no `throw()`.

## What functions cannot do yet

Aevium has no ... yet:

- named functions inside functions that call themselves and have default values (declare them at
  the top of the file);
- spreading an array into parameters that are not a rest parameter (`f(...pair)`);
- defaults that depend on other parameters;
- overloading (two functions with the same name);
- a lambda that receives the item's position in `map` and friends.

## Common mistakes

**Returning a value without saying the result type.**

```aevium fails
function five() {
    return 5
}
```

```text
error[E0306]: returning a value from a function without a return type
  --> main.av:2:12
   |
 2 |     return 5
   |            ^ this is an `integer`
   |
   = help: declare the return type after the parameters: `): integer`
```

**A path without a result.**

```aevium fails
function check(n: integer): string {
    if (n > 0) {
        return "positive"
    }
}
```

```text
error[E0305]: function `check` may not return a value
  --> main.av:2:5
   |
 1 | function check(n: integer): string {
   |                             ------ `check` is declared to return `string`
 2 |     if (n > 0) {
   |     ^^^^^^^^^^^^ the body ends here without producing a value
   |
   = help: end the body with the value to return (without `;`), or use `return <value>`
```

**A stored lambda without parameter types.**

```aevium fails
const double = x => x * 2
```

```text
error[E0308]: cannot infer the type of parameter `x`
  --> main.av:1:16
   |
 1 | const double = x => x * 2
   |                ^ type needed here
   |
   = help: annotate it: `(x: integer) => ...`
```

**Calling something that is not a function.**

```aevium fails
const n = 5
print(n())
```

```text
error[E0316]: `integer` is not a function
  --> main.av:2:7
   |
 2 | print(n())
   |       ^ this is an `integer`, it cannot be called
```

See also: [generics](generics.md), [control flow](control-flow.md), [classes](classes.md)
(methods), [arrays](arrays.md#with-a-function) (functions that take functions),
[errors](errors.md).
