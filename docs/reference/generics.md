# Generics

> **In short.** A *generic* function or type works for many types at once. Its *type parameters*
> are written in angle brackets: `function last<T>(xs: T[]): T` works for `integer[]`,
> `string[]` and every other array. The compiler works out what `T` is at each use from the
> values given. `<T extends HasArea>` limits `T` to types that fit an interface. `class` and
> `enum` can be generic too.

**On this page**

- [Generic functions](#generic-functions)
- [How type parameters are worked out](#how-type-parameters-are-worked-out)
- [What a generic function can do with `T`](#what-a-generic-function-can-do-with-t)
- [Limits: `<T extends Interface>`](#limits-t-extends-interface)
- [Generic interfaces](#generic-interfaces)
- [Constant parameters](#constant-parameters-const-n)
- [Generic types](#generic-types)
- [What generics cannot do yet](#what-generics-cannot-do-yet)
- [Common mistakes](#common-mistakes)

## Generic functions

```aevium
function last<T>(xs: T[], fallback: T): T => if (xs.length > 0) { xs[xs.length - 1] } else { fallback }
function pair<A, B>(a: A, b: B): (A, B) => (a, b)
function firstOrNull<T>(xs: T[]): T || null => xs.first()

print(last([1, 2, 3], 0), last(["a"], ""), pair(1, "one"))
print(firstOrNull([true]), firstOrNull(["x", "y"]))
```

```text
3 a (1, "one")
true x
```

Type parameter names are usually one capital letter (`T`, `A`, `K`, `V`), but any name works.
Several are separated by commas.

## How type parameters are worked out

At each call, the compiler looks at the arguments and finds the types that make them fit:
`last([1, 2, 3], 0)` has `T = integer`. Every use of `T` in the same call must agree:
`last([1, 2], "x")` is an error. The result type follows: `last(["a"], "")` is a `string`.

When the arguments do not say (a parameter-less function, or an empty array), give the type
where the result goes, or the compiler asks for it (error E0368):

```aevium
function emptyList<T>(): T[] => []
const names: string[] = emptyList()
names.push("Ada")
print(names)
```

```text
["Ada"]
```

Or write the type arguments at the call, in `< >` right after the name, before `(`: for a
function `emptyList<string>()`, a static method `Box.of<string>(x)`, a method
`b.map_to<string>(f)`, and with `new`: `new Box<integer>(1)`, `new Map<string, integer>()`.
There must be one for each type parameter (E0369).

```aevium
function emptyList<T>(): T[] => []
function pairOf<A, B>(a: A, b: B): (A, B) => (a, b)
const names = emptyList<string>()
names.push("Ada")
const counts = new Map<string, integer>()
counts.set("Ada", 1)
print(names, pairOf<integer, string>(1, "one"), counts)
```

```text
["Ada"] (1, "one") Map { "Ada" => 1 }
```

Type arguments are written tight: `<` right after the name and `(` right after `>`, with no space
between. Written with spaces, `<` and `>` are comparisons: `print(a < b, c > (d))` prints two
booleans.

## What a generic function can do with `T`

Inside the function, the compiler does not know what `T` will be, so it allows only what works
for every type: store values, pass them on, put them in arrays, compare them with `==`, print
them. Arithmetic, `<`, and methods are not allowed on a plain `T`:

```aevium fails
function add<T>(a: T, b: T): T => a + b
```

```text
error[E0304]: cannot apply `+` to `T` and `T`
  --> main.av:1:35
   |
 1 | function add<T>(a: T, b: T): T => a + b
   |                                   ^^^^^ invalid operands
   |                                   - this is a `T`
   |                                       - this is a `T`
```

To call methods on `T`'s values, limit `T` to an interface (next section), or pass in a function
that does the work: `function total<T>(xs: T[], value: (T) => number): number`.

For arithmetic and comparisons, limit `T` to an interface with `operator` lines (language 0.6;
`Self` is the type that fits it). The number types (`integer`, `number`, `u8` ... `f32`) have
`+ - * / %`, unary `-` and the comparisons, so they fit such an interface by themselves, and so
does any type that writes the operators:

```aevium
interface Addable {
    operator +(other: Self): Self
}
class Money {
    declare {
        cents: integer
    }

    operator +(o: Money): Money => Money { cents: self.cents + o.cents }
}

function sum<T extends Addable>(xs: T[], zero: T): T {
    let total = zero
    for (const x of xs) {
        total += x
    }
    return total
}

print(sum([1, 2, 3], 0), sum([0.5, 0.25], 0.0), sum([Money { cents: 5 }], Money { cents: 1 }).cents)
```

```text
6 0.75 6
```

Each operator does what it does for the type the caller chose: `7 / 2` is `3` for `integer` and
`3.5` for `number`, a `u8` wraps around, `Money` uses its own `operator +`. `>`, `<=`, `>=` come
from `operator <`, `!=` from `operator ==`, `v += w` from `operator +`.

For numbers there is a built-in interface, `Numeric`: `+ - * / %`, unary `-`, the comparisons and
`==`. Only the number types fit it (`integer`, `number`, `u8` ... `f32`, `usize`), so a whole-number
literal is a `T` too: `let sum: T = 0`. The same works in the methods of a generic class and in
generic methods; an object of `Stats<integer>` carries the operators of `integer` with it:

```aevium
function total<T extends Numeric>(xs: T[]): T {
    let sum: T = 0
    for (const x of xs) {
        sum += x
    }
    return sum
}

class Stats<T extends Numeric> {
    declare {
        values: T[]
    }

    function largest(): T {
        let best = this.values[0]
        for (const v of this.values) {
            if (v > best) {
                best = v
            }
        }
        return best
    }
    function scaled(by: T): T[] => this.values.map((v) => v * by)
}

const ints = Stats { values: [3, 9, 4] }
print(total([1, 2, 3]), total([0.5, 0.25]), ints.largest(), ints.scaled(2), ints)
```

```text
6 0.75 9 [6, 18, 8] Stats { values: [3, 9, 4] }
```

A static method has no object to take the operators from: there, operators on the class's type
parameter are E0964 (write a top-level generic function instead). A fractional literal
(`0.5`) is not a `T`, since `T` may be `integer`.

## Limits: `<T extends Interface>`

`<T extends HasArea>` (as in TypeScript; `<T: HasArea>` is the spelling before language 0.7) accepts only types that fit the interface `HasArea`, and lets the function use its
methods. Unlike a parameter of type `HasArea`, the result keeps the caller's type.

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

print(biggest([Square { side: 1.0 }, Square { side: 3.0 }]).side)
```

```text
3.0
```

`biggest([1, 2])` is error E0367: `` `integer` does not fit `HasArea` ``.

Several limits are joined with `&` (as in TypeScript): `<T extends HasArea & Named>` takes the types
that fit both, and `T` has the members of both.

## Generic interfaces

An interface can have type parameters, as in TypeScript: `Comparable<Money>` is the interface with
`Money` put in for `T`. A class implements it with its types (`implements Comparable<Money>`), or
with its own type parameter (`class Stack<T> implements Container<T>`: a `Stack<integer>` is a
`Container<integer>`). A limit may name the type parameter it limits (`T extends Comparable<T>`).

```aevium
interface Comparable<T> {
    function compareTo(other: T): integer
}
class Money implements Comparable<Money> {
    declare {
        cents: integer
    }
    function compareTo(other: Money): integer => this.cents - other.cents
}

function maxOf<T extends Comparable<T>>(xs: T[]): T {
    let best = xs[0]
    for (const x of xs) {
        if (x.compareTo(best) > 0) {
            best = x
        }
    }
    return best
}

print(maxOf([Money { cents: 5 }, Money { cents: 9 }, Money { cents: 2 }]).cents)
```

```text
9
```

Default methods, `extends` between generic interfaces and `operator` lines work as in other
interfaces. `Comparable` without its types is error E0369.

Generic code can hold values of a generic interface written with its own type parameters: a
parameter, a result, a field, a variable, an array or `Map` of them, `Container<T> || null`. In each
use of the code the interface is the one with the types put in (`Container<integer>` in
`first<integer>`), and a call works `T` out from the value it is given: a `Container<integer>`, a
`Box<string>` of a class that implements `Container<T>`, or a class that implements one copy of it.

```aevium
interface Container<T> {
    function get(): T
}
class Box<T> implements Container<T> {
    declare {
        v: T
    }
    function get(): T => this.v
}
class Holder<T> {
    declare {
        c: Container<T>
    }
    function view(): Container<T> => this.c
}

function first<T>(c: Container<T>): T => c.get()

const b: Container<integer> = Box { v: 4 }
const h: Holder<integer> = Holder { c: b }
print(first(b), first(Box { v: "s" }), h.view().get())
```

```text
4 s 4
```

## Constant parameters: `<const N>`

A function or class can take a whole number known when the program is compiled: `const N` among its
type parameters. Inside, `N` is a constant: in code, as the size of an array type (`integer[N]`), in
`staticAssert`. The number is written at the call (`first<string, 2>(xs)`, `Ring<integer, 3>`, also a
top-level `const` of the file), or comes from an array the call gives where a parameter is `T[N]`: an
array literal, or a variable or parameter declared with a size (`let a: u8[4] = ...`). The compiler
makes a copy of the function or class for each number.

```aevium
function sumAll<const N>(a: integer[N]): integer {
    staticAssert(N > 0)
    let s = 0
    for (const i of 0..N) {
        s += a[i]
    }
    return s
}

print(sumAll([1, 2, 3]))
```

```text
6
```

A method can take a constant parameter too (`function zeros<const N>(): integer[N]` inside a class,
also `static`), alone or next to the class's own (`class Ring<const CAP>` with `room<const EXTRA>()`).
The number is written at the call (`grid.zeros<3>()`, `Grid.width<9>()`) or comes from an array
argument, as for a function. The compiler makes a copy of the method for each number, in every
class that has a method of that name, so a method that overrides another one still overrides it.
An `abstract` method may take one too: its copies are abstract, and the copies in the classes that
write it override them. Methods of one name may take different numbers of type parameters in
different classes (`make<const N>` here, `make<const N, const M>` there): a call then writes its
type arguments (`b.make<2, 5>()`), whose number says which; those with as many type parameters must
have the constants in the same places (E0369). An `extern` function cannot take a constant
parameter (E0369: its code is outside Aevium; take the number as an ordinary parameter). A call without written numbers whose arguments do not
show them is E0368, unless a method of that name without constants exists (then the call is left
to that one).

A fixed-size array type outside a `raw` object (`integer[4]` for a variable, parameter or result) is an
ordinary array, made with that many elements by `[]`; its size is not checked after that.

## Generic types

`class` and `enum` take type parameters the same way. The parameters are worked out from
the field values or constructor arguments; to choose them, write the type on the variable.

```aevium
class Pair<A, B> {
    declare {
        first: A
        second: B
    }
}

class Stack<T> {
    declare {
        items: T[]
    }

    constructor() {
        self.items = []
    }
    function push(x: T) {
        self.items.push(x)
    }
    function pop(): T || null => if (self.items.isEmpty()) { null } else { self.items.pop() }
}

enum Maybe<T> {
    Some(value: T),
    Nothing,
}

const p = Pair { first: 1, second: "one" }
const s: Stack<string> = new Stack()
s.push("a")
s.push("b")
const m: Maybe<integer> = Maybe.Some(3)
print(p, s.pop(), s.pop(), s.pop(), m, Maybe.Some("x"))
```

```text
Pair { first: 1, second: "one" } b a null Maybe.Some(value: 3) Maybe.Some(value: "x")
```

The built-in `T[]`, `Map<K, V>` and `Set<T>` are generic types too.

A class's type parameters can have limits too (`class Shelf<T extends Named>`: every `Shelf<X>` needs
an `X` that fits `Named`), and a class can extend a generic class: `class Labeled<T> extends
Box<T>`, `class Counter extends Box<integer>` ([generic parents](classes.md#generic-parents)).

## What generics cannot do yet

Aevium has no ... yet: type arguments on a function value (`const f = id<integer>`); generic code that calls itself with a bigger type (`f<T>` calling `f<T[]>`, E0355);
default type parameters; testing a generic type with `is`.

## Common mistakes

**Nothing to work `T` out from.**

```aevium fails
function make<T>(): T[] => []
const xs = make()
```

```text
error[E0368]: cannot work out `T` for this call
  --> main.av:2:12
   |
 2 | const xs = make()
   |            ^^^^^^ the arguments don't say what it should be
   |
   = help: add a type annotation where the result is used, e.g. `const x: integer[] = ...`
```

See also: [interfaces](interfaces.md), [functions](functions.md), [types](types.md).
