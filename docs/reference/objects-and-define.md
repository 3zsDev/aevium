# Objects and data classes

> **In short.** An *object* groups named values, its *fields*: a point has an `x` and a `y`.
> `class Point { declare { x: number, y: number } }` declares the type (a *data class*: fields
> only); `Point { x: 1.0, y: 2.0 }` makes an object of it. Read and change fields with a dot:
> `p.x`. Methods are written inside the class, after the `declare` block. Objects are shared,
> not copied, and `==` asks whether two objects are the same object, unless the class writes
> `operator ==`. `operator +(...)` methods give a type its own operators, and `toString()`
> decides how it is printed. (Language 0.7 has one kind of type for objects, `class`, with its
> fields in a `declare { }` block; `define` and `create` were removed, and `av fix` rewrites them.)

**On this page**

- [Declaring a data class](#declaring-a-data-class)
- [Making an object](#making-an-object)
- [Without the type name: `{ x: 1.0, y: 2.0 }`](#without-the-type-name)
- [Default values](#default-values)
- [Reading and changing fields](#reading-and-changing-fields)
- [Objects are shared, not copied](#objects-are-shared-not-copied)
- [Printing an object](#printing-an-object)
- [Methods](#methods)
- [Operators of your own: `operator`](#operators-of-your-own-operator)
- [Static methods](#static-methods)
- [Fields that can be empty](#fields-that-can-be-empty)
- [Generic types](#generic-types)
- [Data classes and other classes](#data-classes-and-other-classes)
- [What objects cannot do yet](#what-objects-cannot-do-yet)
- [Common mistakes](#common-mistakes)

<a id="declaring-a-type-with-define"></a>

## Declaring a data class

```aevium
class Point {
    declare {
        x: number
        y: number
    }
}

class Person { declare { name: string, age: integer, tags: string[] } }

print(Point { x: 1.0, y: 2.0 }, Person { name: "Ada", age: 36, tags: [] })
```

```text
Point { x: 1.0, y: 2.0 } Person { name: "Ada", age: 36, tags: [] }
```

- The name of a type starts with a capital letter by convention (`Point`, `Person`).
- Each field is `name: type`, separated by new lines or commas. Every field needs a type; any
  type works, including arrays, maps, other object types and the type itself (`next: Node || null`).
- A field can have a [default value](#default-values) (`x: number = 0.0`), used when an object is
  made without that field.
- Every field goes in the one `declare { ... }` block at the top of the class (a field outside it
  is error E0131). Methods, and a `constructor` if the class has one, come after it.
- A field can be `private` (only the class's own methods may use it) or `readonly` (set when the
  object is made, then never assigned); see [classes](classes.md#private-and-public).
- A data class has no `constructor`: its objects are made with their fields. Any class can add
  one ([classes](classes.md#constructors)); `Type { field: value }` works for every class.
- Types can be declared anywhere at the top level of a file, in any order: a type can use
  another type declared further down.

## Making an object

Write the type's name and a value for **every** field between braces. The order of the fields
does not matter.

```aevium
class Point {
    declare {
        x: number
        y: number
    }
}
const a = Point { x: 1.0, y: 2.0 }
const b = Point { y: 5.0, x: 0.5 }       // any order
const x = 3.0
const y = 4.0
const c = Point { x, y }                 // short for Point { x: x, y: y }
print(a, b, c)
```

```text
Point { x: 1.0, y: 2.0 } Point { x: 0.5, y: 5.0 } Point { x: 3.0, y: 4.0 }
```

A missing field is error E0311, and so is a field the type does not have:

```aevium fails
class Point { declare { x: number, y: number } }
const p = Point { x: 1.0 }
```

```text
error[E0311]: missing field `y` in `Point`
  --> main.av:2:11
   |
 2 | const p = Point { x: 1.0 }
   |           ^^^^^^^^^^^^^^^^ some fields are missing
   |
   = help: add the missing field: `y: number`
```

`new Point(...)` only works for a class with a `constructor` (error E0360 otherwise); see
[classes](classes.md#constructors).

### Without the type name

Where the type is already known, the name can be left out (language 0.6): the braces become an
object of that type, checked exactly like `Point { ... }` (unknown field, missing field without
a default value, wrong type: the same errors). The type is known

- for an argument (`show({ x: 1.0, y: 2.0 })` when the parameter is a `Point`),
- for a variable or field with a written type (`const p: Point = { ... }`, a field of another
  literal),
- after `return` (the function's result type; also `Point || null` and `Point || Error`),
- for an element of an array whose type is known (`const ps: Point[] = [{ ... }]`),
- for the body of a lambda whose result type is known (`(p: Point): Point => { x: p.x, y: 0.0 }`).

```aevium
class Point { declare { x: number, y: number } }
class Options {
    declare {
        method: string
        tries: integer = 1
    }
}
function show(p: Point): string => `(${p.x}, ${p.y})`
function describe(o: Options): string => `${o.method} x${o.tries}`
function origin(): Point {
    return { x: 0.0, y: 0.0 }
}
const ps: Point[] = [{ x: 1.0, y: 2.0 }, { ...origin(), y: 5.0 }]
print(show(ps[1]), describe({ method: "GET" }), show(origin()))
```

```text
(0.0, 5.0) GET x1 (0.0, 0.0)
```

The braces are read as an object only when they start with `name:` or with `...`; `{}` and
`{ x }` stay blocks. That is also how a lambda body is told apart: `=> { x: 1 }`
is an object, `=> { x }` a block that gives `x`. (A block that starts with a loop label,
`outer: for ...`, stays a block.) Where nothing says which type is meant (`const p = { x: 1.0 }`,
an argument of type `any` such as `print`'s or `json.stringify`'s, an interface or a type
parameter), it is error E0960 (one exception: `{ ...p, x: 5 }` is an object of the type of `p`, a
copy with `x` changed; the `...` comes first and only once, then the fields that change):

```aevium fails
const p = { x: 1.0, y: 2.0 }
```

```text
error[E0960]: this object literal has no type
  --> main.av:1:11
   |
 1 | const p = { x: 1.0, y: 2.0 }
   |           ^ nothing here says which type it is
   |
   = note: `{ name: value }` without a type name is allowed only where the type is known: an argument, a variable or field with a written type, a `return`, an element of an array of a known type
   = help: write the type name before the `{` (`Point { x: 1, y: 2 }`), or give the variable a type (`const p: Point = { x: 1, y: 2 }`)
```

Write the type name (`Point { x: 1.0, y: 2.0 }`) or give the variable a type
(`const p: Point = { x: 1.0, y: 2.0 }`).

## Default values

A field written `name: type = value` may be left out of a literal: it then gets the value, worked
out anew for each object (so two objects never share a default `[]`). The defaults of the fields
left out are evaluated after the fields that are written, in the order of the declaration.

```aevium
class Options {
    declare {
        name: string
        retries: integer = 3
        verbose: boolean = false
        tags: string[] = []
    }
}

const a = Options { name: "a" }
const b = Options { name: "b", retries: 0, tags: ["fast"] }
a.tags.push("first")
print(a, b)
```

```text
Options { name: "a", retries: 3, verbose: false, tags: ["first"] } Options { name: "b", retries: 0, verbose: false, tags: ["fast"] }
```

The value must have the field's type (E0301), and it can use the top-level names of its file.

## Reading and changing fields

`object.field` reads a field; `object.field = value` changes it (also `+=`, `++`, ...). A field
keeps its type. Objects inside objects are reached with more dots.

```aevium
class Point { declare { x: integer, y: integer } }
class Line { declare { from: Point, to: Point } }

const line = Line { from: Point { x: 1, y: 2 }, to: Point { x: 3, y: 4 } }
print(line.from.y, line.to.x)
line.to.x = 9
line.from.y += 10
print(line)
```

```text
2 3
Line { from: Point { x: 1, y: 12 }, to: Point { x: 9, y: 4 } }
```

Fields of an object held in a `const` can be changed: `const` only means the name always refers
to the same object ([variables](variables-and-constants.md#const-does-not-freeze-what-it-refers-to)).

Reading a field the type does not have is a compile error that lists the fields there are:

```aevium fails
class Point { declare { x: integer, y: integer } }
const p = Point { x: 1, y: 2 }
print(p.z)
```

```text
error[E0310]: `Point` has no field `z`
  --> main.av:3:9
   |
 1 | class Point { declare { x: integer, y: integer } }
   |       ----- `Point` is defined here
 2 | const p = Point { x: 1, y: 2 }
 3 | print(p.z)
   |         ^ unknown field
   |
   = note: available fields: x, y
   = help: did you mean `x`?
```

## Objects are shared, not copied

A variable holds a *reference* to an object. Assigning it to another variable, passing it to a
function, or putting it in an array shares the same object: a change through one name is seen
through all of them.

```aevium
class Counter { declare { n: integer } }

function bump(c: Counter) {
    c.n += 1
}

const a = Counter { n: 0 }
const b = a
bump(a)
bump(b)
print(a.n, b.n)

const copy = Counter { n: a.n }       // a real copy: a new object with the same fields
copy.n = 100
print(a.n, copy.n)
```

```text
2 2
2 100
```

For small data that should be copied instead of shared (points, colors, records in big arrays),
write `value class`: see [value types](value-types.md). To let a function change a caller's
variable or a field in place, see [references](references.md).

### Copies with changes: `Type { ...value, field: new }`

`...value` at the start of a field literal copies every field of `value` into the new object;
the fields written after it get their new values. The result is a new object (a shallow copy:
an array in a field is still shared).

```aevium
class Point { declare { x: integer, y: integer, label: string } }
const p = Point { x: 1, y: 2, label: "p" }
const moved = Point { ...p, x: 10 }
const same = Point { ...p }
same.y = 99
print(p, moved, same)
```

```text
Point { x: 1, y: 2, label: "p" } Point { x: 10, y: 2, label: "p" } Point { x: 1, y: 99, label: "p" }
```

`...` comes first and only once (E0123). `value` must have the same type (it is read once, before
the new fields are worked out).

**Taking an object apart.** `const { x, y } = p` makes a variable for each named field, and
`{ x: px }` gives it another name; see
[variables](variables-and-constants.md#taking-values-apart-destructuring).

**`==` asks "the same object?"**, as in TypeScript, unless the class writes `operator ==`. A
class that should compare by what it holds says so with one line; that `==` is then used
everywhere objects of the class are compared: `!=`, a `T || null` side, arrays of them
(`[p] == [q]` compares item by item), `includes` and `indexOf`.

```aevium
class Point {
    declare {
        x: integer
        y: integer
    }
    operator ==(other: Point): boolean => self.x == other.x && self.y == other.y
}
class Tag {
    declare {
        name: string
    }
}
const p = Point { x: 1, y: 2 }
const q = Point { x: 1, y: 2 }
print(p == q, p != Point { x: 2, y: 1 }, [p, q].indexOf(Point { x: 1, y: 2 }))
const t = Tag { name: "a" }
print(t == t, t == Tag { name: "a" })
```

```text
true true 0
true false
```

- A [`value class`](value-types.md) compares by content without `operator ==`: its values are
  copied, so they have no identity of their own.
- Inside generic code (`function f<T>(a: T, b: T) => a == b`) and through an `any`, `==` means
  the same as here: an object whose class has `operator ==` is compared by it, other objects by
  identity (the operator of a generic class such as `Box<T>` is the exception: identity there; see
  [comparisons](booleans-and-conditions.md#comparisons)).
- Before language 0.7, `define` types compared field by field. `av fix --step 0.7` gives each
  such type that the program compares this way an `operator ==` like the one above, so nothing
  changes.

## Printing an object

`print(object)`, `string(object)` and `${object}` show the type name and every field, in the order
they were declared. Strings inside are quoted; nested objects and arrays are shown in full.

```aevium
class Item { declare { name: string, price: number, tags: string[] } }
const item = Item { name: "pen", price: 1.5, tags: ["office"] }
print(item)
print(`bought: ${item}`)
```

```text
Item { name: "pen", price: 1.5, tags: ["office"] }
bought: Item { name: "pen", price: 1.5, tags: ["office"] }
```

**Choosing the text: `toString()`.** A type with a method `toString(): string` (no parameters)
is shown by that method instead: by `print`, in a template string `${...}` and by `string(x)`
(language 0.4). It works for every class, and for an enum with the method
([enums](enums.md#comparing-and-printing)).

```aevium
class Money {
    declare {
        cents: integer
    }

    function toString(): string => `$${self.cents / 100}.${string(self.cents % 100).padStart(2, "0")}`
}
const price = Money { cents: 1250 }
print(price)
print(`total: ${price}`, string(Money { cents: 5 }).length)
```

```text
$12.50
total: $12.50 5
```

The method is used wherever the object is shown as text (since language 0.5): on its own, and
inside a printed array, map, set, tuple, other object, enum case or `T || null`
(`print([price])` shows `[$12.50]`). An interface value, or a value of a type parameter, whose
interface declares `toString(): string` is shown by it too, and an object of a child class
that has the method is shown by it where it is held as its parent class. (A value of type `any`
is shown with its fields. In language 0.4 projects only an object printed on its own uses the
method, until `av fix`.)

```aevium
class Money {
    declare {
        cents: integer
    }

    function toString(): string => `$${self.cents / 100}.${string(self.cents % 100).padStart(2, "0")}`
}
class Line { declare { what: string, price: Money } }
const price = Money { cents: 1250 }
const prices: Map<string, Money> = new Map()
prices.set("pen", price)
print([price, Money { cents: 5 }], prices)
print(Line { what: "pen", price }, `${[price]}`)
```

```text
[$12.50, $0.05] Map { "pen" => $12.50 }
Line { what: "pen", price: $12.50 } [$12.50]
```

<a id="methods-create"></a>

## Methods

A *method* is a function that belongs to a type and works on one object of it. Write methods
inside the class, after the `declare` block. Inside a method, `self` (or `this`) is the object
the method was called on.

```aevium
class Size {
    declare {
        w: number
        h: number
    }

    function area(): number => self.w * self.h
}
print(Size { w: 2.0, h: 3.0 }.area())
```

```text
6.0
```

A longer one:

```aevium
class Point {
    declare {
        x: number
        y: number
    }

    function length(): number => Math.sqrt(self.x * self.x + self.y * self.y)

    function scale(k: number) {
        self.x *= k
        self.y *= k
    }

    function describe(): string => `(${self.x}, ${self.y}) at distance ${self.length()}`
}

const p = Point { x: 3.0, y: 4.0 }
print(p.length())
p.scale(2.0)
print(p.describe())
```

```text
5.0
(6.0, 8.0) at distance 10.0
```

- Inside a class, the word `function` before a method is optional.
- Methods are written like [functions](functions.md): parameters with types, a result type after
  `:`, a body in braces or after `=>`.
- Fields and other methods are reached through `self` (`self.x`, `self.length()`; `this` means
  the same); a bare `x` is error E0201, whose help says so.
- Every method of a class is written inside it, and a method of an `enum` after its cases.
  (Before language 0.7, `create Point { ... }` blocks added methods from outside; `av fix` moves
  them into the class or enum.)
- `class Point implements HasLength { ... }` says that `Point` fits the
  [interface](interfaces.md) `HasLength` (needed only in strict mode).
- A method is called with parentheses. `p.length` without them is an error (a method is not a
  field; to pass it as a value, write a lambda: `() => p.length()`).

<a id="operators-of-your-own-operator"></a>

## Operators of your own: `operator`

A method written `operator +(other: T): R` is what `a + b` does when `a` is of this type
(language 0.4). It belongs in a `class` (in an `enum` it is error E0968).

| Written | Used for | Notes |
|---|---|---|
| `operator +(other: T): R` | `a + b` | also `-`, `*`, `/`, `%`, `**` |
| `operator -(): R` | `-a` | no parameter: unary minus |
| `operator ==(other: T): boolean` | `a == b`, and `a != b` as `!(a == b)` | replaces the "same object?" comparison |
| `operator <(other: T): boolean` | `a < b`, and `a > b` as `b < a`, `a <= b` as `!(b < a)`, `a >= b` as `!(a < b)` | |
| `operator [](index: I): R` | `a[i]` (reading) | `a[i] = v` is not possible |

```aevium
class Vec {
    declare {
        x: number
        y: number
    }

    operator +(other: Vec): Vec => Vec { x: self.x + other.x, y: self.y + other.y }
    operator *(k: number): Vec => Vec { x: self.x * k, y: self.y * k }
    operator -(): Vec => Vec { x: -self.x, y: -self.y }
    operator <(other: Vec): boolean => self.length() < other.length()
    function length(): number => Math.sqrt(self.x * self.x + self.y * self.y)
    function toString(): string => `(${self.x}, ${self.y})`
    operator ==(other: Vec): boolean => self.x == other.x && self.y == other.y
}

const a = Vec { x: 1, y: 2 }
const b = Vec { x: 3, y: 4 }
print(a + b, a * 2, -a)
print(a < b, a > b, a <= b, a == Vec { x: 1, y: 2 })
```

```text
(4.0, 6.0) (2.0, 4.0) (-1.0, -2.0)
true false true true
```

- The left side decides: `a + b` uses the `operator +` of `a`'s type, with `b` as its parameter
  (`a * 2` above passes `2` as the `number` `k`). `2 * a` would need `*` of `integer`, so it is an
  error: write the object first.
- `!=`, `>`, `<=` and `>=` cannot be written themselves (E0130): they always follow from `==` and
  `<`, so they can never disagree. Both sides are still worked out left to right.
- An operator method takes exactly one parameter (none for unary `-`) and is never `static`
  (E0130).
- The other operators (`&&`, `??`, the bit operators, `+=` on its own) cannot be given a meaning.
  `a += b` is `a = a + b`, so it uses `operator +`.
- `operator` is a word only before an operator inside a type's body; elsewhere it can be a name.

## Static methods

A method marked `static` belongs to the type itself, not to one object. It has no `this`, and is
called on the type's name. It is the usual place for ways to make objects:

```aevium
class Point {
    declare {
        x: number
        y: number
    }

    static function origin(): Point => Point { x: 0.0, y: 0.0 }
    static function onXAxis(x: number): Point => Point { x, y: 0.0 }
}

print(Point.origin(), Point.onXAxis(2.5))
```

```text
Point { x: 0.0, y: 0.0 } Point { x: 2.5, y: 0.0 }
```

A class can also have static *fields* (one value shared by the whole type), written in `declare`:
see [classes](classes.md#static-fields-and-methods).

## Fields that can be empty

A field that may hold nothing has a `T || null` type ([null](null.md)). It must still be given in
the object literal, as `null`, unless it has a default value. `phone?: string` is short for
`phone: string || null = null`, so such a field may be left out.

```aevium
class Contact {
    declare {
        name: string
        phone: string || null
    }
}
const a = Contact { name: "Ada", phone: null }
const b = Contact { name: "Bob", phone: "555-0101" }
for (const c of [a, b]) {
    print(c.name, c.phone ?? "no phone")
}
```

```text
Ada no phone
Bob 555-0101
```

A type can refer to itself this way, which is how linked structures such as lists and trees are
built: `class Node { declare { value: integer, next: Node || null } }`.

## Generic types

A type can take *type parameters* in angle brackets, so that one declaration works for many field
types (see [generics](generics.md)). The parameters are worked out from the field values:

```aevium
class Pair<A, B> {
    declare {
        first: A
        second: B
    }
}

const p = Pair { first: 1, second: "one" }
const q: Pair<string, boolean> = Pair { first: "yes", second: true }
print(p.first + 1, p.second.toUpperCase(), q)
```

```text
2 ONE Pair { first: "yes", second: true }
```

<a id="define-or-class"></a>

## Data classes and other classes

There is one kind of type for objects: `class`. A data class is a class with only a `declare`
block (and perhaps methods); everything on the [classes](classes.md) page works for it:
a `constructor` and `new Type(...)`, `extends`, static fields (in `declare`), `abstract`,
getters and setters. `Type { field: value }` and `{ ...p }` work for every class.

The layers for low-level work are words before `class`: `value class` (copied, compared by
content: [value types](value-types.md)), `raw class`, `packed class` and `union class`
([low-level](low-level.md)). Field attributes (`align(8)`, `inline`, `ptr<T>`, bitfields `: 3`,
`readonly` / `writeonly`) are written on the fields in `declare`; what applies to the whole type
stays on the class line: `packed class Header align(16) { declare { ... } }`.

## What objects cannot do yet

Aevium has no ... yet:

- a deep copy (`Point { ...p }` copies the fields, not what they refer to);
- using objects as map keys;
- a list of an object's fields while the program runs (reflection);
- object literals without a type (`{ x: 1 }`): every object has a declared type. For
  free-form data, use a [map](maps.md) or [JSON](internal-json.md).

## Common mistakes

**A field outside `declare`.**

```aevium fails
class Point {
    x: number
}
```

```text
error[E0131]: a field outside `declare { }` was removed in language 0.7: write it in the `declare` block
  --> main.av:2:5
   |
 2 |     x: number
   |     ^ move this field into `declare { ... }` at the top of the class
   |
   = help: `av fix` rewrites the old spellings of a project (`av fix --step 0.7 <folder>` for code outside a project)
```

**Reading a field without `self` inside a method.**

```aevium fails
class Point {
    declare { x: number }
    function doubleX(): number => x * 2.0
}
```

```text
error[E0201]: cannot find `x` in this scope
  --> main.av:3:35
   |
 3 |     function doubleX(): number => x * 2.0
   |                                   ^ not found in this scope
   |
   = help: inside a method, fields are reached through `self`: `self.x`
```

**Expecting `==` to compare fields.** It asks "the same object?" unless the class writes
`operator ==`; see [above](#objects-are-shared-not-copied).

See also: [classes](classes.md), [interfaces](interfaces.md), [generics](generics.md),
[enums](enums.md), [null](null.md).
