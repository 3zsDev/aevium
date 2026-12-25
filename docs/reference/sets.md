# Sets

> **In short.** A set is a group of values without repeats and without positions. Its type is
> `Set<T>`. Make one empty with `new Set()` and a type annotation, or from an array with
> `new Set(array)`, which drops the repeats. `add`, `has`, `delete` and `values` do the rest.
> Items must be `integer`, `string` or `boolean`, and keep the order they were first added in.

**On this page**

- [Making a set](#making-a-set)
- [Going through a set](#going-through-a-set)
- [All methods at a glance](#all-methods-at-a-glance)
- [`s.size`](#ssize), [`s.isEmpty()`](#sisempty), [`s.add(value)`](#saddvalue),
  [`s.has(value)`](#shasvalue), [`s.delete(value)`](#sdeletevalue), [`s.values()`](#svalues),
  [`s.clear()`](#sclear)
- [Union, intersection, difference](#union-intersection-difference)
- [What sets cannot do yet](#what-sets-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Making a set

```aevium
const visited: Set<string> = new Set()
visited.add("Paris")
visited.add("Rome")
visited.add("Paris")             // already there: nothing changes
print(visited, visited.size)

const unique = new Set([3, 1, 3, 2, 1])
print(unique)
```

```text
Set { "Paris", "Rome" } 2
Set { 3, 1, 2 }
```

- `new Set()` needs its type known (written on the variable, or from a parameter); otherwise
  error E0371.
- `new Set(array)` takes the items of an array, keeping the first of any repeats, in order. Its
  type comes from the array.
- Items must be `integer`, `string` or `boolean` (error E0370 otherwise), and are compared by
  value. A `Set<any>` is also allowed: it takes numbers, strings and booleans held as
  [`any`](types.md#any-a-value-of-any-type).
- Sets are shared, not copied, like arrays and maps. `==` compares the items: two sets are equal
  when they hold the same items, whatever their order (`new Set([1, 2]) == new Set([2, 1])` is
  `true`).
- `print` shows `Set { item, ... }`; an empty set is `Set {}`.

## Going through a set

A set cannot be looped over directly; loop over `values()`, which gives the items in the order
they were first added.

```aevium
const tags = new Set(["red", "blue", "red", "green"])
for (const t of tags.values()) {
    print(t)
}
```

```text
red
blue
green
```

## All methods at a glance

| Method | Gives back | Changes the set? |
|---|---|---|
| [`size`](#ssize) (a property) | number of items | no |
| [`isEmpty()`](#sisempty) | `boolean` | no |
| [`add(value)`](#saddvalue) | nothing | yes, if not there yet |
| [`has(value)`](#shasvalue) | `boolean` | no |
| [`delete(value)`](#sdeletevalue) | whether it was there | yes |
| [`values()`](#svalues) | the items, as a new array | no |
| [`clear()`](#sclear) | nothing | yes |

In the forms below, `s` is a `Set<T>`.

### `s.size`

`s.size: integer`: the number of items. Repeats were never stored, so `new Set([1, 1]).size` is
`1`. It is a property: it is read without `()` and cannot be assigned (`s.size()` is error
E0317, `s.size = 0` is E0321; use [`clear()`](#sclear)).

### `s.isEmpty()`

`s.isEmpty(): boolean`: `true` when there are no items.

### `s.add(value)`

`s.add(value: T)`: puts `value` in the set. If it is already there, nothing changes (it also
keeps its place in the order). Gives back nothing; to know whether it was new, ask `has` first.

### `s.has(value)`

`s.has(value: T): boolean`: whether `value` is in the set. This is what sets are for: it is fast
however large the set is, unlike `includes` on an array, which looks at every item.

### `s.delete(value)`

`s.delete(value: T): boolean`: removes `value`; gives back `true` if it was there, `false` if not.

```aevium
const s = new Set([1, 2, 3])
print(s.has(2), s.delete(2), s.delete(2), s.has(2))
s.add(1)
s.add(7)
print(s.values(), s.size)
```

```text
true true false false
[1, 3, 7] 3
```

### `s.values()`

`s.values(): T[]`: a new array of the items, in the order they were first added. Use it to loop,
to sort, or to use array methods.

```aevium
const s = new Set(["pear", "fig", "pear", "apple"])
const items = s.values()
items.sort()
print(items, s.values().map(w => w.length))
```

```text
["apple", "fig", "pear"] [4, 3, 5]
```

### `s.clear()`

`s.clear()`: removes every item. Gives back nothing.

```aevium
const s = new Set([true, false])
s.clear()
print(s, s.isEmpty())
```

```text
Set {} true
```

## Union, intersection, difference

Sets have no methods for these yet; they are a few lines with `values()`, `has` and `filter`:

```aevium
const a = new Set([1, 2, 3])
const b = new Set([2, 3, 4])

const union = new Set(a.values().concat(b.values()))
const both = new Set(a.values().filter(x => b.has(x)))
const onlyA = new Set(a.values().filter(x => !b.has(x)))
print(union, both, onlyA)

function hasDuplicates(xs: string[]): boolean => new Set(xs).size < xs.length
print(hasDuplicates(["a", "b", "a"]), hasDuplicates(["a", "b"]))
```

```text
Set { 1, 2, 3, 4 } Set { 2, 3 } Set { 1 }
true false
```

## What sets cannot do yet

Aevium has no ... yet: items of other types (`number`, objects, tuples); `union`,
`intersection`, `difference` and subset tests as methods; looping over a set directly; `copy()`
(use `new Set(s.values())`); sorted sets.

## Common mistakes

**An item type that is not allowed.**

```aevium fails
class Point { declare { x: integer, y: integer } }
const seen: Set<Point> = new Set()
```

```text
error[E0370]: `Point` cannot be used as a `Set` element
  --> main.av:2:17
   |
 2 | const seen: Set<Point> = new Set()
   |                 ^^^^^ must be integer, string or boolean
   |
   = note: keys are compared by value, which works the same everywhere only for integer, string and boolean
   = help: build a string key from the fields, e.g. `${p.x},${p.y}`
```

**An empty set without a type.**

```aevium fails
const seen = new Set()
```

```text
error[E0371]: cannot tell what `new Set()` will hold
  --> main.av:1:14
   |
 1 | const seen = new Set()
   |              ^^^^^^^^^ type unknown
   |
   = help: add a type annotation: `const seen: Set<string> = new Set()`
```

See also: [maps](maps.md), [arrays](arrays.md).
