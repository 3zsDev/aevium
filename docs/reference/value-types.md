# Value types: `value class`

> **In short.** `value class Point { declare { x: i32, y: i32 } }` declares a *value type*: a value of it
> is its fields, and nothing else. It is copied whenever it is assigned, passed, returned or
> stored, so two variables never share one value, and `==` compares the fields. In native code a
> value is stored in place, with no header: a `Point` is 8 bytes, and a `Point[]` holds the points
> themselves, side by side. Use value types for small pieces of data that you have many of:
> points, colors, records in big arrays.

**On this page**

- [Declaring and making values](#declaring-and-making-values)
- [Values are copied](#values-are-copied)
- [Comparing values](#comparing-values)
- [Changing a value](#changing-a-value)
- [Methods](#methods)
- [Values inside values and objects](#values-inside-values-and-objects)
- [Arrays of values](#arrays-of-values)
- [Maps, tuples, enums and generic types](#maps-tuples-enums-and-generic-types)
- [Values and `null`](#values-and-null)
- [`value` or `raw`?](#value-or-raw)
- [How values are stored](#how-values-are-stored)
- [Speed](#speed)
- [Targets](#targets)
- [What is missing](#what-is-missing)
- [Common mistakes](#common-mistakes)

## Declaring and making values

Write `value` before `class`. Everything else is written as for an ordinary
[data class](objects-and-define.md): fields with types and default values in `declare { }`,
methods inside the class (with `self` or `this`, and `static function`), and field
literals to make a value. `export value class ...` exports the type.

```aevium
value class Point {
    declare {
        x: i32
        y: i32
    }

    static function origin(): Point => Point { x: 0, y: 0 }
    function plus(other: Point): Point => Point { x: self.x + other.x, y: self.y + other.y }
}

value class Color {
    declare {
        r: u8 = 0
        g: u8 = 0
        b: u8 = 0
    }
}

const a = Point { x: 1, y: 2 }
print(a, a.plus(a), Point.origin(), Color { g: 200 })
```

```text
Point { x: 1, y: 2 } Point { x: 2, y: 4 } Point { x: 0, y: 0 } Color { r: 0, g: 200, b: 0 }
```

`value` has this meaning only right before `class`. Everywhere else it is an ordinary name.

## Values are copied

A value is copied at every point where an object would be shared:

- on assignment (`let b = a`);
- when it is passed to a function, and when a function returns it;
- when it is stored into a field, an element of an array, a map, a tuple or an enum value;
- when it is read out of any of those into a variable.

So two places never share one value: changing one changes only that one.

```aevium
value class Point { declare { x: i32, y: i32 } }

function shifted(p: Point): Point {
    let q = p                   // parameters are constants: copy to change
    q.x += 100
    return q
}

const a = Point { x: 1, y: 2 }
let b = a                       // a copy
b.x = 9
print(a, b)
print(shifted(a), a)            // the argument was a copy
```

```text
Point { x: 1, y: 2 } Point { x: 9, y: 2 }
Point { x: 101, y: 2 } Point { x: 1, y: 2 }
```

A lambda that uses a variable still uses that one variable, as always
([closures](functions.md#closures)): the variable is not copied, only values that are stored or
passed.

## Comparing values

`==` and `!=` compare the fields, one by one. Strings and arrays inside a value are compared by
their contents. `xs.includes(v)` and `xs.indexOf(v)` use the same comparison. It stays the same
through an `any` and in generic code: an array of values, or an enum value carrying one, held in
an `any` compares its values field by field too ([comparisons](booleans-and-conditions.md#comparisons)).

```aevium
value class Tag { declare { name: string, weights: number[] } }

const a = Tag { name: "a", weights: [1.0, 2.0] }
const b = Tag { name: "a", weights: [1.0, 2.0] }
const c = Tag { name: "a", weights: [1.0] }
print(a == b, a == c, a != c, [a, c].indexOf(c))
```

```text
true false true 1
```

A value has no identity: there is no way to ask whether two values are "the same one", because
two places never hold the same one.

## Changing a value

A value is its fields, so `const` covers the whole value: no field of a constant value can be
assigned (E0441). The same is true for a parameter (parameters are constants), for the variable
of `for (const p of points)`, and for a temporary (the result of a call, a copy handed out by a
method). To change a value, use a place that can change:

- a `let` variable: `let p = ...`, then `p.x = 5`;
- an element of an array: `points[0].x = 5`;
- a field of an object: `shape.center.x = 5`;
- a [`ref`](references.md): `for (ref p of points) { p.x += 1 }`, or a parameter
  `ref p: Point`.

```aevium
value class Point { declare { x: i32, y: i32 } }

function reset(ref p: Point) {
    p = Point { x: 0, y: 0 }
}

function setX(ref p: Point, x: i32) {
    p.x = x
}

let p = Point { x: 1, y: 1 }
p.x = 5
const points = [Point { x: 1, y: 1 }, Point { x: 2, y: 2 }, Point { x: 3, y: 3 }]
points[0].x = 10
for (ref q of points) {
    q.y += 1
}
reset(ref points[2])
setX(ref p, 7)
print(p, points)
```

```text
Point { x: 7, y: 1 } [Point { x: 10, y: 2 }, Point { x: 2, y: 3 }, Point { x: 0, y: 0 }]
```

A `ref` can also name a field inside a value: `ref px = points[1].x`. A field of a `let` variable
of a value type is followed again at each use, so after `ref vx = v.x`, assigning a whole new
value to `v` and then `vx += 1` changes the new `v`.

```aevium
value class Point { declare { x: i32, y: i32 } }

let v = Point { x: 1, y: 1 }
ref vx = v.x
v = Point { x: 30, y: 30 }
vx += 1
print(v)
```

```text
Point { x: 31, y: 30 }
```

## Methods

A method gets the value it is called on itself, not a copy, so a method may change `self`'s
fields. Called on a variable, an array element or a field, the change stays there. Called on a
temporary, the change is lost with the temporary.

```aevium
value class Point {
    declare {
        x: i32
        y: i32
    }

    function moveBy(dx: i32, dy: i32) {
        self.x += dx
        self.y += dy
    }
    function moved(dx: i32): Point {
        let copy = self
        copy.x += dx
        return copy
    }
}

let p = Point { x: 1, y: 1 }
p.moveBy(1, 1)
const points = [Point { x: 0, y: 0 }, Point { x: 5, y: 5 }]
points[1].moveBy(0, 5)
print(p, p.moved(10), points)
```

```text
Point { x: 2, y: 2 } Point { x: 12, y: 2 } [Point { x: 0, y: 0 }, Point { x: 5, y: 10 }]
```

Inside a method of a value type, `this` (or `self`) cannot be used inside a lambda (E0434): the
lambda could be called later, when the place the method was called on is gone. Copy it first:
`const me = this`.

A method that changes its value (it assigns to a field of `this`, takes a `ref` to one, or calls
such a method on `this`, however far down) cannot be called on a constant: a `const`, a
parameter, a loop variable, or a value inside one of those (E0441, since language 0.5; before,
the constant changed). Methods that only read work on constants as usual.

```aevium fails
value class Point {
    declare {
        x: i32
        y: i32
    }

    function moveBy(dx: i32) {
        self.x += dx
    }
}

const fixed = Point { x: 1, y: 1 }
fixed.moveBy(1)
```

```text
error[E0441]: cannot call `moveBy` on `fixed` because it is a constant
  --> main.av:13:7
   |
12 | const fixed = Point { x: 1, y: 1 }
   |       ----- `fixed` is declared as a constant here
13 | fixed.moveBy(1)
   |       ^^^^^^ `moveBy` changes the `Point` it is called on
   |
   = note: a value of a `value class` type is its fields: a constant of such a type cannot be changed at all, also not by its own methods
   = help: declare it with `let` to allow changes: `let fixed = ...`
```

## Values inside values and objects

A field of a value type can hold:

- numbers, booleans and strings;
- other value types, which are stored in place, as part of the value;
- references to ordinary things: arrays, maps, `class` objects, functions.

When a value is copied, its own fields are copied, including the values inside it. What a
reference field points to is *not* copied: both copies point to the same array or object.

```aevium
value class Point { declare { x: i32, y: i32 } }
value class Tag { declare { name: string, weights: number[], at: Point } }

let t = Tag { name: "a", weights: [1.0], at: Point { x: 0, y: 0 } }
let t2 = t
t2.name = "b"               // only t2
t2.at.x = 9                 // only t2: `at` is part of the value
t2.weights.push(2.0)        // the same array, seen through t too
print(t)
print(t2)
```

```text
Tag { name: "a", weights: [1.0, 2.0], at: Point { x: 0, y: 0 } }
Tag { name: "b", weights: [1.0, 2.0], at: Point { x: 9, y: 0 } }
```

A value can be a field of a `class` object. It is then part of that object, and its
fields are changed in place through the object: `shape.center.x = 40`.

```aevium
value class Point { declare { x: i32, y: i32 } }

class Shape {
    declare {
        name: string
        center: Point
    }

    constructor(name: string, center: Point) {
        self.name = name
        self.center = center
    }
}

const a = Point { x: 1, y: 2 }
const s = new Shape("box", a)
s.center.x = 40
let got = s.center          // a copy
got.y = -5
print(s.center, a, got)
```

```text
Point { x: 40, y: 2 } Point { x: 1, y: 2 } Point { x: 40, y: -5 }
```

## Arrays of values

A `Point[]` holds the points themselves. Through an index, a `ref` or a method call, an element is
changed in place. Everything that hands an element out gives a copy:

| Changes the element itself | Gives a copy |
|---|---|
| `points[i].x = 5` | `const p = points[i]` |
| `points[i].moveBy(1, 1)` | `for (const p of points)` |
| `for (ref p of points) { ... }` | `points.first()`, `last()`, `find(f)`, `pop()` |
| `f(ref points[i])` | `slice`, `copy`, `concat`, `filter`, `map` |
| | `m.values()` and `m.get(k)` of a map |

Functions passed to `map`, `filter`, `forEach` and the other array methods receive copies.

```aevium
value class Point { declare { x: i32, y: i32 } }

const points: Point[] = []
for (const i of 0..3) {
    points.push(Point { x: i32(i), y: 0 })
}
points[0].x = 10                    // the element itself
let copy = points[1]                // a copy
copy.x = -1
const firsts = points.slice(0, 1)   // copies
firsts[0].y = 99
for (ref p of points) {
    p.y += 1
}
print(points, copy, firsts)
print(points.includes(Point { x: 2, y: 1 }), points.map(p => p.x))
```

```text
[Point { x: 10, y: 1 }, Point { x: 1, y: 1 }, Point { x: 2, y: 1 }] Point { x: -1, y: 0 } [Point { x: 10, y: 99 }]
true [10, 1, 2]
```

## Maps, tuples, enums and generic types

Generic classes and functions, maps, tuples and enum values hold values too: a value is copied
in when it is stored, and copied out when it is read into a variable.

```aevium
value class Point { declare { x: i32, y: i32 } }

class Box<T> {
    declare {
        value: T
    }

    constructor(value: T) {
        self.value = value
    }
    function get(): T => self.value
}

enum Shape {
    Dot(at: Point),
    Nothing,
}

let p = Point { x: 1, y: 2 }
const box = new Box<Point>(p)
const places = new Map<string, Point>()
places.set("home", p)
const pair = (p, 5)
const dot = Shape.Dot(p)
p.x = 100                           // none of the copies change
print(box.get(), places.get("home"), pair, dot)
```

```text
Point { x: 1, y: 2 } Point { x: 1, y: 2 } (Point { x: 1, y: 2 }, 5) Shape.Dot(at: Point { x: 1, y: 2 })
```

A `value class` type itself cannot have type parameters (E0440): `Box<Point>` works, a generic
`value class Pair<T>` does not.

## Values and `null`

A value is never `null` unless its type says so: `Point || null` is allowed, and `null` checks
work as for any type ([null](null.md)).

```aevium
value class Point { declare { x: i32, y: i32 } }

const a = Point { x: 1, y: 2 }
let maybe: Point || null = null
print(maybe)
maybe = a
if (maybe != null) {
    maybe.x = 4                     // `maybe` holds its own copy
    print(maybe, a)
}
```

```text
null
Point { x: 4, y: 2 } Point { x: 1, y: 2 }
```

## `value` or `raw`?

Both kinds of type have no header, but they are for different jobs:

- **`value class`** is for ordinary data that should be copied and packed tightly: points,
  colors, records in big arrays. It works the same on every target.
- **`raw class`, `packed class` and `union class`** ([low level](low-level.md#raw-packed-and-union-types))
  are for memory whose layout is dictated from outside: hardware registers, file headers, kernel
  structures. Their objects are still references (assigning one shares it), they can sit at a
  given address with `Type.at(address)`, which needs native code, and they are not copied on
  assignment.

`Type.at`, `sizeOf` and `address()` are for `raw`, `packed` and `union` types only: on a value
type they are error E0310.

A value type can have **fixed-size array fields** of numbers or booleans (`c: u8[4]`), as `raw`
types can ([fixed-size arrays](low-level.md#fixed-size-arrays)), on every target: the elements are
part of the value, so they are copied with it and compared by `==`; a literal leaves the field out
(zeros) or gives all of its elements; `v.c[i]` reads and writes one element in place; `v.c = [...]`
copies an array of the same length in (another length is a panic); `v.c` as a value is a copy;
`push` and the other methods that change the length are error E0376. Printing and JSON show the
field as an array.

```aevium
value class Rgb {
    declare {
        name: string
        c: u8[3]
    }
}

let red = Rgb { name: "red", c: [255, 0, 0] }
let dark = red
dark.c[0] = 128
const zero = Rgb { name: "none" }
print(red, dark, zero, red == dark)
```

```text
Rgb { name: "red", c: [255, 0, 0] } Rgb { name: "red", c: [128, 0, 0] } Rgb { name: "none", c: [0, 0, 0] } false
```

## How values are stored

In native code (`-t native`) a value is a C struct stored in place, with no header:

- `Point { x: i32, y: i32 }` is 8 bytes, directly in the variable that holds it;
- a `Point[]` of 2 million points is one block of 16 MB, with the points side by side (an array of
  `class` objects would hold 2 million references to 2 million separate objects);
- a value inside an object or inside another value is part of it;
- a `Point || null` is a reference to a copy of the point.

On the interpreter, JavaScript and WebAssembly a value is an object, copied at the same points.
Programs behave identically on all of them; only the memory layout differs.

## Speed

Storing records in place matters for large arrays. Measured in native code on one machine, with
2 million records of three `i32` fields (12 bytes each):

| How the records are kept | Building the array | A loop that changes each record, then a loop that reads each |
|---|---|---|
| `value class`, `P[]` filled with `push` | 36 ms | 6 ms |
| `value class`, `P[]` with [`reserve(n)`](arrays.md#xsreservecapacity) first, then `push` | 20 ms | 6 ms |
| by hand: `mem.alloc` and a `raw` type placed with `R.at(address)` | 5 ms | 5 ms |
| `class`, `Q[]` (an array of references to separate objects) | 420 ms | 14 ms |

The loops over a value array run as fast as the hand-written version. Building it with `push`
alone costs more than filling memory that was reserved in one piece, because the array grows as
it goes and moves its values each time; `xs.reserve(n)` before the loop makes room once and
takes about half the time (39 to 50 ms without, 19 to 21 ms with).
Either way it is more than ten times faster than making 2 million separate objects.

## Targets

Value types work the same on the interpreter, JavaScript, WebAssembly, native code and the direct
x86 target (`-t x86`). On x86 a value is not stored in place: it is a small block of memory that
is copied wherever the other targets copy the value, so the program prints the same but values
cost more there.

## What is missing

Aevium has no ... yet:

- safety for a method of a value type that changes the size of the very array its value is in
  (for example, a method of `points[0]` that pushes to `points`): native code keeps working on the
  old storage. Do not do that;
- JSON for value types with sized number fields such as `i32`: `json.parse` into such a type is
  refused (E0372), as for any type with such fields; read the JSON as `any` and make the value
  from its fields. (Value types with `integer`, `number`, `boolean`, `string` and other
  readable fields work both ways: `json.parse` builds the value, `json.stringify` writes it.)
- values used as `any` (E0442), and `is` tests for a value type (E0379);
- value types that implement an interface, that a class extends, that have a constructor, or
  that have type parameters (E0440);
- values stored in place on the x86 target (they are copied blocks there).

## Common mistakes

**Changing a parameter.** A parameter is a constant, and a constant value cannot change at all
(E0441). Copy it into a `let`, or take it as `ref p: Point`:

```aevium fails
value class Point { declare { x: i32, y: i32 } }

function change(p: Point) {
    p.x = 5
}
```

```text
error[E0441]: cannot change a field of `p` because it is a constant
  --> main.av:4:5
   |
 3 | function change(p: Point) {
   |                 - `p` is a parameter, and parameters cannot be changed
 4 |     p.x = 5
   |     ^^^ assigned here
   |
   = note: a value of a `value class` type is its fields: a constant of such a type cannot be changed at all
   = help: copy it into a variable first (`let p2 = p`), or declare the parameter `ref p: Type` to change the caller's value
```

**Changing the loop variable of `for (const p of points)`.** It is a copy; write
`for (ref p of points)`:

```aevium fails
value class Point { declare { x: i32, y: i32 } }

const points = [Point { x: 1, y: 1 }]
for (const p of points) {
    p.y = 2
}
```

```text
error[E0441]: cannot change a field of `p` because it is a constant
  --> main.av:5:5
   |
 4 | for (const p of points) {
   |            - `p` is a copy of each element of `points` in turn
 5 |     p.y = 2
   |     ^^^ assigned here
   |
   = note: a value of a `value class` type is its fields: a constant of such a type cannot be changed at all
   = help: loop with `for (ref p of points)`: then `p` is the element itself
```

**Changing a copy handed out by a method.** The change would be lost (E0441):

```aevium fails
value class Point { declare { x: i32, y: i32 } }

const points = [Point { x: 1, y: 1 }]
points.first()!.x = 4
```

```text
error[E0441]: cannot change a field of a temporary value
  --> main.av:4:1
   |
 4 | points.first()!.x = 4
   | ^^^^^^^^^^^^^^^^^ the value this field belongs to is not stored anywhere
   |
   = note: a value of a `value class` type is a copy wherever it is not a variable, a field or an array element: the change would be lost
   = help: store the value in a variable first (`let v = ...`), change it there, and put it back where it belongs
```

**A value used as `any`.** An `any` refers to an object that records what it is; a value is only
its fields (E0442):

```aevium fails
value class Point { declare { x: i32, y: i32 } }

const p = Point { x: 1, y: 2 }
const anything: any = p
```

```text
error[E0442]: a `Point` cannot be used as `any`
  --> main.av:4:23
   |
 4 | const anything: any = p
   |                       ^ this is a value of a `value class` type
   |
   = note: an `any` refers to an object that records what it is; a value type is only its fields
   = help: pass the fields, or keep the value in a `class` object
```

**A value type that contains itself.** Every `Node` would hold another `Node`, without end
(E0440). Hold it as `Node || null` or in an array, which are references:

```aevium fails
value class Node { declare { value: integer, next: Node } }
```

```text
error[E0440]: a `value class` type cannot contain itself
  --> main.av:1:46
   |
 1 | value class Node { declare { value: integer, next: Node } }
   |                                              ^^^^ every `Node` would hold another `Node`, without end
   |
   = help: hold it as `Node || null` or in an array (`Node[]`): those are references
```

**A constructor.** A value is made with a field literal: a `constructor` in a `value class` is
error E0440. Give fields
default values, or write a `static` function that makes one:

```aevium fails
value class Size {
    declare {
        w: i32
        h: i32
    }

    constructor(w: i32) {
        self.w = w
        self.h = w
    }
}
```

```text
error[E0440]: a `value class` type cannot have a constructor
  --> main.av:7:5
   |
 7 |     constructor(w: i32) {
   |     ^^^^^^^^^^^ a value is made with a field literal
   |
   = help: write `Size { field: value, ... }`, give fields default values, or add a `static` function that makes one
```

See also: [references](references.md), [objects and `class`](objects-and-define.md),
[low level](low-level.md), [arrays](arrays.md).
