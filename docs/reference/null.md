# Null

> **In short.** `null` means "no value here". A type allows `null` only when it says so:
> `string || null` is "a string, or nothing"; a plain `string` is never `null`. Before using a
> value that might be `null`, check it (`if (x != null) { ... }`, after which the compiler knows
> it is not null), give a fallback (`x ?? "default"`), or reach through it safely (`x?.length`,
> which is `null` when `x` is).

**On this page**

- [Where `null` comes from](#where-null-comes-from)
- [Types that allow `null`](#types-that-allow-null)
- [Checking: `if (x != null)`](#checking-if-x--null)
- [A fallback: `??`](#a-fallback-)
- [Surely not null: `x!`](#surely-not-null-x)
- [Reaching through: `?.`](#reaching-through-)
- [`null` in `switch`](#null-in-switch)
- [What null handling cannot do yet](#what-null-handling-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Where `null` comes from

- Library answers that may have none: `xs.first()`, `xs.find(...)`, `map.get(key)`, `regex.find`,
  `process.env(name)` give `T || null`.
- Your own functions that return `T || null` (`return null` when there is nothing to give).
- Fields and variables declared `T || null`.
- `if (...) { value } else { null }`, whose type is `T || null`.
- An `any` value that holds `null` (from JSON, for example).

`print(null)` and `${null}` show `null`.

## Types that allow `null`

`T || null` is written after a name like any type. `null` alone does not say what else the
variable will hold, so it needs that type written:

```aevium
let found: string || null = null
print(found)
found = "Ada"
print(found)
const scores: (integer || null)[] = [10, null, 7]
print(scores)
```

```text
null
Ada
[10, null, 7]
```

- `T || null` is the union you meet most. Others, such as `integer || string`, are described in
  [types](types.md#unions-and-literal-types).
- `(integer || null)[]` is an array whose items may be null; brackets are needed.
- A function can return `T || null`, and a parameter can be `T || null` (then callers may pass
  `null`).
- A plain `T` value can be used where `T || null` is expected; the other way round needs a check.

## Checking: `if (x != null)`

Inside `if (x != null) { ... }`, `x` has the type `T`, not `T || null`. The same holds:

- after `x != null &&` in the rest of the condition;
- in the `else` branch of `if (x == null) { ... } else { ... }`;
- after `if (x == null) { return ... }` (or `throw`, `break`, `continue`) for the rest of the
  block.

```aevium
function initial(name: string || null): string {
    if (name == null) {
        return "?"
    }
    return name[0]                 // here `name` is a string
}

function shout(word: string || null) {
    if (word != null && word.length > 0) {
        print(word.toUpperCase())        // and here
    } else {
        print("(nothing)")
    }
}

print(initial("Ada"), initial(null))
shout("hey")
shout(null)
```

```text
A ?
HEY
(nothing)
```

This works for variables and parameters, and for **fields** of them, and fields of fields
(`c.nick`, `self.next.value`): after the check, reading that field gives the non-null value.

```aevium
class Contact { declare { name: string, nick: string || null, friend: Contact || null } }
const bob = Contact { name: "Bob", nick: null, friend: null }
const c = Contact { name: "Ada", nick: "ada99", friend: bob }
if (c.nick != null) {
    print(c.nick.toUpperCase())
}
if (c.friend != null && c.friend.nick == null) {
    print(`${c.friend.name} has no nick`)
}
```

```text
ADA99
Bob has no nick
```

The check of a field holds until something is assigned to that field, or to the variable or a
field it is part of (`c.nick = ...`, `c = ...`). A call in between may change the field without
the compiler knowing: then reading it stops the program, as `c.nick!` would (see below). Array
items are not narrowed: copy the item into a local `const` first.

### Narrowing by assignment

Giving a variable a value that is never `null` narrows it too, as in TypeScript: after
`x = 5` (or `let x: integer || null = 5`), `x` is an `integer` until something that may be `null`
is assigned to it.

```aevium
let best: integer || null = null
best = 40
print(best + 2)                    // here `best` is an integer
best = [1, 2].length > 5 ? 1 : null
print(best ?? 0)                   // and here it may be null again
```

```text
42
0
```

What assignment found holds only where the compiler can follow it:

- inside a block (an `if` side, a loop body), until the block ends: after
  `if (c) { x = 5 }`, `x` may be `null` again;
- in a loop, only when every value the loop assigns to the variable is never null by its form
  (a literal, the result of an operator, a new object, `a ?? b` with such a `b`, or a variable
  that cannot be null); a loop that may assign `null`, or the result of a call or a field, makes
  the variable `T || null` again from the start of the loop: the second time round, the
  assignment may have run;
- not for a variable that a lambda assigns, or that a `ref` names: that code may run at any time.
  Their `if (x != null)` checks still narrow them, as in TypeScript;
- not for a top-level variable assigned inside a function (other functions may change it).

A union loses its `null` the same way; it becomes the one part assigned only after an `is` test
narrowed it to a part ([unions](types.md#unions-and-literal-types)).

## Surely not null: `x!`

`x!` is the value of `x`, for when you know it is not `null`: its type is `T`, not `T || null`.
When `x` is `null` after all, the program stops at the `!`.

```aevium fails
const words = ["apple", "pear"]
print(words.first()!.toUpperCase())
const none: string[] = []
print(none.first()!)
```

```text
APPLE

panic: `!` found null: this value was expected not to be null
 --> main.av:4:19
   |
 4 | print(none.first()!)
   |                   ^

stack trace (most recent call first):
    0: <top level>      at main.av:4:19
```

`x!` is `x ?? panic(...)`: prefer `??` with a fallback, or a check, where `null` can happen.

## A fallback: `??`

`a ?? b` is `a` when `a` is not `null`, otherwise `b`. Its type is the non-null type, so the result
can be used directly. `b` is only worked out when needed. Several can be chained:
`a ?? b ?? c`.

```aevium
const ages: Map<string, integer> = new Map()
ages.set("Ada", 36)
print((ages.get("Ada") ?? 0) + 1, (ages.get("Bob") ?? 0) + 1)
const first: string || null = null
const second: string || null = "backup"
print(first ?? second ?? "none")
```

```text
37 1
backup
```

`??` on a value that can never be `null` gives warning W0003 ("the left side of `??` is never
null"); not on a variable declared `T || null` that a check or an assignment narrowed.

## Reaching through: `?.`

`x?.field` and `x?.method(...)` read the field or call the method when `x` is not `null`, and
give `null` when it is (the method is then not called). The result is `T || null`.

```aevium
class Node {
    declare {
        value: integer
        next: Node || null
    }
}
const list = Node { value: 1, next: Node { value: 2, next: null } }
print(list.next?.value, list.next?.next?.value)

const name: string || null = null
print(name?.length, name?.toUpperCase() ?? "anonymous")
```

```text
2 null
null anonymous
```

On a value that can never be `null`, `?.` does what `.` does (the result is a plain `T`) and gives warning W0003.

`x?.field = value` (also `+=` and the other assignments) sets the field when `x` is not
`null`, and does nothing when it is: then `value` is not computed either. It is short for
`if (x != null) { x.field = value }`; `x` is worked out once (`querySelector(...)?.textContent = "..."` calls
`querySelector` once).

```aevium
class Label { declare { text: string } }
let shown: Label || null = null
shown?.text = "never"
shown = Label { text: "" }
shown?.text = "set"
print(shown?.text)
const labels = [Label { text: "a" }]
labels.find(l => l.text == "a")?.text += "!"
print(labels[0].text)
```

```text
set
a!
```

## `null` in `switch`

The pattern `null` handles the empty case of a `T || null` value ([pattern
matching](pattern-matching.md#null)).

## What null handling cannot do yet

Aevium has no ... yet:

- narrowing of array items by a check (copy them into a variable);
- default values for parameters of type `T || null` that differ from `null` when `null` is
  passed;
- narrowing to non-null after a `case null:` in a `switch`.

## Common mistakes

**Using a value that might be `null`.**

```aevium fails
const names = ["Ada", "Bob"]
const found = names.find(n => n.startsWith("B"))
print(found.toUpperCase())
```

```text
error[E0364]: this value might be `null`
  --> main.av:3:7
   |
 3 | print(found.toUpperCase())
   |       ^^^^^ this is a `string || null`
   |
   = help: use `?.toUpperCase()` to get `null` instead of an error, or check first: `if (x != null) { ... }`
```

**Putting a maybe-null value into a plain type.**

```aevium fails
const n: integer || null = null
const m: integer = n
```

```text
error[E0301]: mismatched types
  --> main.av:2:20
   |
 2 | const m: integer = n
   |                    ^ expected `integer`, found `integer || null`
   |          ------- expected because of this annotation
   |
   = help: this value might be `null`: check it first with `if (x != null) { ... }`, or give a default with `x ?? fallback`
```

**`null` without a type.** `const x = null` is error E0363: write `const x: string || null = null`.

See also: [types](types.md), [pattern matching](pattern-matching.md), [arrays](arrays.md#xsfirst-and-xslast),
[maps](maps.md#mgetkey).
