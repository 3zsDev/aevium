# Arrays

> **In short.** An array is a list of values in a fixed order, written `[1, 2, 3]`. Its type is
> `T[]` ("an array of `T`"): all its items have the same type. Positions (indexes) count from 0;
> reading or writing a position that does not exist stops the program. Arrays are shared, not
> copied: two names can refer to the same array. Methods either change the array (`push`, `sort`,
> ...) or give back something new (`map`, `slice`, ...); the table [All methods at a
> glance](#all-methods-at-a-glance) says which.

**On this page**

- [Writing an array](#writing-an-array)
- [The type of an array](#the-type-of-an-array)
- [Reading and changing items](#reading-and-changing-items)
- [Arrays are shared, not copied](#arrays-are-shared-not-copied)
- [Going through an array](#going-through-an-array)
- [Printing an array](#printing-an-array)
- [All methods at a glance](#all-methods-at-a-glance)
- [Size: `length`, `isEmpty`](#size)
- [Adding and removing: `push`, `pop`, `insert`, `remove`, `clear`](#adding-and-removing)
- [Looking at items: `first`, `last`, `at`, `includes`, `indexOf`](#looking-at-items)
- [Copies and parts: `copy`, `slice`, `concat`](#copies-and-parts)
- [Order: `sort`, `reverse`](#order)
- [Numbers: `sum`, `min`, `max`](#numbers)
- [Text: `join`](#text)
- [With a function: `map`, `filter`, `forEach`, `find`, `findIndex`, `some`, `every`, `count`, `reduce`](#with-a-function)
- [Where JavaScript gives `undefined`, Aevium stops](#where-javascript-gives-undefined-aevium-stops)
- [What arrays cannot do yet](#what-arrays-cannot-do-yet)
- [Differences between targets](#differences-between-targets)
- [Common mistakes](#common-mistakes)

## Writing an array

Write the items between square brackets, separated by commas. A comma after the last item is
allowed, which is handy when the array spans several lines.

```aevium
const planets = ["Mercury", "Venus", "Earth"]
const primes = [
    2,
    3,
    5,
]
const nothing: string[] = []
print(planets, primes, nothing)
```

```text
["Mercury", "Venus", "Earth"] [2, 3, 5] []
```

**Spread.** `...xs` inside the brackets puts in all the items of the array `xs`, at that place.
The result is always a new array, so `[...xs]` is a copy:

```aevium
const xs = [1, 2, 3]
const ys = [0, ...xs, 4, ...xs]
const copy = [...xs]
copy.push(9)
print(ys, xs, copy)
```

```text
[0, 1, 2, 3, 4, 1, 2, 3] [1, 2, 3] [1, 2, 3, 9]
```

`[a, ...xs, b]` is short for `[a].concat(xs).concat([b])`: the parts are computed from left to
right. Only arrays can be spread (for a set or a map, spread `s.values()`).

A [range](ranges.md) used as a value is the array of its numbers: `0..5` is `[0, 1, 2, 3, 4]`.
There is no `new Array(10)`. To start with a given number of items, write that number in the type
and give `[]`: every item is then `0` (`0.0`, `false`, `""` or `null`, after the item type). The
number is only used to fill the array: it is an ordinary array, and `push` still works. A literal
written for such a type must have exactly that many items, and `[]` cannot fill an array of a
type without such a value, such as a class (both are error E0475).

```aevium
const zeros: integer[5] = []
const names: string[2] = []
print(zeros, names)
```

```text
[0, 0, 0, 0, 0] ["", ""]
```

For other starting values, start empty and [`push`](#xspushvalue) in a loop:

```aevium
const squares: integer[] = []
for (const i of 0..5) {
    squares.push(i * i)
}
print(squares)
```

```text
[0, 1, 4, 9, 16]
```

## The type of an array

An array of `integer`s is an `integer[]`, an array of strings a `string[]`, and so on. The type
is worked out from the items, so you rarely write it. All items must have the same type:

```aevium fails name=mixed.av
const things = [1, "two", 3]
```

```text
error[E0301]: array elements must all have the same type
  --> mixed.av:1:20
   |
 1 | const things = [1, "two", 3]
   |                    ^^^^^ expected `integer`, found `string`
   |                 - the first element is an `integer`
```

The one mix that works is whole numbers with numbers that have a fraction: `[1, 2.5]` is the
`number[]` `[1.0, 2.5]` ([numbers](numbers.md#whole-numbers-where-a-number-is-expected)).

**An empty array needs its type written**, because there is nothing to work it out from:
`const names: string[] = []`. Without it you get error E0303 ("cannot infer the type of an empty
array"). Where the type is already known, for example when an empty array is passed to a
parameter of type `string[]` (or `string[] || null`), no annotation is needed; nor in
`if (none) { [] } else { names }`, where the other branch tells it.

**Arrays inside arrays.** `integer[][]` is an array of arrays of integers: a grid.
`grid[1][0]` is item 0 of item 1.

```aevium
const grid = [[1, 2], [3, 4]]
grid[1][0] = 9
print(grid, grid[1][0], grid.length, grid[0].length)
```

```text
[[1, 2], [9, 4]] 9 2 2
```

**Items that may be missing.** An array that can hold `null` says so, with brackets around the
item type: `(integer || null)[]`. (`integer || null[]` would not mean the same.) See [null](null.md).

```aevium
const readings: (integer || null)[] = [12, null, 15]
print(readings, readings.some(x => x == null))
```

```text
[12, null, 15] true
```

(`readings.includes(null)` is `true`: see [`includes`](#xsincludesvalue).)

The type of an array can also be any of your own types (`Point[]`), a tuple type
(`(string, integer)[]`), a function type (`((integer) => integer)[]`) or `any[]`.

## Reading and changing items

`xs[i]` is the item at position `i`. Positions count from 0, so the last item is at
`xs.length - 1`. `xs[i] = value` replaces that item.

```aevium
const letters = ["a", "b", "c"]
print(letters[0], letters[2], letters[letters.length - 1])
letters[1] = "B"
print(letters)
```

```text
a c c
["a", "B", "c"]
```

**A position that does not exist stops the program** (a *panic*, see [errors](errors.md)). This
includes negative positions: `xs[-1]` is not the last item, as it is in Python. Writing past the
end does not make the array longer either; use `push` for that.

```aevium fails name=past_end.av
const letters = ["a", "b", "c"]
print(letters[3])
```

```text

panic: index out of bounds: the length is 3 but the index is 3
 --> past_end.av:2:7
   |
 2 | print(letters[3])
   |       ^^^^^^^

stack trace (most recent call first):
    0: <top level>      at past_end.av:2:7
```

The same message, with `the index is -1`, comes for `letters[-1]`, and for `letters[3] = "d"`.
Like other panics, it can be caught with `try` / `catch` ([errors](errors.md)). To count from the
end, use [`xs.at(-1)`](#xsatindex).

**Parts.** `xs[start..end]` is a new array with the items from `start` up to, not including,
`end` (the same as [`xs.slice(start, end)`](#xsslicestart-end)); `xs[start..=last]` includes
`last`, and either bound may be left out. See [ranges](ranges.md#slices-xsab).

```aevium
const letters = ["a", "b", "c", "d"]
print(letters[1..3], letters[1..=3], letters[2..], letters[..1])
```

```text
["b", "c"] ["b", "c", "d"] ["c", "d"] ["a"]
```

**Taking an array apart.** `const [first, second] = xs` declares a variable for each of the first
items, and `const [head, ...rest] = xs` puts the others in a new array; see
[variables](variables-and-constants.md#taking-values-apart-destructuring).

## Arrays are shared, not copied

A variable holds a *reference* to an array: a way to find it. `const b = a` makes a second name
for the same array, so a change through one name shows through the other. The same happens when
you pass an array to a function or store it in an object: the function can change your array.

```aevium
const mine = [1, 2, 3]
const yours = mine
yours.push(4)
print(mine)

function addZero(xs: integer[]) {
    xs.push(0)
}
addZero(mine)
print(mine)

const separate = mine.copy()
separate.push(99)
print(mine, separate)
```

```text
[1, 2, 3, 4]
[1, 2, 3, 4, 0]
[1, 2, 3, 4, 0] [1, 2, 3, 4, 0, 99]
```

**`const` does not freeze an array.** `const xs = [1]` means the name `xs` always refers to this
one array; the array itself can still change (`xs.push(2)` is fine). What `const` forbids is
`xs = [5]`. To give a name a different array later, use `let`.

**`==` compares the items** (since language 0.4): two arrays are equal when they have the same
length and their items are equal one by one, with `==` for each item (so arrays of arrays and of
`value class` objects compare all the way down; a `class` compares by identity unless it has `operator ==`). `xs.includes(x)` and `xs.indexOf(x)` use the same
`==`.

```aevium
const a = [1, 2, 3]
const b = [1, 2, 3]
const c = a
print(a == b, a == c, a != [1, 2], [[1], [2]] == [[1], [2]])
```

```text
true true true true
```

Whether two names refer to the very same array is not asked with `==` any more; change one
and look at the other. (A project written for language 0.3 or older keeps the old meaning, "the
same array", until `av fix`, which lists each such comparison.)

## Going through an array

`for (const x of xs)` runs its body once for each item, in order. When you also need the
position, loop over the range `0..xs.length`, which gives exactly the valid positions. See
[control flow](control-flow.md) for loops in general.

```aevium
const scores = [72, 95, 88]
for (const s of scores) {
    print(s)
}
for (const i of 0..scores.length) {
    print(`${i}: ${scores[i]}`)
}
```

```text
72
95
88
0: 72
1: 95
2: 88
```

**Changing an array while looping over it** is allowed, but the loop sees the change: items
pushed during the loop are visited too, and removing an item shifts the rest so that one is
skipped. Loop over a [`copy()`](#xscopy) if you need to change the original.

```aevium
const xs = [1, 2, 3, 4]
for (const x of xs) {
    if (x == 2) {
        xs.remove(0)
    }
    print(x)
}
```

```text
1
2
4
```

(`3` was skipped: removing item 0 moved `3` into the position the loop had just visited.)

## Printing an array

`print` shows an array with its items between brackets. Strings inside are shown in quotes, so you
can see where each one starts and ends; numbers with a fraction always show a decimal point.
`string(xs)` and `${xs}` in a template string give the same text.

```aevium
print([1, 2], [1.0, 2.5], ["a", "b c"], [true], [[1], []])
print(`items: ${["x", "y"]}`)
```

```text
[1, 2] [1.0, 2.5] ["a", "b c"] [true] [[1], []]
items: ["x", "y"]
```

## All methods at a glance

A method is called with a dot after the array: `xs.push(1)`. `xs.length` is a property: it is
read without `()`. "Changes the array" means the array
itself is different afterwards (and every name for it sees that). The others leave it alone.

| Method | Gives back | Changes the array? |
|---|---|---|
| [`length`](#xslength) (a property) | the number of items, `integer` | no |
| [`isEmpty()`](#xsisempty) | whether there are no items, `boolean` | no |
| [`push(value)`](#xspushvalue) | nothing | yes: adds at the end |
| [`pop()`](#xspop) | the last item | yes: removes it |
| [`insert(index, value)`](#xsinsertindex-value) | nothing | yes: adds at a position |
| [`remove(index)`](#xsremoveindex) | the removed item | yes: removes it |
| [`clear()`](#xsclear) | nothing | yes: removes everything |
| [`reserve(capacity)`](#xsreservecapacity) | nothing | no: makes room for pushing |
| [`first()`](#xsfirst-and-xslast) / [`last()`](#xsfirst-and-xslast) | an item, or `null` | no |
| [`at(index)`](#xsatindex) | an item, counting from the end when negative | no |
| [`includes(value)`](#xsincludesvalue) | `boolean` | no |
| [`indexOf(value)`](#xsindexofvalue) | a position, or `-1` | no |
| [`copy()`](#xscopy) | a new array | no |
| [`slice(start, end?)`](#xsslicestart-end) | a new array | no |
| [`concat(other)`](#xsconcatother) | a new array | no |
| [`sort()`, `sort(compare)`](#xssort-and-xssortcompare) | nothing | yes: puts in order |
| [`reverse()`](#xsreverse) | nothing | yes: turns around |
| [`sum()`](#xssum) | the total | no |
| [`min()`](#xsmin-and-xsmax) / [`max()`](#xsmin-and-xsmax) | the smallest / largest item | no |
| [`join(separator)`](#xsjoinseparator) | a `string` | no |
| [`map(f)`](#xsmapf) | a new array | no |
| [`filter(f)`](#xsfilterf) | a new array | no |
| [`forEach(f)`](#xsforeachf) | nothing | no (unless `f` changes it) |
| [`find(f)`](#xsfindf) | an item, or `null` | no |
| [`findIndex(f)`](#xsfindindexf) | a position, or `-1` | no |
| [`some(f)`](#xssomef) / [`every(f)`](#xseveryf) | `boolean` | no |
| [`count(f)`](#xscountf) | `integer` | no |
| [`reduce(f, initial)`](#xsreducef-initial) | one combined value | no |

In the forms below, `xs` is an array of type `T[]`: `T` stands for its item type.

<a id="size"></a>

## Size

### `xs.length`

`xs.length: integer`: the number of items. `0` for an empty array. It is a property, not a
method: it is read without `()` and it cannot be assigned (`xs.length = 0` is error E0321; use
[`clear()`](#xsclear)).

```aevium
print([4, 5, 6].length, ["x"].length)
const none: string[] = []
print(none.length)
```

```text
3 1
0
```

It is a property, so it takes no parentheses: `xs.length()` is an error, and so are `xs.len()`
and `xs.size` (see [common mistakes](#common-mistakes)).

### `xs.isEmpty()`

`xs.isEmpty(): boolean`: `true` when the array has no items; the same as `xs.length == 0`.

```aevium
const tasks: string[] = []
print(tasks.isEmpty())
tasks.push("write docs")
print(tasks.isEmpty())
```

```text
true
false
```

<a id="adding-and-removing"></a>

## Adding and removing

### `xs.push(value)`

`xs.push(value: T)`: adds `value` at the end. Changes the array; gives back nothing. Takes exactly
one value: to add several, call it several times, or use [`concat`](#xsconcatother) to make a new
array.

```aevium
const list = ["milk"]
list.push("eggs")
list.push("bread")
print(list, list.length)
```

```text
["milk", "eggs", "bread"] 3
```

### `xs.pop()`

`xs.pop(): T`: removes the last item and gives it back. Changes the array.

On an empty array it stops the program with `panic: cannot pop from an empty array`. Check
`isEmpty()` first, or use [`last()`](#xsfirst-and-xslast), which gives `null` instead.

```aevium
const stack = [1, 2, 3]
const top = stack.pop()
print(top, stack)
```

```text
3 [1, 2]
```

### `xs.insert(index, value)`

`xs.insert(index: integer, value: T)`: puts `value` at position `index`; the items from there on
move one place along. `index` can be anything from `0` (the front) to `xs.length` (the end, the
same as `push`). Any other index stops the program with `index out of bounds`. Changes the array;
gives back nothing.

```aevium
const xs = [10, 20, 30]
xs.insert(0, 5)
xs.insert(2, 15)
xs.insert(xs.length, 35)
print(xs)
```

```text
[5, 10, 15, 20, 30, 35]
```

### `xs.remove(index)`

`xs.remove(index: integer): T`: takes out the item at position `index` and gives it back; the
items after it move one place forward. An index outside `0` to `xs.length - 1` stops the program
with `index out of bounds`. Changes the array.

`remove` takes a *position*, not a value. To remove a value, find its position first:

```aevium
const names = ["Ada", "Bob", "Cy"]
const gone = names.remove(0)
print(gone, names)

const i = names.indexOf("Cy")
if (i != -1) {
    names.remove(i)
}
print(names)
```

```text
Ada ["Bob", "Cy"]
["Bob"]
```

To remove every item that matches a test, make a new array with [`filter`](#xsfilterf):
`xs = xs.filter(x => x != 0)` (with `let xs`).

### `xs.clear()`

`xs.clear()`: removes every item. Changes the array (every name for it now sees an empty array);
gives back nothing.

```aevium
const xs = [1, 2, 3]
const same = xs
xs.clear()
print(xs, same, xs.length)
```

```text
[] [] 0
```

### `xs.reserve(capacity)`

`xs.reserve(capacity: integer)`: makes room for at least `capacity` items in all, so that
`push`ing up to there never has to move the items to a bigger block of memory. Use it before
filling a large array whose size you know; it changes nothing you can see (not the length, not
the items). A negative capacity stops the program. On the native target this saves the copies a
growing array makes (with an array of `value class` objects, each copy moves every value); the
JS targets grow arrays their own way and only check the number.

```aevium
const squares: integer[] = []
squares.reserve(1000)
for (const i of 0..1000) {
    squares.push(i * i)
}
print(squares.length, squares[999])
```

```text
1000 998001
```

<a id="looking-at-items"></a>

## Looking at items

### `xs.first()` and `xs.last()`

`xs.first(): T || null` and `xs.last(): T || null`: the first or last item, or `null` when the array
is empty. They never stop the program. Because the result may be `null`, its type is `T || null`;
use `??` to supply a value for the empty case (see [null](null.md)).

```aevium
const xs = [7, 8, 9]
const none: integer[] = []
print(xs.first(), xs.last(), none.first(), none.last())
print((none.first() ?? 0) + 1)
```

```text
7 9 null null
1
```

`xs[0]` also reads the first item, but stops the program when the array is empty.

### `xs.at(index)`

`xs.at(index: integer): T`: the item at `index`, like `xs[index]`, except that a negative index
counts from the end: `xs.at(-1)` is the last item, `xs.at(-2)` the one before it. An index that
is still outside the array stops the program, with the same message as `xs[index]`.

```aevium
const xs = [7, 8, 9]
print(xs.at(0), xs.at(-1), xs.at(-3))
```

```text
7 9 7
```

### `xs.includes(value)`

`xs.includes(value: T): boolean`: whether some item is equal to `value`. Equal means `==`, so:

- numbers, strings and booleans are compared by value (`"a" == "a"`);
- arrays are compared by their items (`[[1], [2]].includes([1])` is `true`), and so are
  `value class` objects by their fields; an object of a plain `class` is compared by identity
  (unless the class has `operator ==`): `includes` finds *that very* object, not another one
  with the same fields;
- `null` is equal to `null`, so `includes(null)` and `indexOf(null)` find a `null` item;
- a function is equal only to itself: `fs.indexOf(f)` finds that very function value;
- on an `any[]` the same rule holds: `xs.indexOf([1, 2])` finds an item holding `[1, 2]`, and
  tuples, maps, sets and enum values are found by their contents too.

```aevium
class Point {
    declare {
        x: integer
        y: integer
    }
}
const p = Point { x: 1, y: 2 }
const points = [p]
print([1, 2, 3].includes(2), ["a", "b"].includes("c"))
print(points.includes(p), points.includes(Point { x: 1, y: 2 }))
```

```text
true false
true false
```

The value must have the item type: `[1, 2].includes("2")` is error E0301.

### `xs.indexOf(value)`

`xs.indexOf(value: T): integer`: the position of the first item equal to `value`, or `-1` when
there is none. Equality works as for [`includes`](#xsincludesvalue).

```aevium
const xs = [5, 7, 5]
print(xs.indexOf(5), xs.indexOf(7), xs.indexOf(9))
```

```text
0 1 -1
```

To find the position of the first item that passes a test, use [`findIndex`](#xsfindindexf).

<a id="copies-and-parts"></a>

## Copies and parts

### `xs.copy()`

`xs.copy(): T[]`: a new array with the same items. Changing the copy does not change the
original. The copy is *shallow*: when the items are themselves arrays or objects, both arrays
share those items.

```aevium
const xs = [3, 1, 2]
const sorted = xs.copy()
sorted.sort()
print(xs, sorted)

const rows = [[1], [2]]
const rows2 = rows.copy()
rows2[0].push(99)      // the inner arrays are shared
rows2.push([3])        // the outer arrays are not
print(rows, rows2)
```

```text
[3, 1, 2] [1, 2, 3]
[[1, 99], [2]] [[1, 99], [2], [3]]
```

### `xs.slice(start, end?)`

`xs.slice(start: integer, end?: integer): T[]`: a new array with the items from position `start`
up to, **but not including**, position `end`. Without `end`, up to the end of the array. The
original is not changed.

- A negative position counts from the end: `-1` is the last item, `-2` the one before.
- Positions past either end are moved to the end: `slice` never stops the program.
- When `start` is at or after `end`, the result is empty.

```aevium
const xs = [10, 20, 30, 40, 50]
print(xs.slice(1, 3))     // positions 1 and 2
print(xs.slice(3))        // from position 3 on
print(xs.slice(-2))       // the last two
print(xs.slice(1, -1))    // all but the first and last
print(xs.slice(2, 100))   // past the end: up to the end
print(xs.slice(-10))      // before the start: from the start
print(xs.slice(3, 1), xs.slice(10))
```

```text
[20, 30]
[40, 50]
[40, 50]
[20, 30, 40]
[30, 40, 50]
[10, 20, 30, 40, 50]
[] []
```

Strings have a [`slice`](strings.md) that works the same way, on characters.

### `xs.concat(other)`

`xs.concat(other: T[]): T[]`: a new array with the items of `xs` followed by the items of
`other`. Neither array is changed. Both must have the same item type. (`xs + other` is an error:
`+` does not join arrays.)

```aevium
const a = [1, 2]
const b = [3]
const both = a.concat(b)
print(both, a, b)
```

```text
[1, 2, 3] [1, 2] [3]
```

<a id="order"></a>

## Order

### `xs.sort()` and `xs.sort(compare)`

`xs.sort()` puts the items in increasing order. It **changes the array and gives back nothing**,
so `print(xs.sort())` and `const s = xs.sort()` are errors: sort first, then use `xs`. To keep the
original order as well, sort a [`copy()`](#xscopy).

Without a `compare` function, `sort()` works on arrays of `integer`, `number` and `string`:

- numbers go from smallest to largest;
- strings go by the numeric code of each character (Unicode order), character by character.
  That means all capital letters (`A`-`Z`) come before all small ones (`a`-`z`), letters with
  accents (`é`, `ä`) come after `z`, and digits compare as text (`"10"` before `"9"`). It is not
  dictionary order; for that, sort with a `compare` function, for example on `toLowerCase()`.

```aevium
const nums = [10, 9, -1, 100]
nums.sort()
print(nums)
const words = ["b", "B", "a", "é", "Z", "10", "9"]
words.sort()
print(words)
```

```text
[-1, 9, 10, 100]
["10", "9", "B", "Z", "a", "b", "é"]
```

`xs.sort(compare: (a: T, b: T) => number)` sorts by your own rule. `compare` gets two items and
returns a negative number when `a` should come first, a positive number when `b` should come
first, and `0` when their order does not matter. It may return an `integer` or a `number`. With a
`compare` function, any item type can be sorted.

The sort is **stable**: items that compare as equal keep the order they had.

```aevium
class Person {
    declare {
        name: string
        age: integer
    }
}
const people = [
    Person { name: "Ada", age: 36 },
    Person { name: "Bob", age: 25 },
    Person { name: "Cy", age: 36 },
    Person { name: "Di", age: 25 },
]
people.sort((a, b) => a.age - b.age)           // youngest first; equal ages keep their order
print(people.map(p => p.name))

const nums = [3, 1, 2]
nums.sort((a, b) => b - a)                      // largest first
print(nums)

const words = ["banana", "Apple", "cherry"]
words.sort((a, b) => if (a.toLowerCase() < b.toLowerCase()) { -1 } else { 1 })   // ignoring capitals
print(words)
```

```text
["Bob", "Di", "Ada", "Cy"]
[3, 2, 1]
["Apple", "banana", "cherry"]
```

`sort()` without a function on other item types is error E0318 (`cannot sort an array of
`boolean``); a `compare` that returns a `boolean` (`(a, b) => a < b`) is error E0301 (`sort` needs a
function returning `number`).

### `xs.reverse()`

`xs.reverse()`: turns the order around, in place. Changes the array; gives back nothing. For a
reversed copy: `const r = xs.copy()`, then `r.reverse()`.

```aevium
const xs = [1, 2, 3]
xs.reverse()
print(xs)
```

```text
[3, 2, 1]
```

<a id="numbers"></a>

## Numbers

### `xs.sum()`

`xs.sum()`: all items added up. `0` (or `0.0`) for an empty array. Works on arrays of numbers:

| Items | Result type |
|---|---|
| `integer` | `integer` |
| `number` | `number` |
| `i8` `i16` `i32` `u8` `u16` `u32` | `integer`, so adding up bytes does not wrap around at 255 |
| `f32` | `number` |
| `u64` | not allowed (error E0318: add them up in a loop) |

```aevium
const prices = [4, 12, 7]
const bytes: u8[] = [200, 100]
const empty: number[] = []
print(prices.sum(), [0.5, 0.25].sum(), bytes.sum(), empty.sum())
```

```text
23 0.75 300 0.0
```

An `integer` total that does not fit in 64 bits wraps around (see [numbers](numbers.md)); on the
JS and wasm targets it loses precision instead.

A sum of `number`s or `f32`s keeps what each addition rounds away and adds it at the end, as if it were worked
out with twice the digits: ten times `0.1` is `1.0`, where a loop with `+=` gives
`0.9999999999999999`. It takes about twice as long as that loop.

```aevium
const tenths = [0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1]
let loop = 0.0
for (const x of tenths) { loop += x }
print(tenths.sum(), loop, [1e16, 1.0, 1.0].sum())
```

```text
1.0 0.9999999999999999 10000000000000002.0
```

### `xs.min()` and `xs.max()`

`xs.min(): T` and `xs.max(): T`: the smallest and the largest item. They work on arrays of
`integer`, `number` and `string` (strings compare as in [`sort`](#xssort-and-xssortcompare)). On
an empty array they stop the program: `panic: cannot take the min of an empty array`.

Other item types (including `u8` and the other sized numbers) are error E0318; use
[`reduce`](#xsreducef-initial), as the error's help says. `Math.min(a, b)` and `Math.max(a, b)`
compare two values instead ([Math](internal-math.md)).

```aevium
print([3, 9, 1].min(), [3, 9, 1].max(), [2.5, -1.0].min(), ["pear", "fig"].max())
const bytes: u8[] = [7, 200, 3]
print(bytes.reduce((best, b) => if (b > best) { b } else { best }, bytes[0]))
```

```text
1 9 -1.0 pear
200
```

<a id="text"></a>

## Text

### `xs.join(separator)`

`xs.join(separator: string): string`: the items as text, one after another, with `separator`
between each two. An empty array gives `""`; one item gives just that item. Items that are not
strings are turned into text the way `print` shows them, except that strings are not quoted.
`join` is the opposite of the string method [`split`](strings.md).

```aevium
print(["a", "b", "c"].join(", "))
print([1, 2, 3].join(""), [1.5, 2.0].join(" ; "), [true, false].join("/"))
const none: string[] = []
print(`[${none.join(",")}]`, ["alone"].join(","))
```

```text
a, b, c
123 1.5 ; 2.0 true/false
[] alone
```

<a id="with-a-function"></a>

## With a function

These methods take a function and call it for the items. Usually the function is written right
there as a *lambda*: `x => x * 2` means "given `x`, give back `x * 2`" (see
[functions](functions.md)). The type of `x` is worked out from the array, so it need not be
written. The function gets the item only, not its position (`(x, i) => ...` is an error); when
you need positions, loop over `0..xs.length`.

None of these change the array themselves, and all go through the items in order, from first to
last.

### `xs.map(f)`

`xs.map(f: (T) => U): U[]`: a new array with `f` applied to each item. The new items can have a
different type than the old ones. The new array has the same length.

```aevium
const prices = [4, 12, 7]
print(prices.map(p => p * 2))
print(prices.map(p => `$${p}`))
print(["fig", "kiwi"].map(w => w.length))
```

```text
[8, 24, 14]
["$4", "$12", "$7"]
[3, 4]
```

### `xs.filter(f)`

`xs.filter(f: (T) => boolean): T[]`: a new array with only the items for which `f` gives `true`,
in their original order. May be empty.

```aevium
const xs = [5, 12, 8, 1]
print(xs.filter(x => x > 6), xs.filter(x => x > 100), xs)
```

```text
[12, 8] [] [5, 12, 8, 1]
```

`map` and `filter` give back arrays, so calls can be chained, each working on the result of the
one before:

```aevium
const words = "the quick brown fox jumps".split(" ")
print(words.filter(w => w.length > 4).map(w => w.toUpperCase()))
```

```text
["QUICK", "BROWN", "JUMPS"]
```

### `xs.forEach(f)`

`xs.forEach(f: (T) => void)`: calls `f` once for each item, in order. Gives back nothing. It does
the same as a `for ... of` loop; the loop is usually clearer and also allows `break`.

```aevium
["a", "b"].forEach(s => print(s.toUpperCase()))
```

```text
A
B
```

### `xs.find(f)`

`xs.find(f: (T) => boolean): T || null`: the first item for which `f` gives `true`, or `null`
when there is none. It stops calling `f` as soon as it finds one.

```aevium
const names = ["Ada", "Grace", "Alan"]
print(names.find(n => n.startsWith("A")))
print(names.find(n => n.startsWith("Z")))
print(names.find(n => n.startsWith("Z")) ?? "nobody")
```

```text
Ada
null
nobody
```

### `xs.findIndex(f)`

`xs.findIndex(f: (T) => boolean): integer`: the position of the first item for which `f` gives
`true`, or `-1` when there is none.

```aevium
const temps = [12, 18, 25, 30]
print(temps.findIndex(t => t > 20), temps.findIndex(t => t > 40))
```

```text
2 -1
```

### `xs.some(f)`

`xs.some(f: (T) => boolean): boolean`: `true` when `f` gives `true` for at least one item. For
an empty array, `false`. Stops at the first `true`.

### `xs.every(f)`

`xs.every(f: (T) => boolean): boolean`: `true` when `f` gives `true` for every item. For an empty
array, `true` (there is no item that fails). Stops at the first `false`.

```aevium
const xs = [2, 4, 7]
const none: integer[] = []
print(xs.some(x => x > 5), xs.every(x => x % 2 == 0))
print(none.some(x => x > 0), none.every(x => x > 0))
```

```text
true false
false true
```

### `xs.count(f)`

`xs.count(f: (T) => boolean): integer`: how many items `f` gives `true` for. `0` for an empty
array. (To count all items, use `length`.)

```aevium
print([3, 8, 10, 1].count(x => x > 5))
```

```text
2
```

### `xs.reduce(f, initial)`

`xs.reduce(f: (acc: A, item: T) => A, initial: A): A`: combines all items into one value. It
starts with `initial`, then for each item calls `f(result so far, item)`, and the result of the
last call is the answer. For an empty array the answer is `initial`. The type of `initial`
decides the type of the result, which need not be the item type.

```aevium
const xs = [1, 2, 3, 4]
print(xs.reduce((total, x) => total + x, 0))
print(xs.reduce((product, x) => product * x, 1))
print(xs.reduce((text, x) => text + string(x), ">"))
const none: integer[] = []
print(none.reduce((total, x) => total + x, 100))
```

```text
10
24
>1234
100
```

## Where JavaScript gives `undefined`, Aevium stops

Coming from JavaScript: asking an array for something that is not there never gives `undefined`
(Aevium has no `undefined`). These stop the program, on every target, with the message shown:

| Call | On an empty array, or past the end | JavaScript |
|---|---|---|
| `xs[9]`, `xs.at(9)` | `index out of bounds: the length is 3 but the index is 9` | `undefined` |
| `xs.pop()` | `cannot pop from an empty array` | `undefined` |
| `xs.min()` | `cannot take the min of an empty array` | `Math.min(...[])` is `Infinity` |
| `xs.max()` | `cannot take the max of an empty array` | `Math.max(...[])` is `-Infinity` |

These do not stop: `first()` and `last()` give `null`, `find` gives `null`, `findIndex` gives
`-1`, `sum()` gives `0` and `reduce` gives its `initial`. Check `isEmpty()` or `length` first, or
catch the error with `try`.

A sorted copy is not a method either: there is no `xs.sorted()` (error E0310). Copy and sort
(`const s = xs.copy()`, then `s.sort()`), or call
`collections.sorted(xs, (a, b) => a - b)` from [internal.collections](internal-collections.md).

```aevium
import * as collections from internal.collections

const xs = [3, 1, 2]
const none: integer[] = []
try {
    print(none.min())
} catch (e) {
    print(e.message)
}
try {
    print(none.pop())
} catch (e) {
    print(e.message)
}
try {
    print(xs.at(9))
} catch (e) {
    print(e.message)
}
print(none.first(), none.last(), none.sum())
print(collections.sorted(xs, (a, b) => a - b), xs)
```

```text
cannot take the min of an empty array
cannot pop from an empty array
index out of bounds: the length is 3 but the index is 9
null null 0
[1, 2, 3] [3, 1, 2]
```

## What arrays cannot do yet

Aevium has no ... yet (you write it yourself with a loop or with the methods above):

- **negative indexes** (`xs[-1]`): use `xs.at(-1)`;
- **a sorted or reversed copy, `flatMap`, `flatten`, `zip`, `enumerate`, `unique`, `groupBy`,
  `chunk`, `take`, `skip` as methods**: the library module
  [internal.collections](internal-collections.md) has them as functions (`collections.sorted(xs, compare)`,
  ...), or write a loop;
- **a deep copy** (copying the inner arrays too).

## Differences between targets

An `integer` `sum()` larger than 2^53 (9007199254740992) is rounded on the JS and wasm targets and does not
wrap around there; everywhere else it is exact ([targets](targets.md#known-differences-between-targets)).
Everything else on this page is the same on every target.

On every target, `print(xs, xs.pop())`, where a later argument changes an array shown by an earlier one, prints
the array as it is *after* the change: all arguments are evaluated first, then printed. (In a `${...}` string
each part is turned into text in order, so there it shows the array before the change.)

## Common mistakes

**Calling the length.**

```aevium fails
const xs = [1, 2, 3]
print(xs.length())
```

```text
error[E0317]: `length` is a property, not a method: write `xs.length`
  --> main.av:2:10
   |
 2 | print(xs.length())
   |          ^^^^^^ remove the `()` after it
   |
   = note: the length is read like a field (as in TypeScript); it cannot be called or assigned
```

**Using the result of `sort`.** `sort` and `reverse` change the array and give back nothing.

```aevium fails
const xs = [3, 1, 2]
const s = xs.sort()
```

```text
error[E0302]: `s` would hold no value
  --> main.av:2:11
   |
 2 | const s = xs.sort()
   |           ^^^^^^^^^ this expression returns `void`
   |
   = note: a function without a return type (`: integer` after the parameters) returns nothing
```

**Pushing several values at once.**

```aevium fails
const xs = [1, 2, 3]
xs.push(4, 5)
```

```text
error[E0315]: `[integer].push` takes 1 argument but 2 were supplied
  --> main.av:2:12
   |
 2 | xs.push(4, 5)
   |            ^ unexpected argument
```

**Asking for the position in `map`.**

```aevium fails
const xs = [1, 2, 3]
print(xs.map((x, i) => x * i))
```

```text
error[E0301]: `map` needs a function taking one `integer`
  --> main.av:2:18
   |
 2 | print(xs.map((x, i) => x * i))
   |                  ^ the index is not passed
   |
   = help: for the index too, go over `enumerate(xs)` (from internal.collections): `for (const (i, x) of enumerate(xs))` or `enumerate(xs).map((pair) => ...)`, where `pair.0` is the index and `pair.1` the element
```

A `(0..xs.length)` loop works too.

**A `compare` function that answers yes or no.** `sort` wants a number (negative, zero or
positive), not a `boolean`.

```aevium fails
const xs = [1, 2, 3]
xs.sort((a, b) => a < b)
```

```text
error[E0301]: `sort` needs a function returning `number`
  --> main.av:2:9
   |
 2 | xs.sort((a, b) => a < b)
   |         ^^^^^^^^^^^^^^^ this returns `boolean`
```

Write `xs.sort((a, b) => a - b)`.

**`max` on bytes.**

```aevium fails
const bytes: u8[] = [7, 200, 3]
print(bytes.max())
```

```text
error[E0318]: cannot take the max of an array of `u8`
  --> main.av:2:7
   |
 2 | print(bytes.max())
   |       ^^^^^^^^^^^
   |
   = note: `max()` works on arrays of integer, number or string
   = help: for other types, use `reduce`: `xs.reduce((best, x) => ..., xs[0])`
```

See also: [strings](strings.md) (which share `length`, `slice`, `includes`, `indexOf`),
[maps](maps.md), [sets](sets.md), [tuples](tuples.md), [ranges](ranges.md).
