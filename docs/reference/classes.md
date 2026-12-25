# Classes

> **In short.** A `class` declares a type with its fields, a `constructor` and its methods in one
> block. `new Account("Ada")` runs the constructor; `Account { owner: "Ada", balance: 0.0 }`
> makes an object from its fields directly. Inside methods, `self` (or `this`) is the object. `static`
> members belong to the class itself. `class Savings extends Account` makes a class that has
> everything `Account` has and can add to it or replace methods; `super` reaches the parent's
> version. Fields can have default values (`count: integer = 0`); members can be `private`,
> fields `readonly`; `get` / `set` make methods that look like a field; an `abstract class`
> leaves methods for the classes that extend it; `override` checks that a method replaces one.

**On this page**

- [A first class](#a-first-class)
- [Fields](#fields)
- [Default values](#default-values)
- [Constructors](#constructors)
- [Methods and `self`](#methods-and-self)
- [Static fields and methods](#static-fields-and-methods)
- [`private` and `public`](#private-and-public)
- [`protected`](#protected)
- [`readonly` fields](#readonly-fields)
- [Getters and setters](#getters-and-setters)
- [The order of the words before a member](#the-order-of-the-words-before-a-member)
- [Inheritance: `extends`](#inheritance-extends)
- [Replacing methods and `super`](#replacing-methods-and-super)
- [`override`](#override)
- [Abstract classes and methods](#abstract-classes-and-methods)
- [Using a child where a parent is expected](#using-a-child-where-a-parent-is-expected)
- [Interfaces and `implements`](#interfaces-and-implements)
- [Strict mode: `implements`](#strict-mode-implements)
- [Generic classes](#generic-classes) ([generic parents](#generic-parents))
- [Comparing objects](#comparing-objects)
- [What classes cannot do yet](#what-classes-cannot-do-yet)
- [Common mistakes](#common-mistakes)

Everything on the [objects](objects-and-define.md) page holds for objects of classes too: they are
shared, not copied; they print with their type name and fields, or with their `toString()`;
`operator` methods work the same ([operators of your own](objects-and-define.md#operators-of-your-own-operator)).
`==` on class objects asks "the same object?" ([comparing objects](#comparing-objects)).

## A first class

```aevium
class Account {
    declare {
        owner: string
        balance: number
    }

    constructor(owner: string) {
        self.owner = owner
        self.balance = 0.0
    }

    function deposit(amount: number) {
        self.balance += amount
    }

    function describe(): string => `${self.owner}: ${self.balance}`
}

const acct = new Account("Ada")
acct.deposit(50.0)
acct.deposit(25.5)
print(acct.describe())
print(acct)
```

```text
Ada: 75.5
Account { owner: "Ada", balance: 75.5 }
```

## Fields

Every field of a class, `static` ones too, is declared in one `declare { ... }` block at the top
of the class (language 0.7; a field outside it is error E0131, a second or later `declare`
block E0132): `name: type`, one per line (or separated by commas), with an optional default
value ([below](#default-values)). Words before a field can make it
[`private`](#private-and-public) or [`readonly`](#readonly-fields). A class with only a `declare`
block is a data class ([objects](objects-and-define.md)).

## Default values

`name: type = value` gives a field a default value. An object made without that field gets it:
a field literal that leaves the field out, and every constructor, which sets the defaults first
(after a `super(...)` that starts it, so the parent's fields are set first). The value is worked
out again for each object, so two objects never share a default `[]`. A field without a default
must be given, as before (E0311 in a literal, E0361 in a constructor).

```aevium
class Order {
    declare {
        id: integer
        items: string[] = []
        status: string = "new"
    }

    constructor(id: integer) {
        self.id = id
    }
}

const a = new Order(1)
const b = Order { id: 2, status: "paid" }
a.items.push("tea")
print(a, b)
```

```text
Order { id: 1, items: ["tea"], status: "new" } Order { id: 2, items: [], status: "paid" }
```

- The value can be any expression of the field's type (E0301 otherwise), including calls; it can
  use top-level names of the file and static members of the class, but not `this`.
- Defaults are evaluated after the fields that are written, in the order the fields are declared.
- A class that extends another gets the parent's defaults too; a class without a constructor of
  its own runs the parent's constructor, then its own defaults.
- A generic class can have them: `items: T[] = []` takes the type of the field.
- `json.parse` into a typed variable uses them for the fields the JSON leaves out.

## Constructors

A `constructor(...)` runs when an object is made with `new ClassName(arguments)`. It must give
every field without a default value a value (error E0361 otherwise). It returns nothing; `new`
gives back the object.

```aevium fails
class Account {
    declare {
        owner: string
        balance: number
    }

    constructor(owner: string) {
        self.owner = owner
    }
}
```

```text
error[E0361]: constructor does not set `balance`
  --> main.av:7:5
   |
 7 |     constructor(owner: string) {
   |     ^^^^^^^^^^^ every field must be given a value here
   |
   = help: add `self.balance = ...` to the constructor
```

- A class has at most one constructor (a second one is error E0203). For several ways to make
  objects, add [static methods](#static-fields-and-methods) such as `Account.empty()`.
- Constructor parameters can have default values and be passed by name, like any function
  parameters ([functions](functions.md#default-values)).
- A class without a constructor is made with `new Name()` (the same as `Name { }`): every field
  takes its default, and a field with no default that is not optional is error E0311, naming
  the field. `new Name(1)` with arguments has nothing to call (error E0360).
- Optional fields: `declare { nickname?: string }` is `nickname: string || null = null`.
- **Field literals skip the constructor.** `Account { owner: "Ada", balance: 5.0 }` makes an
  object directly from its fields even when the class has a constructor; whatever the constructor
  would have checked or printed is skipped.

```aevium
class Temperature {
    declare {
        celsius: number
    }

    constructor(celsius: number, unit: string = "C") {
        self.celsius = if (unit == "F") { (celsius - 32.0) * 5.0 / 9.0 } else { celsius }
    }
}
print(new Temperature(21.0).celsius, new Temperature(212.0, unit: "F").celsius)
print(Temperature { celsius: 5.0 })
```

```text
21.0 100.0
Temperature { celsius: 5.0 }
```

## Methods and `self`

A method is a function declared inside the class (the word `function` before it is optional).
Inside it, `self` is the object the method was called on; fields and other methods are reached
through it (`self.balance`, `self.describe()`). `this` means the same (as in JavaScript); this
documentation writes `self`. A bare field name is error E0201, whose help says to use `self`.

- A method that gives back a value says its type after `:` (`describe(): string`). Without one, it
  gives back nothing.
- Short methods can use `=>` and an expression, as in `describe()` above.
- A method is called with parentheses: `acct.describe()`. `acct.describe` without them is error
  E0310 ("`describe` is a method; call it with `describe()`"). To pass a method as a value, wrap
  it in a lambda: `() => acct.describe()`.
- Methods can call each other in any order, and can be recursive.

## Static fields and methods

`static` makes a member belong to the class itself rather than to each object. It is used through
the class name.

- A **static field** holds one value shared by the whole program: `static count: integer = 0`.
  It must have a starting value (error E0119 otherwise). Read and change it as
  `ClassName.field`.
- A **static method** has no `this`; call it as `ClassName.method(...)`. Typical uses: other ways
  to make objects, and helpers that belong with the class.

```aevium
class Ticket {
    declare {
        number: integer
        static issued: integer = 0
    }

    constructor() {
        Ticket.issued += 1
        self.number = Ticket.issued
    }

    static function batch(n: integer): Ticket[] {
        const out: Ticket[] = []
        for (const i of 0..n) {
            out.push(new Ticket())
        }
        return out
    }
}

const first = new Ticket()
const more = Ticket.batch(3)
print(first.number, more.map(t => t.number), Ticket.issued)
```

```text
1 [2, 3, 4] 4
```

## `private` and `public`

Members are public: any code can use them. `private` before a field, method, getter, setter,
static member or the constructor says that only the **code of the type itself** may use it: what
is written inside its `class` (or, for an enum, its `enum` body). Everything else gets error
E0381, also a class that extends it. `public` may be written and changes nothing.

```aevium
class Wallet {
    declare {
        private coins: integer = 0
        private static made: integer = 0
    }

    private constructor() {
        Wallet.made += 1
    }
    static function open(): Wallet => new Wallet() // inside the class: the private constructor is fine

    public function add(n: integer) {
        self.check(n)
        self.coins += n
    }
    private function check(n: integer) {
        if (n <= 0) {
            throw new Error("add at least one coin")
        }
    }
    // The class's code may use the private members of another object of the class.
    function richer(other: Wallet): boolean => self.coins > other.coins
    get total(): integer => self.coins
}

const w = Wallet.open()
w.add(3)
print(w.total, w.richer(Wallet.open()), w)
```

```text
3 true Wallet { coins: 3 }
```

```aevium fails
class Wallet {
    declare {
        private coins: integer = 0
    }
}
const w = Wallet {}
print(w.coins)
```

```text
error[E0381]: the field `coins` is private to `Wallet`
  --> main.av:7:9
   |
 3 |         private coins: integer = 0
   |                 ----- declared `private` here
...
 7 | print(w.coins)
   |         ^^^^^ this code is not part of `Wallet`
   |
   = help: to let other code read it, give `Wallet` a method or a getter (`get coins(): Type => self.coins`), or remove `private`
```

- **Classes that extend it.** A child class inherits the private members, and the parent's
  methods it inherits keep using them, but the child's own code cannot (for that, write
  [`protected`](#protected)).
  A child cannot declare a method with the name of a private method of its parent either: the
  parent's code calls its own version, and a replacement would be called instead (E0381).
- **Field literals** may not name a private field outside the type (`Wallet { coins: 5 }`), but
  may leave it out when it has a default value.
- **Interfaces:** a private method or field does not count when deciding whether a type fits an
  interface.
- **Printing** shows private fields like the others (`print`, `string`, `json.stringify`): `private`
  is about which code may use a member, not about hiding data.

### `protected`

`protected` (language 0.6) is between the two: the member may be used by the code of the type
and by the code of every type that extends it (directly or further down), and by nothing else.
It is written where `private` is, on fields, methods, getters, setters, static members and
constructors. A child class may replace a protected method (`protected override function ...`).

```aevium
class Shape {
    declare {
        protected name: string = "shape"
    }

    protected function label(): string => `<${self.name}>`
}
class Square extends Shape {
    declare {
        side: number
    }

    constructor(side: number) {
        self.side = side
    }
    function describe(): string {
        self.name = "square"
        return `${self.label()} ${self.side}`
    }
}
print(new Square(2.0).describe())
```

```text
<square> 2.0
```

Other code gets error E0962:

```aevium fails
class Shape {
    declare {
        protected name: string = "shape"
    }

    constructor() {}
}
print(new Shape().name)
```

```text
error[E0962]: the field `name` is protected in `Shape`
  --> main.av:8:19
   |
 3 |         protected name: string = "shape"
   |                   ---- declared `protected` here
...
 8 | print(new Shape().name)
   |                   ^^^^ this code is not part of `Shape` or of a type that extends it
   |
   = note: a `protected` member is for the code of its type and of the types that extend it
   = help: to let other code read it, give `Shape` a method or a getter (`get name(): Type => self.name`), or remove `protected`
```

As with `private`, a protected member does not count when deciding whether a type fits an
interface. `protected` is a word only before a member; elsewhere it can be a name.

## `readonly` fields

A `readonly` field gets its value when the object is made, in a constructor of its class, from its
default value or in a field literal, and cannot be assigned afterwards (error E0382). A
`static readonly` field keeps the value it is declared with. What the field holds can still
change: `readonly tags: string[]` always holds the same array, but `push` adds to it.

```aevium
class User {
    declare {
        readonly id: integer
        readonly roles: string[] = []
        static readonly ADMIN: string = "admin"
    }

    constructor(id: integer) {
        self.id = id
    }
}

const u = new User(7)
u.roles.push(User.ADMIN)
print(u, User { id: 8 })
```

```text
User { id: 7, roles: ["admin"] } User { id: 8, roles: [] }
```

```aevium fails
class User {
    declare {
        readonly id: integer
    }

    constructor(id: integer) {
        self.id = id
    }
    function reset() {
        self.id = 0
    }
}
```

```text
error[E0382]: cannot assign to `id`: it is `readonly`
  --> main.av:10:9
   |
 3 |         readonly id: integer
   |                  -- declared `readonly` here
...
10 |         self.id = 0
   |         ^^^^^^^ assigned here
   |
   = help: a `readonly` field gets its value when the object is made: in a constructor of `User`, from its default value, or in a field literal (`User { id: ... }`); for a field that changes, leave out `readonly`
```

The constructors of a class that extends `User` cannot set `id` either: they pass it to
`super(...)`.

## Getters and setters

`get name(): Type` declares a method that is used like a field: `obj.name` calls it. `set
name(value: Type)` declares one that is called by `obj.name = v`; `obj.name += v` calls the getter
and then the setter, working out `obj` once. Inside, they are ordinary methods.

```aevium
class Temperature {
    declare {
        private celsius: number = 0.0
    }

    get fahrenheit(): number => self.celsius * 9.0 / 5.0 + 32.0
    set fahrenheit(f: number) {
        self.celsius = (f - 32.0) * 5.0 / 9.0
    }
    get kelvin(): number => self.celsius + 273.15
}

const t = Temperature {}
t.fahrenheit = 212.0
t.fahrenheit += 18.0
print(t.fahrenheit, t.kelvin, t)
```

```text
230.0 383.15 Temperature { celsius: 110.0 }
```

- A getter takes no parameters and says its result type; a setter takes exactly one parameter
  and gives back nothing (E0386 otherwise).
- A property with only a getter cannot be assigned, and one with only a setter cannot be read
  (E0386).
- A name is a field or a getter/setter pair, not both (E0203); a common pattern is a private field
  `_size` behind `get size()`.
- Getters and setters can be `private`, can be replaced in a class that extends it (with
  `override` if wanted), can be `abstract`, and can be written in an `enum` body.
  `obj?.name` works with a getter as with a field.
- `static get name()` / `static set name(v)` make a property of the class itself: `Type.name`
  reads it, `Type.name = v` (and `+=`) sets it.

```aevium
class Counter {
    declare {
        private static total: integer = 0
    }

    static get count(): integer => Counter.total
    static set count(v: integer) {
        Counter.total = Math.max(v, 0)
    }
}
Counter.count = 3
Counter.count += 2
Counter.count = -9
print(Counter.count)
Counter.count += 4
print(Counter.count)
```

```text
0
4
```
- `print(obj)` shows the fields, not the getters. In a stack trace, a getter shows as
  `Type.__get_name` (and a setter as `Type.__set_name`).

## The order of the words before a member

The words before a member come in this order (error E0122 otherwise, also for a word written twice
or two that contradict each other):

| First | Then | Then | Then | Last |
|---|---|---|---|---|
| `private`, `protected` or `public` | `static` | `abstract` or `override` | `readonly` | `get` or `set` |

For example `private static readonly LIMIT: integer = 3`, `public override get area(): number`.
`readonly` is for fields; `abstract`, `override`, `get` and `set` are for methods of objects, not
`static` ones; a constructor can only be `private`, `protected` or `public`. `private` and
`public` are keywords (since language 0.3); the other words (`protected` too) are special only
in this place, so `get`, `set` or `readonly` can still be the name of a method, a field or a
variable (`m.get(key)` is unchanged).

## Inheritance: `extends`

`class Child extends Parent` makes a class that has all the fields and methods of `Parent`, plus
its own. A child can extend only one parent; chains (`C extends B`, `B extends A`) are fine.

- The child's constructor usually starts with `super(arguments)`, which runs the parent's
  constructor to set the parent's fields. Then it sets its own fields.
- A child without its own constructor gets the parent's (`new Child(...)` takes the parent's
  arguments). Its own fields must then be set some other way, so this suits children that add
  only methods.
- A child cannot declare a field the parent already has (error E0204).

```aevium
class Animal {
    declare {
        name: string
    }

    constructor(name: string) {
        self.name = name
    }
    function speak(): string => `${self.name} makes a sound`
}

class Dog extends Animal {
    declare {
        tricks: string[]
    }

    constructor(name: string) {
        super(name)
        self.tricks = []
    }
    function learn(trick: string) {
        self.tricks.push(trick)
    }
}

class Puppy extends Dog {}

const d = new Dog("Rex")
d.learn("sit")
const p = new Puppy("Bit")
print(d.speak(), d.tricks, p.speak(), p)
```

```text
Rex makes a sound ["sit"] Bit makes a sound Puppy { name: "Bit", tricks: [] }
```

When the parent has a constructor, the child's constructor must call `super(...)` (error E0310
otherwise). Call it first.

## Replacing methods and `super`

A child can declare a method with the same name as one of its parent's, to do it differently.
Inside the child, `super.method(...)` calls the parent's version.

```aevium
class Shape {
    declare {
        name: string
    }

    constructor(name: string) {
        self.name = name
    }
    function describe(): string => `a shape called ${self.name}`
}

class Circle extends Shape {
    declare {
        r: number
    }

    constructor(r: number) {
        super("circle")
        self.r = r
    }
    function describe(): string => `${super.describe()}, radius ${self.r}`
}

print(new Circle(2.0).describe())
```

```text
a shape called circle, radius 2.0
```

Give the replacing method the same parameters and result type as the parent's (error E0380
otherwise).

## `override`

Writing `override` before a replacing method is optional. When it is written, the compiler checks
that the parent (or a class further up) has an instance method of that name that is not private;
otherwise it is error E0385, which catches a misspelled name or a parent method that was renamed.

```aevium
class Animal {
    function speak(): string => "..."
    get legs(): integer => 4
}
class Bird extends Animal {
    override function speak(): string => "tweet"
    override get legs(): integer => 2
}
const a: Animal = Bird {}
print(a.speak(), a.legs)
```

```text
tweet 2
```

```aevium fails
class Animal {
    function speak(): string => "..."
}
class Dog extends Animal {
    override function speek(): string => "woof"
}
```

```text
error[E0385]: `speek` is marked `override`, but `Animal` has no method `speek`
  --> main.av:5:23
   |
 5 |     override function speek(): string => "woof"
   |                       ^^^^^ this replaces nothing
   |
   = help: did you mean `speak`?
```

## Abstract classes and methods

`abstract class Shape` declares a class that has no objects of its own: `new Shape(...)` and
`Shape { ... }` are error E0383. It can still be used as a type, have fields, a constructor
(called with `super(...)`) and methods. An `abstract` method is declared without a body; every
class that is not abstract must write each abstract method it inherits (E0384). An abstract class
that extends another may leave them for its own children.

```aevium
abstract class Shape {
    declare {
        name: string
    }

    constructor(name: string) {
        self.name = name
    }
    abstract function area(): number
    function describe(): string => `${self.name}: ${self.area()}`
}

class Square extends Shape {
    declare {
        side: number
    }

    constructor(side: number) {
        super("square")
        self.side = side
    }
    override function area(): number => self.side * self.side
}

const shapes: Shape[] = [new Square(2.0), new Square(3.0)]
print(shapes.map(s => s.describe()))
```

```text
["square: 4.0", "square: 9.0"]
```

```aevium fails
abstract class Shape {
    abstract function area(): number
}
class Circle extends Shape {
    declare {
        r: number
    }
}
```

```text
error[E0384]: `Circle` does not write the abstract method `area`
  --> main.av:4:7
   |
 2 |     abstract function area(): number
   |                       ---- declared `abstract` in `Shape`
 3 | }
 4 | class Circle extends Shape {
   |       ^^^^^^ `Circle` is not abstract, so it must have every method
   |
   = help: add the method `area(...)` to `Circle`, or make it `abstract class Circle`
```

- An abstract method cannot be `static` or `private` (E0122), and `super.area()` cannot call one
  (E0384). Only a plain `class` can be abstract, not a `value class`, `raw class` or `union class`. `json.parse` cannot make one either
  (E0372).
- `abstract get name(): string` declares an abstract getter.

## Using a child where a parent is expected

An object of a child class can be used wherever the parent type is expected: in a variable, a
parameter or an array of the parent type. Calling a method then runs the **object's own**
version, even through the parent type:

```aevium
class Shape {
    function area(): number => 0.0
}
class Square extends Shape {
    declare {
        side: number
    }

    function area(): number => self.side * self.side
}
class Circle extends Shape {
    declare {
        r: number
    }

    function area(): number => 3.14159 * self.r * self.r
}

const shapes: Shape[] = [Square { side: 2.0 }, Circle { r: 1.0 }, Shape {}]
for (const s of shapes) {
    print(s.area())
}
```

```text
4.0
3.14159
0.0
```

To find out which class an object really is, use [`is`](type-tests.md): `if (s is Circle) {
print(s.r) }`. Inside that `if`, `s` is a `Circle`.

## Interfaces and `implements`

An [interface](interfaces.md) lists methods (and fields) a type must have. A class fits an
interface when it has them; normally nothing needs to be declared. `class Square implements
HasArea, Named { ... }` says so explicitly, which [strict mode](#strict-mode-implements) requires, and
which makes the compiler check the class against the interfaces where it is declared. An
interface of a module imported with `import * as shapes` is named `shapes.HasArea` there (as in
`extends shapes.Named`, `enum Type implements shapes.HasArea` and `interface X extends shapes.Named`).

## Strict mode: `implements`

With `strict = true` in `control/config.avc` or the line `"use strict"` at the top of a file
([projects and settings](projects-and-settings.md)), a class must name its interfaces with
`implements` (on a `class` or an `enum`). (Before language 0.7 strict mode also wanted `self`
written as the first parameter of every method; now `self` is there in every method, in every
mode.)

```aevium
"use strict"

interface HasValue {
    function get(): integer
}

class Counter implements HasValue {
    declare {
        n: integer
    }

    constructor(start: integer) {
        self.n = start
    }
    function bump(by: integer) {
        self.n += by
    }
    function get(): integer => self.n
}

function show(v: HasValue) {
    print(v.get())
}

const c = new Counter(1)
c.bump(by: 4)
show(c)
```

```text
5
```

Older code may write `self` as a method's first parameter (`bump(self, by: integer)`); it means
the same, and is not passed when calling: `c.bump(4)`.

## Generic classes

A class can take type parameters, like any type ([generics](generics.md)). They are worked out
from the constructor's arguments or the field values; to choose them, write the type on the
variable or after the name: `new Box<integer>(3)`.

```aevium
class Box<T> {
    declare {
        value: T
    }

    constructor(value: T) {
        self.value = value
    }
    function get(): T => self.value
}

const b = new Box("hi")
const c: Box<integer> = new Box(3)
print(b.get().toUpperCase(), c.get() + 1, b)
```

```text
HI 4 Box { value: "hi" }
```

### Generic parents

A class can extend a generic class, as in TypeScript: the type arguments after the parent's name
say which one. They can be the child's own type parameters (`class Labeled<T> extends Box<T>`)
or any other types (`class Counter extends Box<integer>`, `class Rows<T> extends Box<T[]>`).
Everything the child gets from the parent (fields, methods, the constructor `super(...)` calls,
getters and setters) has them in place of the parent's type parameters: `Counter`'s `value` is
an `integer`.

```aevium
class Box<T> {
    declare {
        value: T
    }

    constructor(value: T) {
        self.value = value
    }
    function get(): T => self.value
    function show(): string => `box of ${self.value}`
}

class Labeled<T> extends Box<T> {
    declare {
        label: string
    }

    constructor(value: T, label: string) {
        super(value)
        self.label = label
    }
    override function show(): string => `${self.label}: ${self.value}`
}

class Counter extends Box<integer> {
    constructor() {
        super(0)
    }
    function bump() {
        self.value += 1
    }
    override function show(): string => `counter at ${self.value}`
}

function describe(b: Box<integer>): string => b.show()

const c = new Counter()
c.bump()
const boxes: Box<integer>[] = [new Box(1), new Labeled(2, "two"), c]
for (const b of boxes) {
    print(describe(b), b.get() + 1)
}
print(new Labeled("hi", "word").get().toUpperCase())
```

```text
box of 1 2
two: 2 3
counter at 1 2
HI
```

- A `Labeled<integer>` or a `Counter` goes where a `Box<integer>` is expected, and a call
  through the `Box<integer>` runs the child's method. It does not go where a `Box<string>` or a
  `Box<integer || null>` is expected: the types inside must be the same, as for arrays.
- A method that replaces one of the parent's takes and gives the parent's types with the type
  arguments in (in `Counter`: `override function get(): integer`; anything else is E0380). A
  generic method's own type parameters may have other names in the child (`wrap<V>(u: V)` for
  `wrap<U>(u: U)`): they are matched by their order. Called through the parent, the child's
  version runs, with the same types (`b.wrap<string>("x")` on a `Box<integer>` that is a
  `Labeled<integer>`).
- A generic parent needs its type arguments: `class Counter extends Box` is error E0369
  (`extends Box<integer>`, or `class Counter<T> extends Box<T>` to pass a type parameter on).
- `b is Labeled` with `b: Box<integer>` tests the class and makes `b` a `Labeled<integer>`:
  the type arguments follow from `b`'s type. Where they do not (a type parameter of the child
  that it does not pass to the parent, or a value of type `any`), the test is error E0379.

A class's type parameters can be limited to an interface, as a function's can
([limits](generics.md#limits-t-extends-interface)): `class Shelf<T extends Named>`. Every `Shelf<X>` must then
have an `X` that fits `Named` (error E0367; also the `X` a call of a static method gives, as in
`Shelf.of(3)` with `static function of(x: T): Shelf<T>`), and a child that passes its own type
parameter on limits it the same way:

```aevium
interface Named {
    function name(): string
}

class Book implements Named {
    declare {
        title: string
    }

    function name(): string => self.title
}

class Shelf<T extends Named> {
    declare {
        items: T[]
    }

    function names(): string => self.items.map((x) => x.name()).join(", ")
}

class Loud<T extends Named> extends Shelf<T> {
    override function names(): string => self.items.map((x) => x.name().toUpperCase()).join(" ")
}

const shelf: Shelf<Book> = Loud { items: [Book { title: "Dune" }, Book { title: "Emma" }] }
print(shelf.names())
```

```text
DUNE EMMA
```

<a id="comparing-objects"></a>

## Comparing objects

`==` on two objects of a class asks whether they are the same object, as in TypeScript (a
`value class` compares by content: its values have no identity). A class that should compare by what it holds
writes `operator ==` (and `operator <` for `<`, `>`, `<=`, `>=`), and `toString()` to choose how
it is printed:

```aevium
class Version {
    declare {
        major: integer
        minor: integer
    }

    constructor(major: integer, minor: integer) {
        self.major = major
        self.minor = minor
    }
    operator ==(other: Version): boolean => self.major == other.major && self.minor == other.minor
    operator <(other: Version): boolean => self.major < other.major || (self.major == other.major && self.minor < other.minor)
    function toString(): string => `${self.major}.${self.minor}`
}

class Handle {
    declare {
        id: integer
    }

    constructor(id: integer) {
        self.id = id
    }
}

const v = new Version(0, 4)
print(v == new Version(0, 4), v > new Version(0, 3), `version ${v}`)
const h = new Handle(1)
print(h == h, h == new Handle(1))
```

```text
true true version 0.4
true false
```

## What classes cannot do yet

Aevium has no ... yet:

- several constructors, or several methods with the same name (overloading).

## Common mistakes

**Forgetting `self`.**

```aevium fails
class Counter {
    declare {
        n: integer
    }

    function bump() {
        n += 1
    }
}
```

```text
error[E0201]: cannot find `n` in this scope
  --> main.av:7:9
   |
 7 |         n += 1
   |         ^ not found in this scope
   |
   = help: inside a method, fields are reached through `self`: `self.n`
```

**`new` on a class without a constructor.**

```aevium fails
class Point {
    declare {
        x: integer
    }
}
const p = new Point(1)
```

```text
error[E0360]: `Point` has no constructor
  --> main.av:6:11
   |
 6 | const p = new Point(1)
   |           ^^^^^^^^^^^^ `new` needs a `constructor(...)`
   |
   = note: or add a `constructor(...)` to the class
   = help: create it from its fields instead: `Point { x: ... }`
```

**Declaring an inherited field again.**

```aevium fails
class A {
    declare {
        x: integer
    }
}
class B extends A {
    declare {
        x: integer
    }
}
```

```text
error[E0204]: field `x` is already defined in `A`
  --> main.av:8:9
   |
 3 |         x: integer
   |         - inherited from here
...
 8 |         x: integer
   |         ^ defined again here
   |
   = help: remove it: the class already has this field from its parent
```

**Words in another order.** The words before a member have one order (see
[above](#the-order-of-the-words-before-a-member)):

```aevium fails
class Counter {
    declare {
        static private count: integer = 0
    }
}
```

```text
error[E0122]: `private` must come before `static`
  --> main.av:3:16
   |
 3 |         static private count: integer = 0
   |                ^^^^^^^ `private` is written after `static`
   |         ------ `static` is written here
   |
   = help: write the words in this order: `private`, `protected` or `public`, `static`, `abstract` or `override`, `readonly`, `get` or `set`
```

See also: [objects](objects-and-define.md), [interfaces](interfaces.md),
[type tests](type-tests.md), [errors](errors.md) (error classes extend `Error`),
[generics](generics.md).
