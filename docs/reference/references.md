# References: `ref`

> **In short.** A `ref` is another name for a place that holds a value: a `let` variable, an
> element of an array, or a field of an object. Assigning to the `ref` changes that place. A
> parameter written `ref n: integer` lets a function change the caller's variable, and the call
> writes `ref` too: `addOne(ref k)`. `ref name = place` gives a place a second name, and
> `for (ref x of xs)` visits the elements of an array themselves, so the loop can change them. A
> `ref` is not a value: it cannot be stored, returned or used inside a lambda, so it can never
> point at something that is gone.

**On this page**

- [`ref` parameters](#ref-parameters)
- [What a `ref` can name](#what-a-ref-can-name)
- [Another name for a place: `ref name = place`](#another-name-for-a-place-ref-name--place)
- [Changing the elements of an array: `for (ref x of xs)`](#changing-the-elements-of-an-array-for-ref-x-of-xs)
- [Exactly the same type](#exactly-the-same-type)
- [What a `ref` keeps](#what-a-ref-keeps)
- [A `ref` is not a value](#a-ref-is-not-a-value)
- [Which functions can take a `ref`](#which-functions-can-take-a-ref)
- [`ref` is a word only in its place](#ref-is-a-word-only-in-its-place)
- [Targets](#targets)
- [What references cannot do](#what-references-cannot-do)
- [Common mistakes](#common-mistakes)

## `ref` parameters

An ordinary parameter is a copy of a number, a string or a boolean, and a function cannot assign
to it ([functions](functions.md#parameters)). A parameter written `ref` is the caller's own
variable under another name: when the function assigns to it, the caller's variable changes.

The word `ref` is written twice: at the parameter (`ref n: integer`) and at the call
(`addOne(ref k)`). A reader of the call sees at once which variables it may change.

```aevium
function addOne(ref n: integer) {
    n += 1
}

function swap<T>(ref a: T, ref b: T) {
    const t = a
    a = b
    b = t
}

let k = 5
addOne(ref k)
addOne(ref k)
let left = "left"
let right = "right"
swap(ref left, ref right)
print(k, left, right)
```

```text
7 right left
```

- Reading a `ref` parameter gives the value that is in the caller's place now; assigning to it,
  or `+=` and the other compound assignments, change that place.
- A `ref` parameter can be passed on to another function that takes a `ref`: `addOne(ref n)`
  inside a function whose `n` is a `ref`.
- `ref` parameters and ordinary parameters can be mixed, and named arguments work:
  `setTwice(v: 20, n: ref n)`.
- Generic functions can take a `ref`: `swap<T>(ref a: T, ref b: T)` above works for any type.
- Two `ref` arguments may name the same place (`both(ref n, ref n)`): each change is made to that
  one place, in the order the function makes them.

```aevium
function addOne(ref n: integer) {
    n += 1
}

function setTwice(ref n: integer, v: integer) {
    n = v
    addOne(ref n)          // a `ref` passed on
    addOne(ref n)
}

function both(ref a: integer, ref b: integer) {
    a += 1
    b += 10
}

let n = 1
setTwice(ref n, 40)
print(n)
setTwice(v: 20, n: ref n)
print(n)
both(ref n, ref n)
print(n)
```

```text
42
22
33
```

For arrays, maps and objects, an ordinary parameter is already enough to change their contents,
because they are shared ([objects](objects-and-define.md#objects-are-shared-not-copied)). A `ref`
is needed only to put a *different* array or object in the caller's variable:

```aevium
function addTwice(xs: integer[], v: integer) {
    xs.push(v)              // changes the caller's array: no `ref` needed
    xs.push(v)
}

function replace(ref xs: integer[]) {
    xs = [0]                // the caller's variable now holds a new array
}

let list = [1]
addTwice(list, 2)
print(list)
replace(ref list)
print(list)
```

```text
[1, 2, 2]
[0]
```

## What a `ref` can name

A `ref` names a *place*: something that can be assigned to and that keeps its value.

| Can name | Example |
|---|---|
| a variable declared with `let` (also at the top level of a file) | `ref k` |
| an element of an array, at any depth | `ref xs[i]`, `ref grid[y][x]` |
| a field of an object | `ref account.balance`, `ref self.count` in a method |
| a field inside a [value](value-types.md) that is itself a place | `ref points[0].x`, `ref shape.center.y` |
| another `ref` | `ref n`, where `n` is a `ref` parameter or a `ref` name |

```aevium
function addOne(ref n: integer) {
    n += 1
}

class Counter {
    declare {
        count: integer = 0
        name: string = "clicks"
    }

    function bump() {
        addOne(ref self.count)         // a field of this object
    }
}

const xs = [1, 2, 3]
addOne(ref xs[0])                      // an element of an array
const grid = [[1, 2], [3, 4]]
addOne(ref grid[1][1])                 // an element of an array inside an array
const c = Counter {}
c.bump()
addOne(ref c.count)                    // a field of an object
print(xs, grid, c.count)
```

```text
[2, 2, 3] [[1, 2], [3, 5]] 2
```

A `ref` cannot name (error E0431, each with a help line that says what to do instead):

- a `const`, or an ordinary parameter (parameters are constants): declare it with `let`, or copy
  it first (`let n2 = n`);
- the variable of `for (const x of xs)`, which is a copy of each element: write
  `for (ref x of xs)` instead;
- a temporary: a literal, an expression such as `k + 1`, or the result of a call;
- a property with a getter, or an entry of a map (`m[key]`): these are values handed out, not
  places; store the value in a variable, pass `ref v`, and store `v` back;
- a part of a tuple (`t.0`), which cannot be changed at all;
- a character of a string (`s[0]`): strings cannot be changed in place;
- a field read with `?.`: check for `null` first, then write `ref obj.field`;
- a `readonly` field: that one is reported as error E0382, like any assignment to it.

## Another name for a place: `ref name = place`

`ref name = place` gives a place a second name until the end of the block. Reading the name
reads the place; assigning to the name changes the place. A type may be written,
`ref total: integer = k`; it must be exactly the type of the place (E0433 otherwise).

```aevium
let total = 1
ref t = total
t += 10
print(total)

const grid = [[1, 2], [3, 4]]
ref corner = grid[1][1]
corner *= 10
ref row: integer[] = grid[0]
row.push(5)
print(grid)
```

```text
11
[[1, 2, 5], [3, 40]]
```

## Changing the elements of an array: `for (ref x of xs)`

In `for (const x of xs)`, `x` is a copy of each element. In `for (ref x of xs)`, `x` is the
element itself, so assigning to `x` changes the array. A type may be written:
`for (ref w: string of words)`.

```aevium
const prices = [1.5, 2.0, 4.25]
for (ref p of prices) {
    p *= 2
}
print(prices)

const words = ["a", "b", "c"]
for (ref w: string of words) {
    if (w == "b") {
        continue
    }
    w = w + w
}
print(words)

const rows = [[1], [2, 3]]
for (ref r of rows) {
    for (ref v of r) {
        v = -v
    }
    r.push(0)
}
print(rows)
```

```text
[3.0, 4.0, 8.5]
["aa", "b", "cc"]
[[-1, 0], [-2, -3, 0]]
```

- The loop works on arrays and maps (below): `for (ref ch of text)` on a string is error E0431.
  Loop with `for (const x of ...)` to read its characters.
- The array must be kept somewhere: a variable, a field, an element (since language 0.5). An
  array made just for the loop, such as `m.values()` or `xs.slice(1)`, is error E0431: the loop
  would change a copy that is thrown away right after.
- The loop visits index 0, 1, 2, ... for as long as the index is below the array's length *at
  that moment*. Elements pushed during the loop are visited too; if the loop removes elements,
  it stops sooner.
- `break`, `continue` and labels (`outer: for (ref x of xs)`, `continue outer`) work as in any
  loop ([control flow](control-flow.md#labels-break-outer-continue-outer)).

```aevium
const q = [1, 2]
for (ref x of q) {
    if (q.length < 5) {
        q.push(x * 10)          // visited later in this same loop
    }
    x += 1
}
print(q)
```

```text
[2, 3, 11, 21, 101]
```

### The values of a map: `for (ref v of m)`

Over a `Map`, `v` is each value in turn, in the map's order, and what the loop does to it is
kept in the map: after each round (also when the round ends with `break`, `continue`,
`return` or an error) the value goes back under its key. A key the loop removed is not added
again. To read the keys too, loop with `for (const (k, v) of m)` and `m.set(k, ...)`.

```aevium
value class Stock { declare { count: integer } }

const prices: Map<string, number> = new Map()
prices.set("pen", 1.5)
prices.set("ink", 4.0)
for (ref p of prices) {
    p *= 2.0
}
const stock: Map<string, Stock> = new Map()
stock.set("pen", Stock { count: 3 })
for (ref s of stock) {
    s.count -= 1
}
print(prices, stock.get("pen")!.count)
```

```text
Map { "pen" => 3.0, "ink" => 8.0 } 2
```

## Exactly the same type

A `ref` has exactly the type of the place it names. No conversion happens through a `ref`, in
either direction: an `integer` variable cannot be passed for `ref x: number`, and a `string`
variable cannot be passed for `ref s: string || null` (E0433). The reason: the function may put
any `number` (or `null`) into the place, and the caller's variable could not hold it.

```aevium fails
function half(ref x: number) {
    x = x / 2.0
}

let k = 10
half(ref k)
```

```text
error[E0433]: a `ref` needs exactly the parameter's type
  --> main.av:6:6
   |
 1 | function half(ref x: number) {
   |                   - parameter `x` is declared here
...
 6 | half(ref k)
   |      ^^^^^ this is an `integer`, the parameter is `number`
   |
   = note: no conversion happens through a `ref`: the function may store any `number` in the place, and reads what is there as `number`
   = help: pass a variable of type `number`, or take the parameter by value
```

Pass a variable of the parameter's exact type, or take the parameter by value and give the new
value back as the result. Sized numbers keep their own rules through a `ref`: a `ref` to a `u8`
wraps around as the `u8` variable would.

```aevium
let small: u8 = 250
ref s = small
s += 10
print(small)
```

```text
4
```

## What a `ref` keeps

What a `ref` remembers depends on what it names:

- **A variable:** the variable itself.
- **A field, `ref r = obj.field`:** the object, worked out once when the `ref` is made, and the
  field. If `obj` later holds another object, the `ref` still names the field of the first one.
- **An element, `ref r = xs[i]`:** the array and the index, both worked out once when the `ref`
  is made, from left to right. Changing `i` afterwards does not move the `ref`.

```aevium
class Item {
    declare {
        count: integer = 1
    }
}
class Holder {
    declare {
        item: Item = Item {}
    }
}

let i = 0
const ys = [10, 20, 30]
ref slot = ys[i]
i = 2                       // the `ref` still names element 0
slot += 5
print(ys)

const h = Holder {}
const old = h.item
ref c = h.item.count
h.item = Item { count: 50 }
c += 1                      // the field of the object that was there when the `ref` was made
print(old.count, h.item.count)
```

```text
[15, 20, 30]
2 50
```

The element of an array is looked up again each time the `ref` is used, with the usual bounds
check. So the array may change size while a `ref` to one of its elements is in use:

- if it **grows**, the `ref` still names the same index;
- if it **shrinks** so that the index is gone, using the `ref` stops the program with the usual
  `index out of bounds` error, exactly as `xs[i]` would, and `try` can catch it;
- making a `ref` to an index that does not exist stops the same way at once.

A `ref` can therefore never read or write memory that was freed or moved, on any target.

```aevium
function growThenSet(ref slot: integer, xs: integer[]) {
    for (const i of 0..100) {
        xs.push(i)          // the array grows
    }
    slot = 77               // still element 1
}

function shrinkThenSet(ref slot: integer, xs: integer[]) {
    xs.clear()
    slot = 1                // element 1 is gone
}

const xs = [1, 2, 3]
growThenSet(ref xs[1], xs)
print(xs.length, xs[0], xs[1], xs[2])

const ys = [1, 2, 3]
try {
    shrinkThenSet(ref ys[1], ys)
} catch (e) {
    print(e.message)
}
try {
    ref gone = ys[4]
    print(gone)
} catch (e) {
    print(e.message)
}
```

```text
103 1 77 3
index out of bounds: the length is 0 but the index is 1
index out of bounds: the length is 0 but the index is 4
```

Fields inside [values](value-types.md) are followed again at each use too: after
`ref vx = v.x`, where `v` is a `let` variable of a value type, assigning a whole new value to `v`
and then `vx += 1` changes the new `v`.

## A `ref` is not a value

There is no "reference type". A `ref` exists only as a parameter, a `ref` name or a loop
variable, and only while the function that has it runs. This is what makes it safe: the place a
`ref` names always outlives the `ref`.

- `ref` is written before an argument for a `ref` parameter, in `ref name = place`, and in
  `for (ref x of xs)`. Where a value is expected, such as `print(ref k)` or `return ref k`, it is
  error E0430. To use the value, leave out `ref`.
- A `ref` cannot be stored in a field, an array or a map, and a function cannot return one:
  reading the name gives the value, and that value is what is stored or returned.
- A `ref` name can be used only in the function that declares it, not inside a lambda or a
  function declared inside it (E0434): a lambda may be kept and called later, when the place may
  be gone. Copy the value into a variable before the lambda (`const v = n`), or pass the `ref`
  on to a function with a `ref` parameter.

```aevium
function addOne(ref n: integer) {
    n += 1
}

function bumpAll(ref n: integer, times: integer) {
    const start = n             // a copy of the value, which a lambda may use
    const describe = () => `from ${start}`
    for (const _ of 0..times) {
        addOne(ref n)
    }
    print(describe(), "to", n)
}

let k = 1
bumpAll(ref k, 3)
```

```text
from 1 to 4
```

## Which functions can take a `ref`

Because a `ref` lives only as long as the call it is passed to, a function with a `ref`
parameter must be called directly, by its name (E0434 otherwise):

- top-level functions, ordinary methods and `static` methods can have `ref` parameters;
- a lambda cannot;
- a function with a `ref` parameter cannot be used as a value (`const f = addOne`): wrap the
  call in a lambda that owns its variable, `x => { let v = x; addOne(ref v); v }`;
- constructors, getters and setters, the methods of an interface (and the methods that
  implement one), and `extern` functions cannot have `ref` parameters;
- a `ref` parameter cannot have a default value: there is no caller's variable to fall back on.

```aevium
function addOne(ref n: integer) {
    n += 1
}

class Account {
    declare {
        balance: integer = 0
    }

    function takeFrom(ref wallet: integer, amount: integer) {
        wallet -= amount
        self.balance += amount
    }
    static function reset(ref n: integer) {
        n = 0
    }
}

const acc = Account {}
let wallet = 50
acc.takeFrom(ref wallet, 20)
print(wallet, acc.balance)
Account.reset(ref wallet)
const plusOne = (x: integer) => {
    let v = x
    addOne(ref v)
    v
}
print(wallet, [1, 2, 3].map(plusOne))
```

```text
30 20
0 [2, 3, 4]
```

## `ref` is a word only in its place

`ref` has its meaning only where it is written before a name in the positions above. Everywhere
else it is an ordinary name, so programs written before references existed keep working:

```aevium
const ref = "a name like any other"
print(ref)
```

```text
a name like any other
```

## Targets

References work the same on the interpreter, JavaScript, WebAssembly, native code and the direct
x86 target (`-t x86`), and they agree exactly, including the `index out of bounds` error when an
element is gone. In native code a `ref` to a variable or a field is a plain address; a `ref` that
may name an element of an array keeps the array and the index, as described
[above](#what-a-ref-keeps). On x86 every `ref` keeps where its place is (variable, object and
field, or array and index) and finds the place again at each use. On the other own targets (ARM64, WASI,
microcontrollers) a `ref` to a part of a value (`ref xs[i].x`, `ref o.v.x`) does the same.

## What references cannot do

Aevium has no ..., by design:

- `ref` as a result type, or a `ref` field: a `ref` cannot outlive the call it belongs to;
- a `ref` declared outside a lambda used inside it: copy the value first.

A single entry of a map cannot be named with `ref` (`ref m["a"]` is E0431): read it, change the
copy, and `set` it back, or loop over the values with [`for (ref v of m)`](#the-values-of-a-map-for-ref-v-of-m).

## Common mistakes

**`ref` missing at the call.** The call must say that the function may change the variable
(E0432). The opposite, `ref` for a parameter that is not a `ref`, is E0432 too.

```aevium fails
function addOne(ref n: integer) {
    n += 1
}

let k = 1
addOne(k)
```

```text
error[E0432]: parameter `n` is a `ref`: the argument needs `ref` too
  --> main.av:6:8
   |
 1 | function addOne(ref n: integer) {
   |                     - declared `ref` here
...
 6 | addOne(k)
   |        ^ write `ref` before this
   |
   = note: the function can change what is passed for a `ref` parameter, and the call says so
   = help: write `ref` before the argument, e.g. `f(ref n)`; it must be a variable, a field or an array element
```

**A `ref` to a constant.** A `const` cannot change, so no `ref` can name it (E0431):

```aevium fails
function addOne(ref n: integer) {
    n += 1
}

const k = 1
addOne(ref k)
```

```text
error[E0431]: cannot take a `ref` to `k` because it is a constant
  --> main.av:6:12
   |
 5 | const k = 1
   |       - `k` is declared as a constant here
 6 | addOne(ref k)
   |            ^ a `ref` could change it
   |
   = help: declare it with `let` to allow changes: `let k = ...`
```

**Changing the loop variable of `for (const x of xs)`.** It is a copy of each element; write
`for (ref x of xs)`:

```aevium fails
function addOne(ref n: integer) {
    n += 1
}

const xs = [1, 2, 3]
for (const x of xs) {
    addOne(ref x)
}
```

```text
error[E0431]: cannot take a `ref` to `x` because it is a constant
  --> main.av:7:16
   |
 6 | for (const x of xs) {
   |            - `x` is a copy of each element of `xs` in turn
 7 |     addOne(ref x)
   |                ^ a `ref` could change it
   |
   = help: loop with `for (ref x of xs)`: then `x` is the element itself
```

**`ref` where a value is expected (E0430).**

```aevium fails
let k = 1
print(ref k)
```

```text
error[E0430]: `ref` cannot be used here
  --> main.av:2:7
   |
 2 | print(ref k)
   |       ^^^^^ this is not an argument for a `ref` parameter
   |
   = note: `ref` is written in three places: an argument for a parameter declared `ref` (`addOne(ref k)`), `ref name = place`, and `for (ref x of array)`
   = help: to use the value, remove `ref`
```

**A `ref` in a lambda (E0434).**

```aevium fails
function later(ref n: integer): () => integer {
    return () => n + 1
}
```

```text
error[E0434]: a `ref` cannot be used inside another function
  --> main.av:2:18
   |
 1 | function later(ref n: integer): () => integer {
   |                    - the `ref` is declared here
 2 |     return () => n + 1
   |                  ^ used in a lambda or a function declared inside
   |
   = note: a lambda may be kept and called later, when the place the `ref` names may be gone
   = help: copy the value into a variable before the lambda (`const v = name`), or pass the `ref` on to a function with a `ref` parameter
```

See also: [functions](functions.md#parameters), [value types](value-types.md),
[arrays](arrays.md), [objects](objects-and-define.md).
