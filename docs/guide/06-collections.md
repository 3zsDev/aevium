# Chapter 6: Lists, maps and sets

So far each variable has held one value. Real programs deal with many: the names in a class, the
scores in a game, the words in a book. A value that holds other values is called a
**collection**. In this chapter you will learn the three collections Aevium has built in:
**arrays** (ordered lists), **maps** (lookup tables) and **sets** (groups without repeats).

## Arrays

An **array** is a list of values in a fixed order. You write one with square brackets, the values
separated by commas:

```aevium
const planets = ["Mercury", "Venus", "Earth", "Mars"]
print(planets)
print(planets.length)
print(planets[0], planets[2])
```

```text
["Mercury", "Venus", "Earth", "Mars"]
4
Mercury Earth
```

- `planets.length` is the number of items (the array's **length**).
- `planets[0]` is the first item. As with the characters of a string, positions count from 0, so
  the last item of this four-item array is `planets[3]`. A position is also called an **index**.

The type of this array is `string[]`, "an array of strings". All the items of an array have the
same type (`mixed.av`):

```text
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

That rule is what lets Aevium check your code: whatever you take out of a `string[]` is surely a
string.

Asking for a position that does not exist stops the program (`past_end.av`):

```text
const planets = ["Mercury", "Venus", "Earth"]
print(planets[0])
print(planets[3])
```

```text
Mercury

panic: index out of bounds: the length is 3 but the index is 3
 --> past_end.av:3:7
   |
 3 | print(planets[3])
   |       ^^^^^^^

stack trace (most recent call first):
    0: <top level>      at past_end.av:3:7
```

The message tells you both the length and the index you asked for, which is usually enough to
spot the mistake. (A classic one: using `xs[xs.length]` for the last item, when it is
`xs[xs.length - 1]`.)

### Changing an array

Arrays can grow, shrink and change:

```aevium
const list = ["milk", "eggs"]
list.push("bread")          // add to the end
print(list)
list[0] = "oat milk"        // replace an item
print(list)
const last = list.pop()     // remove the last item and give it back
print(last, list)
list.insert(0, "coffee")    // put an item at a position
print(list)
const removed = list.remove(1)   // remove the item at a position and give it back
print(removed, list)
```

```text
["milk", "eggs", "bread"]
["oat milk", "eggs", "bread"]
bread ["oat milk", "eggs"]
["coffee", "oat milk", "eggs"]
oat milk ["coffee", "eggs"]
```

Wait, `list` is a `const`, and yet it changed? `const` means the *name* `list` always refers to
the same array. The array itself can still be changed. What you cannot do is make `list` refer to
a different array (`list = ["tea"]` is an error).

### An empty array needs a type

When you start with an empty array, Aevium cannot tell what will go in it (`empty.av`):

```text
const shopping = []
shopping.push("milk")
```

```text
error[E0303]: cannot infer the type of an empty array
  --> empty.av:1:18
   |
 1 | const shopping = []
   |                  ^^ element type unknown
   |
   = help: add a type annotation, e.g. `let xs: integer[] = []`
```

So say it with a type annotation:

```aevium
const shopping: string[] = []
shopping.push("milk")
shopping.push("tea")
print(shopping, shopping.isEmpty())
```

```text
["milk", "tea"] false
```

### Going through an array

`for ... of` walks through the items in order. When you also need the position, loop over the
range `0..xs.length`, which is exactly the valid indexes:

```aevium
const scores = [72, 95, 88, 64]
let total = 0
for (const s of scores) {
    total += s
}
print(`total ${total}, average ${total / scores.length}`)

for (const i of 0..scores.length) {
    print(`player ${i + 1} scored ${scores[i]}`)
}
```

```text
total 319, average 79
player 1 scored 72
player 2 scored 95
player 3 scored 88
player 4 scored 64
```

(The average is a whole number because `total / scores.length` divides two `integer`s.
Exercise 1 at the end of the chapter gets the fraction.)

### Asking questions about an array

Arrays have many methods. Here are the ones that answer questions:

```aevium
const scores = [72, 95, 88, 64]
print(scores.includes(88), scores.includes(100))
print(scores.indexOf(88), scores.indexOf(100))
print(scores.sum(), scores.min(), scores.max())
print(scores.first(), scores.last())
print(scores.slice(1, 3))
print(["a", "b", "c"].join(" + "))
```

```text
true false
2 -1
319 64 95
72 64
[95, 88]
a + b + c
```

`indexOf` gives `-1` when the item is not there. `slice(1, 3)` gives a new array with the items at
positions 1 and 2 (up to, not including, 3), just like `slice` on strings. `join` glues the items
of a string array into one string, with the given text between them.

### Sorting and reversing

`sort()` puts the items in order and `reverse()` turns the order around. Both change the array
itself and return nothing, so you call them on their own line (`sorted.av`):

```text
const scores = [70, 95, 82]
print(scores.sort())
```

```text
error[E0302]: cannot print a `void` value
  --> sorted.av:2:7
   |
 2 | print(scores.sort())
   |       ^^^^^^^^^^^^^ this expression produces no value
```

```aevium
const scores = [70, 95, 82]
scores.sort()
print(scores)
scores.reverse()
print(scores)
const words = ["pear", "fig", "banana"]
words.sort()
print(words)
```

```text
[70, 82, 95]
[95, 82, 70]
["banana", "fig", "pear"]
```

If you want a sorted version but also want to keep the original, sort a copy: `const sorted =
scores.copy()`, then `sorted.sort()`.

### Arrays are shared, not copied

This surprises many beginners, so it is worth a careful look:

```aevium
const mine = [1, 2, 3]
const yours = mine
yours.push(4)
print(mine)

const copied = mine.copy()
copied.push(5)
print(mine, copied)
```

```text
[1, 2, 3, 4]
[1, 2, 3, 4] [1, 2, 3, 4, 5]
```

`const yours = mine` does not make a second array. It makes a second *name* for the same array,
so a change through one name shows through the other. (Programmers say an array is a
**reference**.) `copy()` makes a real, separate copy. The same is true when you pass an array to a
function: the function gets the same array, and can change it.

## Working with whole arrays: `map`, `filter` and friends

Many tasks follow the same pattern: "do something to each item", "keep the items that ...", "is
there any item that ...". Arrays have methods for these, and you tell them *what* to do with a
lambda from chapter 5:

```aevium
const prices = [4, 12, 7, 30]
print(prices.map(p => p * 2))            // a new array: each item transformed
print(prices.filter(p => p > 5))         // a new array: only the items that pass
print(prices.some(p => p > 20))           // does at least one pass?
print(prices.every(p => p > 0))            // do they all pass?
print(prices.count(p => p % 2 == 0))     // how many pass?
print(prices.reduce((sum, p) => sum + p, 0))   // combine all items into one value
prices.forEach(p => print(`costs ${p}`))   // run something for each item
```

```text
[8, 24, 14, 60]
[12, 7, 30]
true
true
3
53
costs 4
costs 12
costs 7
costs 30
```

`map` and `filter` return new arrays and leave the original alone. They can be chained, each step
working on the result of the one before:

```aevium
const words = "the quick brown fox jumps over the lazy dog".split(" ")
const longWords = words.filter(w => w.length > 4).map(w => w.toUpperCase())
print(longWords)
```

```text
["QUICK", "BROWN", "JUMPS"]
```

`split(" ")` cuts a string into an array of strings at every space; it is the opposite of `join`.

`reduce` is the most general: it carries a running result (here `sum`, starting at `0`) through the
array, and the lambda says how to combine the result so far with the next item.

You can also give `sort` a lambda to choose the order. It receives two items `a` and `b` and
returns a negative number if `a` should come first, a positive number if `b` should come first, or
`0` if it does not matter:

```aevium
const words = ["banana", "fig", "cherry", "kiwi"]
words.sort((a, b) => a.length - b.length)    // shortest first
print(words)
const scores = [70, 95, 82]
scores.sort((a, b) => b - a)               // largest first
print(scores)
```

```text
["fig", "kiwi", "banana", "cherry"]
[95, 82, 70]
```

## When there might be no answer: a first look at `null`

What is the first item of an empty array? What is the first word that starts with `"z"` when there
is none? Some questions may have no answer. For those, Aevium gives back the special value `null`,
which means "nothing here":

```aevium
const names = ["Ada", "Grace", "Alan"]
print(names.find(n => n.startsWith("G")))
print(names.find(n => n.startsWith("Z")))
const nobody: string[] = []
print(nobody.first())
```

```text
Grace
null
null
```

The type of `names.find(...)` is `string || null`: "a string, or `null`". Aevium does not let you
use such a value as if it were surely a string. The simplest way to deal with it is `??`, which
supplies a fallback for when the value is `null`:

```aevium
const names = ["Ada", "Grace", "Alan"]
const g = names.find(n => n.startsWith("G")) ?? "nobody"
const z = names.find(n => n.startsWith("Z")) ?? "nobody"
print(g, z, g.length)
```

```text
Grace nobody 5
```

After `?? "nobody"`, the result is a plain `string` again, so `g.length` is fine. Chapter 8 covers
`null` fully.

## Maps: looking things up

A **map** stores pairs: each **key** leads to a **value**, like words and their meanings in a
dictionary, or names and phone numbers in a contact list. Create one with `new Map()`, saying the
types of the keys and of the values:

```aevium
const phone: Map<string, string> = new Map()
phone.set("Ada", "555-0101")
phone.set("Grace", "555-0199")
phone.set("Ada", "555-0102")      // a key appears only once: this replaces Ada's number
print(phone)
print(phone.size, phone.has("Grace"), phone.has("Alan"))
print(phone.get("Ada") ?? "unknown")
print(phone.get("Alan") ?? "unknown")
phone.delete("Grace")
print(phone.keys(), phone.values())
```

```text
Map { "Ada" => "555-0102", "Grace" => "555-0199" }
2 true false
555-0102
unknown
["Ada"] ["555-0102"]
```

`Map<string, string>` reads "a map from strings to strings". `get` gives `null` when the key is
missing, so its type is `string || null`, and the `??` from the previous section comes in handy.
If you forget, Aevium reminds you (`maybe.av`):

```text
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

To go through a map, loop over its keys (they come out in the order they were first added):

```aevium
const stock: Map<string, integer> = new Map()
stock.set("apples", 12)
stock.set("pears", 0)
stock.set("plums", 7)
for (const fruit of stock.keys()) {
    const n = stock.get(fruit) ?? 0
    print(`${fruit}: ${n}`)
}
```

```text
apples: 12
pears: 0
plums: 7
```

A favorite use of a map is counting:

```aevium
const text = "the cat and the dog and the bird"
const counts: Map<string, integer> = new Map()
for (const word of text.split(" ")) {
    counts.set(word, (counts.get(word) ?? 0) + 1)
}
print(counts)
```

```text
Map { "the" => 3, "cat" => 1, "and" => 2, "dog" => 1, "bird" => 1 }
```

For each word, `counts.get(word) ?? 0` is how many times it was seen so far (0 the first time), and
the new count is one more.

Map keys must be `integer`, `string` or `boolean`. Values can be anything, including arrays or
other maps.

## Sets: groups without repeats

A **set** holds values with no repeats and no positions. Its main job is to answer "is this in the
group?" quickly, and to remove duplicates:

```aevium
const visited: Set<string> = new Set()
visited.add("Paris")
visited.add("Rome")
visited.add("Paris")       // already there: nothing changes
print(visited, visited.size)
print(visited.has("Rome"), visited.has("Oslo"))

const guests = ["Ada", "Bob", "Ada", "Cy", "Bob"]
const unique = new Set(guests)
print(unique.values())
```

```text
Set { "Paris", "Rome" } 2
true false
["Ada", "Bob", "Cy"]
```

`new Set(guests)` builds a set from an array, and `values()` gives the contents back as an array
(in the order they were first added). Like map keys, set items must be `integer`, `string` or
`boolean`.

A loop over a map itself gives each entry as a pair: `for (const (name, score) of scores)`. For a
set, loop over `values()`; looping over the set itself is an error, and the message says so.

## Exercises

1. Given `const temps = [12, 18, 9, 21, 15]`, print the highest, the lowest and the average
   temperature (as a `number`), and how many days were above 14.
2. Write `reverseWords(text: string): string`, which reverses the order of the words in a
   sentence: `"one two three"` becomes `"three two one"`.
3. Given `const words = ["apple", "avocado", "banana", "blueberry", "cherry"]`, build a
   `Map<string, string[]>` from each first letter to the words that start with it, and print it.
4. Write `hasDuplicates(xs: integer[]): boolean` using a set.

<details>
<summary>Solution to exercise 1</summary>

```aevium
const temps = [12, 18, 9, 21, 15]
const average = number(temps.sum()) / number(temps.length)
print(`highest ${temps.max()}, lowest ${temps.min()}, average ${average}`)
print(`${temps.count(t => t > 14)} warm days`)
```

```text
highest 21, lowest 9, average 15.0
3 warm days
```

</details>

<details>
<summary>Solution to exercise 2</summary>

`reverse` changes the array it is called on, which is fine here: the array is a fresh one made by
`split`.

```aevium
function reverseWords(text: string): string {
    const words = text.split(" ")
    words.reverse()
    return words.join(" ")
}

print(reverseWords("one two three"))
```

```text
three two one
```

</details>

<details>
<summary>Solution to exercise 3</summary>

When a letter is seen for the first time, put an empty array in the map; then add the word to the
array that is there. Because arrays are shared, pushing to the array we got from the map changes
the array inside the map.

```aevium
const words = ["apple", "avocado", "banana", "blueberry", "cherry"]
const byLetter: Map<string, string[]> = new Map()
for (const w of words) {
    const letter = w[0]
    if (!byLetter.has(letter)) {
        byLetter.set(letter, [])
    }
    const group = byLetter.get(letter) ?? []
    group.push(w)
}
print(byLetter)
```

```text
Map { "a" => ["apple", "avocado"], "b" => ["banana", "blueberry"], "c" => ["cherry"] }
```

</details>

<details>
<summary>Solution to exercise 4</summary>

A set drops repeats, so if it ends up smaller than the array, something was repeated:

```aevium
function hasDuplicates(xs: integer[]): boolean => new Set(xs).size < xs.length

print(hasDuplicates([1, 2, 3]), hasDuplicates([1, 2, 1]))
```

```text
false true
```

</details>

Next: [Chapter 7: Your own types](07-types.md)
