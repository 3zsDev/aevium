# Maps

> **In short.** A map stores pairs: each *key* leads to one *value*, like words and their
> meanings in a dictionary. Its type is `Map<K, V>` (keys of type `K`, values of type `V`). Make
> one with `new Map()` and a type annotation; then `set(key, value)` or `m[key] = value`,
> `get(key)` (which gives `null` when the key is missing) or `m[key]` (which stops the program
> then), `has`, `delete`; `for (const (key, value) of m)` goes through it. Keys must be `integer`, `string` or
> `boolean`. Keys keep the order in which they were first added.

**On this page**

- [Making a map](#making-a-map)
- [Keys and values](#keys-and-values)
- [Reading and writing with `m[key]`](#reading-and-writing-with-mkey)
- [Looping over a map](#looping-over-a-map)
- [Maps are shared, not copied](#maps-are-shared-not-copied)
- [Printing a map](#printing-a-map)
- [All methods at a glance](#all-methods-at-a-glance)
- [`m.size`](#msize), [`m.isEmpty()`](#misempty), [`m.set(key, value)`](#msetkey-value),
  [`m.get(key)`](#mgetkey), [`m.has(key)`](#mhaskey), [`m.delete(key)`](#mdeletekey),
  [`m.keys()`](#mkeys), [`m.values()`](#mvalues), [`m.clear()`](#mclear)
- [Common patterns](#common-patterns)
- [What maps cannot do yet](#what-maps-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Making a map

`new Map()` makes an empty map. It cannot tell what it will hold, so the type must be known:
written on the variable, or given by a parameter or field the map goes into.

```aevium
const phone: Map<string, string> = new Map()
phone.set("Ada", "555-0101")
phone.set("Grace", "555-0199")
print(phone)

function countKeys(m: Map<integer, boolean>): integer => m.size
print(countKeys(new Map()))
```

```text
Map { "Ada" => "555-0101", "Grace" => "555-0199" }
0
```

Starting entries can be written where the map's type is known (language 0.7): as an object literal
with text or whole-number keys, or as pairs given to `new Map`. A name key is its text (`{ ada: 36 }`
has the key `"ada"`). The empty map is `new Map()`, or `{}` where the type says it is a map
(`const m: Map<string, integer> = {}`). Without a type, `const m = new Map()` is error E0371,
and an object literal where no `Map` is expected is E0960.

```aevium
const ages: Map<string, integer> = { "ada": 36, "bob": 25 }
const names: Map<integer, string> = { 1: "one", 2: "two" }
const scores = new Map([["x", 10], ["y", 20]])
function total(m: Map<string, integer>): integer {
    let t = 0
    for (const k of m.keys()) { t += m[k] }
    t
}
print(ages.size, names[2], scores["y"], total({ "p": 1, "q": 2 }))
```

```text
2 two 20 3
```

## Keys and values

- **Keys** must be `integer`, `string` or `boolean` (error E0370 for anything else). Keys are
  compared by value: `"a"` and another `"a"` are the same key. To use an object or a `number` as a
  key, build a string from it: `` `${p.x},${p.y}` ``, `string(x)`. A `Map<any, V>` is also
  allowed: its keys are numbers, strings and booleans held as [`any`](types.md#any-a-value-of-any-type).
- **Values** can be anything: numbers, strings, arrays, objects, other maps, `T || null`.
- **Each key appears once.** `set` with a key that is already there replaces its value.

```aevium
const grid: Map<string, integer[]> = new Map()
grid.set("row1", [1, 2])
grid.set("row2", [])
const nested: Map<integer, Map<string, boolean>> = new Map()
nested.set(1, new Map())
print(grid, nested)
```

```text
Map { "row1" => [1, 2], "row2" => [] } Map { 1 => Map {} }
```

## Reading and writing with `m[key]`

`m[key]` is the value of `key`, and `m[key] = value` sets it (as `m.set(key, value)`);
`m[key] += 1` and the other short forms work too. Reading a key that is not in the map stops the
program, like an array position that does not exist; use [`m.get(key)`](#mgetkey) when the key
may be missing. (In a map whose values can be `null`, `m[key]` gives `null` for a missing key
instead.)

```aevium
const votes: Map<string, integer> = new Map()
votes["yes"] = 3
votes["no"] = 1
votes["yes"] += 1
print(votes["yes"], votes["no"], votes.get("maybe"))
```

```text
4 1 null
```

<a id="going-through-a-map"></a>

## Looping over a map

`for (const (key, value) of m)` goes through the entries, in the order the keys were first added;
each entry is a [tuple](tuples.md) `(key, value)`. TypeScript's spelling
`for (const [key, value] of m)` does the same. `keys()` and `values()` give the keys or the
values alone, as arrays.

```aevium
const stock: Map<string, integer> = new Map()
stock.set("apples", 12)
stock.set("pears", 0)
stock.set("plums", 7)
for (const (fruit, n) of stock) {
    print(`${fruit}: ${n}`)
}
for (const entry of stock) {
    print(entry.0)
}
print(stock.values().sum())
```

```text
apples: 12
pears: 0
plums: 7
apples
pears
plums
19
```

The loop goes through the entries the map had when it started (it works on copies of `keys()` and
`values()`), so changing the map while looping over it is safe.

## Maps are shared, not copied

A variable holds a reference to a map, as for [arrays](arrays.md#arrays-are-shared-not-copied):
`const b = a` gives a second name for the same map, a function can change the map it is given,
and a change through one name shows through the other. `==` compares the entries: two maps are
equal when they have the same keys with equal values, whatever the order the keys were added in
(`{"a": 1, "b": 2} == {"b": 2, "a": 1}` is `true`; values that are arrays are compared by their
items). There is no `copy()`; copy with `{ ...m }` (see [spread](#common-patterns)) or by looping
over the keys.

When a value is an array or object, `get` gives that very array or object, so changing it changes
what is in the map:

```aevium
const groups: Map<string, string[]> = new Map()
groups.set("a", ["apple"])
const list = groups.get("a") ?? []
list.push("avocado")
print(groups)
```

```text
Map { "a" => ["apple", "avocado"] }
```

## Printing a map

`print(m)` shows `Map { key => value, ... }` in key order, with strings quoted; an empty map is
`Map {}`. `string(m)` and `${m}` give the same text.

## All methods at a glance

| Method | Gives back | Changes the map? |
|---|---|---|
| [`size`](#msize) (a property) | number of entries | no |
| [`isEmpty()`](#misempty) | `boolean` | no |
| [`set(key, value)`](#msetkey-value) | nothing | yes |
| [`get(key)`](#mgetkey) | the value, or `null` | no |
| [`has(key)`](#mhaskey) | `boolean` | no |
| [`delete(key)`](#mdeletekey) | whether the key was there | yes |
| [`keys()`](#mkeys) | the keys, as a new array | no |
| [`values()`](#mvalues) | the values, as a new array | no |
| [`clear()`](#mclear) | nothing | yes |

In the forms below, `m` is a `Map<K, V>`.

### `m.size`

`m.size: integer`: the number of entries (keys). `0` for an empty map. It is a property: it is
read without `()` and cannot be assigned (`m.size()` is error E0317, `m.size = 0` is E0321; use
[`clear()`](#mclear)).

### `m.isEmpty()`

`m.isEmpty(): boolean`: `true` when the map has no entries.

### `m.set(key, value)`

`m.set(key: K, value: V)`: stores `value` under `key`. If the key is already there, its value is
replaced and the key keeps its place in the order; a new key goes at the end. Gives back
nothing.

```aevium
const m: Map<string, integer> = new Map()
m.set("b", 1)
m.set("a", 2)
m.set("b", 3)
print(m, m.size)
```

```text
Map { "b" => 3, "a" => 2 } 2
```

### `m.get(key)`

`m.get(key: K): V || null`: the value stored under `key`, or `null` when the key is not in the map.
Because of that, its type is `V || null`, and the compiler makes you deal with the `null` case
before using it as a `V` ([null](null.md)): give a fallback with `??`, or check with
`if (v != null)`.

```aevium
const ages: Map<string, integer> = new Map()
ages.set("Ada", 36)
print(ages.get("Ada"), ages.get("Bob"))
print((ages.get("Ada") ?? 0) + 1, ages.get("Bob") ?? -1)
const a = ages.get("Ada")
if (a != null) {
    print(a * 2)
}
```

```text
36 null
37 -1
72
```

When the values themselves can be `null` (`Map<string, string || null>`), `get` giving `null` does
not tell a missing key from a stored `null`; use `has` for that.

### `m.has(key)`

`m.has(key: K): boolean`: whether `key` is in the map.

### `m.delete(key)`

`m.delete(key: K): boolean`: removes `key` and its value; gives back `true` if the key was there,
`false` if not (then nothing changes). A key added again later goes at the end of the order.

```aevium
const m: Map<string, integer> = new Map()
m.set("a", 1)
m.set("b", 2)
print(m.has("a"), m.delete("a"), m.delete("a"), m.has("a"))
m.set("a", 3)
print(m.keys())
```

```text
true true false false
["b", "a"]
```

### `m.keys()`

`m.keys(): K[]`: a new array of the keys, in the order they were first added.

### `m.values()`

`m.values(): V[]`: a new array of the values, in the order of their keys.

```aevium
const m: Map<integer, string> = new Map()
m.set(3, "three")
m.set(1, "one")
print(m.keys(), m.values())
const sorted = m.keys()
sorted.sort()
print(sorted)
```

```text
[3, 1] ["three", "one"]
[1, 3]
```

To go through a map in key order, sort the keys first, as above.

### `m.clear()`

`m.clear()`: removes every entry. Gives back nothing.

```aevium
const m: Map<boolean, string> = new Map()
m.set(true, "yes")
m.clear()
print(m, m.size, m.isEmpty())
```

```text
Map {} 0 true
```

## Common patterns

**Counting.**

```aevium
const counts: Map<string, integer> = new Map()
for (const word of "the cat and the dog and the bird".split(" ")) {
    counts.set(word, (counts.get(word) ?? 0) + 1)
}
print(counts)
```

```text
Map { "the" => 3, "cat" => 1, "and" => 2, "dog" => 1, "bird" => 1 }
```

**Grouping.** Put an empty array in the map the first time a key is seen, then push to it:

```aevium
const byLetter: Map<string, string[]> = new Map()
for (const w of ["apple", "bean", "avocado"]) {
    const letter = w[0]
    if (!byLetter.has(letter)) {
        byLetter.set(letter, [])
    }
    (byLetter.get(letter) ?? []).push(w)
}
print(byLetter)
```

```text
Map { "a" => ["apple", "avocado"], "b" => ["bean"] }
```

**Spread: copying and merging.** `...other` inside a map literal puts in every entry of another map
of the same type, wherever it stands; a later entry (written or spread) replaces an earlier one with
the same key. `{ ...a }` is a copy (it shares nothing with `a`), `{ ...a, ...b }` merges two maps.

```aevium
const defaults: Map<string, integer> = { "width": 80, "height": 24 }
const mine: Map<string, integer> = { "height": 50 }
const settings: Map<string, integer> = { ...defaults, ...mine, "depth": 3 }
const copy: Map<string, integer> = { ...defaults }
copy.set("width", 1)
print(settings["width"], settings["height"], settings["depth"], defaults["width"], copy["width"])
```

```text
80 50 3 80 1
```

**Free-form data** (such as JSON with unknown fields) is read as `any`; see
[internal.json](internal-json.md). Its objects support `get` and `has` too.

## What maps cannot do yet

Aevium has no ... yet:

- keys of other types (`number`, sized numbers, objects, tuples);
- an `entries()` method giving key-value pairs as an array (loop over the map instead);
- a `copy()` method or `get` with a default value (`{ ...m }` copies, `{ ...a, ...b }` merges, `get(key) ?? default` does the default);
- sorted maps (sort the keys yourself).

## Common mistakes

**Using the result of `get` directly.**

```aevium fails name=maybe.av
const stock: Map<string, integer> = new Map()
stock.set("apples", 12)
print(stock.get("apples") + 1)
```

```text
error[E0364]: this value might be `null`
  --> maybe.av:3:7
   |
 3 | print(stock.get("apples") + 1)
   |       ^^^^^^^^^^^^^^^^^^^ this is an `integer || null`
   |
   = help: check it first with `if (x != null) { ... }`, or give a default with `x ?? fallback`
```

**Reading a key that is not there with `m[key]`.**

```aevium fails
const m: Map<string, integer> = new Map()
m["a"] = 1
print(m["a"], m["b"])
```

```text

panic: this key is not in the map
 --> main.av:3:15
   |
 3 | print(m["a"], m["b"])
   |               ^

stack trace (most recent call first):
    0: <top level>      at main.av:3:15
```

Use `m.get("b") ?? 0`, or check with `m.has("b")` first.

**A key type that is not allowed.**

```aevium fails
const m: Map<number, string> = new Map()
```

```text
error[E0370]: `number` cannot be used as a `Map` key
  --> main.av:1:14
   |
 1 | const m: Map<number, string> = new Map()
   |              ^^^^^^ must be integer, string or boolean
   |
   = note: keys are compared by value, which works the same everywhere only for integer, string and boolean
   = help: round it to an integer, or use its text form: `string(x)`
```

**Expecting the keys alone from a loop over the map.** Each item is a `(key, value)` tuple: take it
apart (`for (const (k, v) of m)`), or loop over `m.keys()`.

See also: [sets](sets.md), [arrays](arrays.md), [null](null.md), [internal.json](internal-json.md).
