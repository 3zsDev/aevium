# internal.collections

> **In short.** More containers than arrays, maps and sets: `Stack` (last in, first out),
> `Queue` (first in, first out), `Deque` (both ends), `Heap` (always gives the smallest, or by
> your own order) and `Counter` (how often each string occurs). And functions that arrays lack as
> methods: `zip`, `enumerate`, `flatMap`, `flatten`, `unique`, `groupBy`, `chunk`, `window`,
> `take`, `skip`, `sorted`, `reversed`, `repeatValue`, `rangeList`, `binarySearch`,
> `lowerBound`. Written in Aevium; works on every target.

```aevium
import * as collections from internal.collections

print(collections.zip([1, 2, 3], ["a", "b"]), collections.sorted([3, 1, 2], (a, b) => a - b))
```

```text
[(1, "a"), (2, "b")] [1, 2, 3]
```

**On this page**

- [Containers](#containers): [`Stack`](#stack), [`Queue`](#queue), [`Deque`](#deque), [`Heap`](#heap), [`Counter`](#counter)
- [Functions on arrays](#functions-on-arrays): [`zip`](#collectionszipa-b) · [`enumerate`](#collectionsenumeratexs) · [`flatMap`](#collectionsflatmapxs-f) · [`flatten`](#collectionsflattenxss) · [`unique`](#collectionsuniquexs) · [`groupBy`](#collectionsgroupbyxs-key) · [`chunk`](#collectionschunkxs-size) · [`window`](#collectionswindowxs-size) · [`take`](#collectionstakexs-n-and-collectionsskipxs-n) · [`skip`](#collectionstakexs-n-and-collectionsskipxs-n) · [`sorted`](#collectionssortedxs-compare) · [`reversed`](#collectionsreversedxs) · [`repeatValue`](#collectionsrepeatvaluex-n) · [`rangeList`](#collectionsrangeliststart-end-step) · [`binarySearch`](#collectionsbinarysearchxs-target-compare) · [`lowerBound`](#collectionslowerboundxs-target-compare)
- [Things to know](#things-to-know)

## Containers

The classes are generic: say what they hold where you make them, `const q: Queue<string> = new
Queue()` (or import the class names: `import { Queue } from internal.collections`). Taking from an
empty container gives `null` (`pop()`, `peek()`), so `?? fallback` works. Like all objects, they
are shared, not copied.

### `Stack`

Last in, first out: the value pushed last is taken first (like a stack of plates).

| Method | Does |
|---|---|
| `push(x: T)` | puts `x` on top |
| `pop(): T \|\| null` | takes the top value away and gives it back, or `null` when empty |
| `peek(): T \|\| null` | the top value without taking it, or `null` |
| `length: integer`, `isEmpty(): boolean` | how many values (a property, no `()`); whether there are none |
| `clear()` | removes everything |
| `toArray(): T[]` | a copy of the values, bottom first |

### `Queue`

First in, first out: values come out in the order they went in (like a line at a counter). The
same methods as `Stack` (`push`, `pop`, `peek`, `length`, `isEmpty`, `clear`, `toArray`), but
`pop` and `peek` work at the front, the oldest value. `push` and `pop` take constant time on
average.

```aevium
import { Stack, Queue } from internal.collections

const s: Stack<integer> = new Stack()
s.push(1)
s.push(2)
print(s.peek(), s.length)
const top = s.pop()
const next = s.pop()
print(top, next, s.pop(), s.isEmpty())

const q: Queue<string> = new Queue()
q.push("first")
q.push("second")
const oldest = q.pop()
print(oldest, q.toArray(), q.length)
const after = q.pop()
print(after, q.pop() ?? "empty")
```

```text
2 2
2 1 null true
first ["second"] 1
second empty
```

(Each `pop` is on its own line: in native code the arguments of one `print` may be worked out
in a different order, see [operators](operators.md#order-of-evaluation).)

### `Deque`

A double-ended queue: add and take at both ends, in constant time on average.

| Method | Does |
|---|---|
| `pushFront(x)`, `pushBack(x)` | adds at the front / the back |
| `popFront(): T \|\| null`, `popBack(): T \|\| null` | takes from the front / the back, or `null` |
| `peekFront(): T \|\| null`, `peekBack(): T \|\| null` | looks without taking |
| `get(i: integer): T` | the value at position `i` from the front; outside the deque the program stops (`index 5 is outside a deque of 1`) |
| `length`, `isEmpty`, `clear`, `toArray` | as for `Stack` (`toArray` front first) |

### `Heap`

A priority queue: `pop` always gives the value that comes first in your order, whatever order
they were pushed in. Make it with the order as a function `before(a, b)` that is `true` when `a`
should come out before `b`: `new Heap((a: integer, b: integer) => a < b)` gives the smallest
first, `a > b` the largest. `push` and `pop` take time proportional to the logarithm of the size.

| Method | Does |
|---|---|
| `push(x)` | adds a value |
| `pop(): T \|\| null` | takes the first value by the order, or `null` |
| `peek(): T \|\| null` | the first value without taking it |
| `drain(): T[]` | takes all values, in order, leaving the heap empty |
| `length`, `isEmpty` | size; whether empty |

```aevium
import { Deque, Heap } from internal.collections

const d: Deque<integer> = new Deque()
d.pushBack(2)
d.pushFront(1)
d.pushBack(3)
print(d.toArray(), d.get(0), d.popFront(), d.popBack(), d.length)

const h = new Heap((a: integer, b: integer) => a < b)
for (const x of [5, 1, 4, 1]) {
    h.push(x)
}
print(h.peek(), h.pop(), h.length, h.drain(), h.pop())
```

```text
[1, 2, 3] 1 1 3 1
1 1 3 [1, 4, 5] null
```

### `Counter`

Counts how often each string occurs (a `Map<string, integer>` with helpers).

| Method | Does |
|---|---|
| `add(key: string, n: integer = 1)` | adds `n` to the count of `key` |
| `addAll(keys: string[])` | adds 1 for each string |
| `get(key: string): integer` | the count (0 for a key never added) |
| `keys(): string[]` | the keys, in the order first added |
| `size: integer` | how many different keys (a property, no `()`) |
| `total(): integer` | the sum of all counts |
| `mostCommon(n: integer = -1): (string, integer)[]` | the `n` keys with the highest counts, highest first (all with the default) |

```aevium
import { Counter } from internal.collections

const words = new Counter()
words.addAll("the cat and the dog and the bird".split(" "))
words.add("cat", 5)
print(words.get("the"), words.get("fish"), words.size, words.total())
print(words.mostCommon(2))
```

```text
3 0 5 13
[("cat", 6), ("the", 3)]
```

## Functions on arrays

None of these change the array they are given; each gives back a new one. Import the module
(`import * as collections from internal.collections`) or single names.

### `collections.zip(a, b)`

`zip<A, B>(a: A[], b: B[]): (A, B)[]`: pairs of items at the same position, as long as the
shorter array.

### `collections.enumerate(xs)`

`enumerate<T>(xs: T[]): (integer, T)[]`: each item with its position, for loops that need both:
`for (const (i, x) of collections.enumerate(xs))`.

### `collections.flatMap(xs, f)`

`flatMap<T, U>(xs: T[], f: (T) => U[]): U[]`: `f` gives an array for each item; the arrays are
joined into one. Write the result's type on the variable (the compiler cannot work `U` out from
the lambda yet).

### `collections.flatten(xss)`

`flatten<T>(xss: T[][]): T[]`: the arrays of an array joined into one. Write the result's type on
the variable (error E0368 otherwise, a current limitation).

### `collections.unique(xs)`

`unique<T>(xs: T[]): T[]`: the items without repeats, in the order they first appear. It compares
with `==` (so objects by identity) and takes time proportional to the square of the length; for
many strings, `new Set(xs).values()` is faster.

### `collections.groupBy(xs, key)`

`groupBy<T>(xs: T[], key: (T) => string): Map<string, T[]>`: the items grouped by a key, each
group in the original order, the groups in the order their key first appears.

```aevium
import * as collections from internal.collections

print(collections.zip([1, 2, 3], ["a", "b"]), collections.enumerate(["a", "b"]))
const pairs: integer[] = collections.flatMap([1, 2], x => [x, x * 10])
const flat: integer[] = collections.flatten([[1], [2, 3]])
print(pairs, flat, collections.unique([3, 1, 3, 2, 1]))
print(collections.groupBy(["apple", "bean", "avocado"], w => w.slice(0, 1)))
for (const (i, name) of collections.enumerate(["Ada", "Bob"])) {
    print(i, name)
}
```

```text
[(1, "a"), (2, "b")] [(0, "a"), (1, "b")]
[1, 10, 2, 20] [1, 2, 3] [3, 1, 2]
Map { "a" => ["apple", "avocado"], "b" => ["bean"] }
0 Ada
1 Bob
```

### `collections.chunk(xs, size)`

`chunk<T>(xs: T[], size: integer): T[][]`: the items in pieces of `size`; the last piece may be
shorter. A `size` below 1 stops the program (`a chunk size must be at least 1, not 0`).

### `collections.window(xs, size)`

`window<T>(xs: T[], size: integer): T[][]`: every run of `size` neighbouring items, overlapping;
`[]` when the array is shorter than `size`.

### `collections.take(xs, n)` and `collections.skip(xs, n)`

`take<T>(xs: T[], n: integer): T[]`: the first `n` items (all of them if there are fewer; none
for `n` of 0 or less). `skip<T>(xs: T[], n: integer): T[]`: everything after the first `n` items
(`[]` if there are fewer). The same as `xs.slice(0, n)` and `xs.slice(n)` for `n` of 0 or more.

### `collections.sorted(xs, compare)`

`sorted<T>(xs: T[], compare: (T, T) => integer): T[]`: a sorted copy; `compare` works as for
[`xs.sort(compare)`](arrays.md#xssort-and-xssortcompare) (negative when `a` comes first). The
original stays as it was.

### `collections.reversed(xs)`

`reversed<T>(xs: T[]): T[]`: a reversed copy (`xs.reverse()` reverses in place).

### `collections.repeatValue(x, n)`

`repeatValue<T>(x: T, n: integer): T[]`: an array of `n` copies of `x`. For an object, it is the
**same** object `n` times (changing one changes "all").

### `collections.rangeList(start, end, step)`

`rangeList(start: integer, end: integer, step: integer = 1): integer[]`: the whole numbers from
`start` up to, not including, `end`, `step` apart; a negative `step` counts down. A `step` of 0
stops the program (`a range's step cannot be 0`). Unlike a [range](ranges.md), this is an array
value.

```aevium
import * as collections from internal.collections

print(collections.chunk([1, 2, 3], 2), collections.window([1, 2, 3], 2), collections.window([1], 2))
print(collections.take([1, 2], 5), collections.skip([1, 2, 3], 1), collections.take([1, 2], -1))
const xs = [3, 1, 2]
print(collections.sorted(xs, (a, b) => a - b), xs, collections.reversed(xs))
print(collections.repeatValue("x", 3), collections.rangeList(0, 5), collections.rangeList(10, 0, -3))
```

```text
[[1, 2], [3]] [[1, 2], [2, 3]] []
[1, 2] [2, 3] []
[1, 2, 3] [3, 1, 2] [2, 1, 3]
["x", "x", "x"] [0, 1, 2, 3, 4] [10, 7, 4, 1]
```

### `collections.binarySearch(xs, target, compare)`

`binarySearch<T>(xs: T[], target: T, compare: (T, T) => integer): integer`: the position of
`target` in an array **already sorted** by `compare`, or `-1`. Takes time proportional to the
logarithm of the length (much faster than `indexOf` on large arrays). On an unsorted array the
answer is meaningless.

### `collections.lowerBound(xs, target, compare)`

`lowerBound<T>(xs: T[], target: T, compare: (T, T) => integer): integer`: the first position at
which `target` could be inserted into the sorted array and keep it sorted (`xs.length` if it
belongs at the end). `xs.insert(lowerBound(...), target)` keeps an array sorted.

```aevium
import * as collections from internal.collections

const xs = [1, 3, 5, 7]
const byValue = (a: integer, b: integer) => a - b
print(collections.binarySearch(xs, 5, byValue), collections.binarySearch(xs, 4, byValue))
const at = collections.lowerBound(xs, 4, byValue)
xs.insert(at, 4)
print(at, xs)
```

```text
2 -1
2 [1, 3, 4, 5, 7]
```

## Things to know

- The module is written in Aevium (`lib/data/collections.av` in the compiler's source); an error
  inside it shows a stack trace line such as `internal/collections.av:LINE`.
- The classes are ordinary classes: their fields (`items`, ...) can be seen, but use the methods.

See also: [arrays](arrays.md), [maps](maps.md), [sets](sets.md), [generics](generics.md).
