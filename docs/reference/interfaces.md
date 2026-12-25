# Interfaces

> **In short.** An `interface` lists methods (and fields) that a type must have:
> `interface HasArea { area(): number }`. Any class that has them *fits* the
> interface, with nothing declared, and can be used where the interface is expected: a parameter
> `s: HasArea`, an array `HasArea[]`. An interface can also give a method a default body; types
> that want it say `implements`. In strict mode every type must name its interfaces.

**On this page**

- [Declaring an interface](#declaring-an-interface)
- [Fitting an interface](#fitting-an-interface)
- [Fields in interfaces](#fields-in-interfaces)
- [Default methods](#default-methods)
- [`implements` and strict mode](#implements-and-strict-mode)
- [Interfaces that extend interfaces](#interfaces-that-extend-interfaces)
- [Interfaces as limits on generics](#interfaces-as-limits-on-generics)
- [Operators in interfaces](#operators-in-interfaces)
- [Testing for an interface with `is`](#testing-for-an-interface-with-is)
- [What interfaces cannot do yet](#what-interfaces-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Declaring an interface

```aevium
interface Shape {
    function area(): number
    function describe(): string
}
print("declared")
```

```text
declared
```

Each member is a method signature (`name(parameters): result`, the word `function` is optional)
or a field (`name: type`), one per line or separated by `;` / `,`. The interface itself has no
fields of its own and cannot be made with `new` or a literal; it is only a type.

## Fitting an interface

A type fits an interface when it has every listed method, with the same parameter and result
types, and every listed field. No declaration is needed (outside strict mode): this is called
*structural* typing.

```aevium
interface HasArea {
    function area(): number
}

class Square {
    declare {
        side: number
    }

    function area(): number => self.side * self.side
}

class Circle {
    declare {
        r: number
    }

    function area(): number => 3.14159 * self.r * self.r
}

function total(shapes: HasArea[]): number {
    let sum = 0.0
    for (const s of shapes) {
        sum += s.area()
    }
    return sum
}

print(total([Square { side: 2.0 }, Circle { r: 1.0 }]))
```

```text
7.14159
```

Through an interface type, only the interface's members can be used: `s.side` is an error when
`s: HasArea`, even if the object is a `Square`. To get at the object's own members, test its type
with [`is`](type-tests.md) (for classes).

## Fields in interfaces

An interface can ask for fields too. A type fits when it has a field of that name and type.

```aevium
interface Named {
    name: string
}

class Dog {
    declare {
        name: string
        breed: string
    }
}
class City { declare { name: string, people: integer } }

function hello(n: Named): string => `hello, ${n.name}`
print(hello(Dog { name: "Rex", breed: "lab" }), hello(City { name: "Oslo", people: 700000 }))
```

```text
hello, Rex hello, Oslo
```

## Default methods

A method in an interface can have a body. Types that declare the interface (`class X implements
Named`, or `enum X implements Named { ... }`) get that method without writing it, and may still write
their own. Inside the default body, `this` is the object, and only the interface's members can be
used.

```aevium
interface Greeter {
    name: string
    function shout(): string
    function greet(): string => `hi, ${self.name}`
}

class Person implements Greeter {
    declare {
        name: string
    }

    function shout(): string => self.name.toUpperCase()
}

class Robot implements Greeter {
    declare {
        name: string
    }

    function shout(): string => "BEEP"
    function greet(): string => "greetings, human"
}

function welcome(g: Greeter) {
    print(g.greet(), g.shout())
}
welcome(Person { name: "Ada" })
welcome(Robot { name: "R2" })
print(Person { name: "Bob" }.greet())
```

```text
hi, Ada ADA
greetings, human BEEP
hi, Bob
```

A type that does **not** declare the interface does not get the default methods, so it must write
them itself to fit (error E0301, "`P` is missing: greet(): string", otherwise).

## `implements` and strict mode

`class Square implements HasArea, Named { ... }` and `enum Circle implements HasArea { ... }` say that a
type fits the interfaces. The compiler then checks it where the type is declared (error E0367 if
something is missing), and the type gets the interfaces' default methods.

In [strict mode](projects-and-settings.md) (`"use strict"`), a type fits an interface **only**
when it says so; the compiler's message then tells you how to declare it.

## Interfaces that extend interfaces

`interface Pet extends Named, Aged { ... }` asks for everything that `Named` and `Aged` ask for,
and for its own members: their methods, fields and default methods become part of `Pet`. A
`Pet` value can be used where a `Named` is expected, because whatever fits `Pet` fits `Named`.

```aevium
interface Named {
    function name(): string
}
interface Pet extends Named {
    function sound(): string
    function intro(): string => `${self.name()} says ${self.sound()}`
}
class Dog implements Pet {
    constructor() {}
    function name(): string => "Rex"
    function sound(): string => "woof"
}
function greet(n: Named): string => `hello, ${n.name()}`
const p: Pet = new Dog()
print(p.intro(), greet(p))
```

```text
Rex says woof hello, Rex
```

An interface that leads back to itself through `extends` is error E0397; extending something
that is not an interface is error E0202.

## Interfaces as limits on generics

`<T extends HasArea>` says that a type parameter must fit the interface. Inside the function, `T`'s
values can use the interface's methods; the result keeps the caller's own type ([generics](generics.md)).

```aevium
interface HasArea {
    function area(): number
}
class Square {
    declare {
        side: number
    }

    function area(): number => self.side * self.side
}

function biggest<T extends HasArea>(xs: T[]): T {
    let best = xs[0]
    for (const x of xs) {
        if (x.area() > best.area()) {
            best = x
        }
    }
    return best
}

const winner = biggest([Square { side: 1.0 }, Square { side: 3.0 }])
print(winner.side)
```

```text
3.0
```

## Operators in interfaces

An interface may ask for operators (language 0.6): `operator +(other: Self): Self`,
`operator <(other: Self): boolean`, `operator -(): Self`, ... `Self` is the type that fits the
interface (also usable in its other lines). A type fits when it writes those operators
([operators](objects-and-define.md#operators-of-your-own-operator)); the number types fit an interface that asks only for operators they
have (`+ - * / %`, unary `-`, `<`, `==`). A type parameter limited to such an interface can use
the operators: see [generics](generics.md#what-a-generic-function-can-do-with-t).

```aevium
interface Ordered {
    operator <(other: Self): boolean
}
function largest<T extends Ordered>(xs: T[]): T {
    let best = xs[0]
    for (const x of xs) {
        if (x > best) {
            best = x
        }
    }
    best
}
print(largest([3, 9, 4]), largest([1.5, -2.0]))
```

```text
9 1.5
```

## Testing for an interface with `is`

`x is HasArea` is true when the value's class or enum fits
the interface, by the same rule as storing an `any` in a variable of that type (`const h: HasArea =
v`), so the two never disagree; it is false for `null`, numbers, strings, arrays and Maps. Where
the test holds, `x` is a `HasArea` (and in the other branch of a union, the members that are not
one). When the value's type already fits, only `null` is tested. TypeScript has no such test (its
interfaces are gone when the program runs); here it goes by shape, as assignment does.

```aevium
interface HasArea {
    function area(): number
}
class Square {
    declare {
        side: number
    }
    function area(): number => this.side * this.side
}
function describe(v: any): string {
    if (v is HasArea) {
        return "area " + string(v.area())
    }
    return "no area"
}
print(describe(Square { side: 2.0 }), describe("text"), describe(null))
```

```text
area 4.0 no area no area
```

A generic interface with its type arguments cannot be tested: an object records its class, not
the type arguments (test for the class instead). For the same reason `x is Sized` is refused while
a generic class (`Bag<T>`) fits `Sized` by its names.

```aevium fails
interface Container<T> {
    function get(): T
}
const v: any = 1
print(v is Container<integer>)
```

```text
error[E0379]: cannot test for `Container<integer>` with `is`
  --> main.av:5:12
   |
 5 | print(v is Container<integer>)
   |            ^^^^^^^^^^^^^^^^^^ `Container<integer>` is a generic interface with its type arguments (or `A & B`), and an object records its class, not the type arguments
   |
   = help: test for the class (`x is Box`), or for each interface of `A & B` (`x is A && x is B`)
```

## What interfaces cannot do yet

Aevium has no ... yet: static members in interfaces; strings and arrays fitting your interfaces (numbers fit interfaces of operators only).

## Common mistakes

**A type that does not have everything.**

```aevium fails
interface HasArea {
    function area(): number
}
class Label {
    declare {
        text: string
    }
}
function show(s: HasArea) {
    print(s.area())
}
show(Label { text: "x" })
```

```text
error[E0301]: mismatched types
  --> main.av:12:6
   |
 9 | function show(s: HasArea) {
   |               - parameter `s` is declared here
...
12 | show(Label { text: "x" })
   |      ^^^^^^^^^^^^^^^^^^^ expected `HasArea`, found `Label`
   |
   = note: `Label` is missing: area(): number
```

See also: [classes](classes.md), [objects](objects-and-define.md), [generics](generics.md).
