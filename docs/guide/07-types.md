# Chapter 7: Your own types

`integer`, `string`, arrays and maps go a long way, but real things have several parts. A book
has a title, an author and a number of pages. You could keep three separate variables, or three
arrays side by side, but that quickly gets messy. In this chapter you will create your own types
that group related values together, give them behavior with methods, and describe things that can
be one of several kinds with enums.

## `class`: a type made of fields

```aevium
class Book {
    declare {
        title: string
        author: string
        pages: integer
    }
}

const dune = Book { title: "Dune", author: "Frank Herbert", pages: 412 }
print(dune)
print(dune.title, dune.pages)
```

```text
Book { title: "Dune", author: "Frank Herbert", pages: 412 }
Dune 412
```

`class Book { declare { ... } }` creates a new type called `Book`. Each line inside `declare` is a **field**: a name
and a type. Every `Book` has a `title`, an `author` and a `pages`. Names of types start with a
capital letter by convention, which helps tell them apart from variables.

`Book { title: ..., author: ..., pages: ... }` builds a value of the type, giving each field its
value. A value built from a type is often called an **object**. You read a field with a dot:
`dune.title`.

Every field must be given (`book.av`):

```text
class Book {
    declare {
        title: string
        pages: integer
    }
}
const b = Book { title: "Dune" }
```

```text
error[E0311]: missing field `pages` in `Book`
  --> book.av:7:11
   |
 7 | const b = Book { title: "Dune" }
   |           ^^^^^^^^^^^^^^^^^^^^^^ some fields are missing
   |
   = help: add the missing field: `pages: integer`
```

Your types work everywhere the built-in ones do: as variable types, parameter types, in arrays and
in maps.

```aevium
class Book {
    declare {
        title: string
        pages: integer
    }
}

function totalPages(books: Book[]): integer {
    let total = 0
    for (const b of books) {
        total += b.pages
    }
    return total
}

const shelf = [
    Book { title: "Dune", pages: 412 },
    Book { title: "Momo", pages: 304 },
    Book { title: "Matilda", pages: 240 },
]
print(totalPages(shelf))
print(shelf.filter(b => b.pages > 300).map(b => b.title))
```

```text
956
["Dune", "Momo"]
```

Fields can be changed, even when the variable is a `const` (as with arrays, `const` fixes which
object the name refers to, not what is inside it):

```aevium
class Player {
    declare {
        name: string
        score: integer
    }
}

const p = Player { name: "Ada", score: 0 }
p.score += 10
p.score += 5
print(p)
```

```text
Player { name: "Ada", score: 15 }
```

## Methods

A **method** is a function that belongs to a type, like `toUpperCase()` belongs to strings. You add
methods inside the class, after its `declare` block. Inside a method, `self` is the object the method
was called on:

```aevium
class Rectangle {
    declare {
        width: number
        height: number
    }

    function area(): number => self.width * self.height
    function isSquare(): boolean => self.width == self.height
    function scale(factor: number) {
        self.width *= factor
        self.height *= factor
    }
}

const r = Rectangle { width: 2.0, height: 3.0 }
print(r.area(), r.isSquare())
r.scale(2.0)
print(r, r.area())
```

```text
6.0 false
Rectangle { width: 4.0, height: 6.0 } 24.0
```

When you call `r.area()`, `self` is `r`. Called on another rectangle, `self` would be that one.
Methods keep the code that works on a type next to the type, and calls like `r.area()` read
naturally.

## `class`: fields, constructor and methods together

A `class` is a type whose fields and methods are written in one place. It can also have a
**constructor**: a special function that runs when an object is created with `new`, to set up its
fields.

```aevium
class BankAccount {
    declare {
        owner: string
        balance: integer
    }

    constructor(owner: string) {
        self.owner = owner
        self.balance = 0
    }

    function deposit(amount: integer) {
        self.balance += amount
    }

    function withdraw(amount: integer): boolean {
        if (amount > self.balance) {
            return false
        }
        self.balance -= amount
        return true
    }

    function describe(): string => `${self.owner} has ${self.balance}`
}

const account = new BankAccount("Ada")
account.deposit(100)
print(account.withdraw(30), account.withdraw(500))
print(account.describe())
```

```text
true false
Ada has 70
```

Inside a class, methods are written with the word `function`. `new BankAccount("Ada")` creates
the object and calls the constructor with `"Ada"`. The constructor must give every field a value;
here it decides that every account starts empty, so the caller does not have to say so.

Why bother with a constructor and methods instead of changing `balance` directly? Because the
class can now protect its rules: through `withdraw`, the balance can never go below zero. Code
elsewhere in the program just calls `withdraw` and does not need to know the rule.

Inside a method, a field is always reached through `self` (or `this`). Writing just `count` is a common slip
(`counter.av`):

```text
class Counter {
    declare {
        count: integer
    }
    constructor() {
        self.count = 0
    }
    function tick() {
        count += 1
    }
}
```

```text
error[E0201]: cannot find `count` in this scope
  --> counter.av:9:9
   |
 9 |         count += 1
   |         ^^^^^ not found in this scope
   |
   = help: inside a method, fields are reached through `self`: `self.count`
```

The help line gives the fix: `self.count += 1`.

### Building on another class: `extends`

A class can **extend** another, getting all its fields and methods and changing or adding some.
This is called **inheritance**:

```aevium
class Animal {
    declare {
        name: string
    }

    constructor(name: string) {
        self.name = name
    }
    function sound(): string => "..."
    function introduce(): string => `${self.name} says ${self.sound()}`
}

class Dog extends Animal {
    function sound(): string => "Woof"
}

class Cat extends Animal {
    function sound(): string => "Meow"
}

const pets: Animal[] = [new Dog("Rex"), new Cat("Tom"), new Animal("Mystery")]
for (const pet of pets) {
    print(pet.introduce())
}
```

```text
Rex says Woof
Tom says Meow
Mystery says ...
```

`Dog` and `Cat` replace (**override**) the `sound` method and keep everything else. A `Dog` is also
an `Animal`, so it can go in an `Animal[]`. And when `introduce` calls `self.sound()`, it runs the
version of the actual object: the dog barks, the cat meows. Inheritance is handy, but do not reach
for it too early; a few plain types and functions are often simpler.

### Which one is it? `is`

A variable of type `Animal` may hold a `Dog`, a `Cat` or a plain `Animal`. Usually you do not need
to know which: you call a method and the right version runs. When you do need to know, ask with
**`is`**:

```aevium
class Animal {
    declare {
        name: string
    }
}
class Dog extends Animal {
    declare {
        tricks: integer
    }
}
class Cat extends Animal {
    declare {
        lives: integer
    }
}

function describe(pet: Animal): string {
    if (pet is Dog) {
        return `${pet.name} the dog knows ${pet.tricks} tricks`
    }
    if (pet is Cat) {
        return `${pet.name} the cat has ${pet.lives} lives left`
    }
    return `${pet.name} is a mystery`
}

const rex = Dog { name: "Rex", tricks: 3 }
print(rex is Dog, rex is Animal)
print(describe(rex))
print(describe(Cat { name: "Tom", lives: 8 }))
print(describe(Animal { name: "Blob" }))
```

```text
true true
Rex the dog knows 3 tricks
Tom the cat has 8 lives left
Blob is a mystery
```

`pet is Dog` is `true` or `false`. And notice `pet.tricks` inside the first `if`: an `Animal` has
no `tricks`, but there the compiler knows that `pet` is a `Dog`, because you just checked. (It is
the same idea as `if (x != null)` in the next chapter.) The opposite is written `!(pet is Dog)`.

`switch` can ask the same question, with a name and a type after the `case`:

```aevium
class Animal {
    declare {
        name: string
    }
}
class Dog extends Animal {
    declare {
        tricks: integer
    }
}
class Cat extends Animal {
    declare {
        lives: integer
    }
}

function describe(pet: Animal): string {
    switch (pet) {
        case d: Dog: return `${d.name} the dog knows ${d.tricks} tricks`
        case c: Cat: return `${c.name} the cat has ${c.lives} lives left`
        default: return `${pet.name} is a mystery`
    }
}

print(describe(Dog { name: "Rex", tricks: 3 }))
print(describe(Animal { name: "Blob" }))
```

```text
Rex the dog knows 3 tricks
Blob is a mystery
```

Read `case d: Dog:` as "when it is a `Dog`, call it `d` and ...". The cases are tried from top to
bottom, and `default:` at the end takes whatever is left.

## Objects are shared, and `==` compares identity

Like arrays, objects are references. Assigning one to another variable does not copy it, and `==`
asks whether two names refer to the **same** object, not whether the objects look alike:

```aevium
class Point {
    declare {
        x: integer
        y: integer
    }
}

const a = Point { x: 1, y: 2 }
const b = Point { x: 1, y: 2 }
const c = a
print(a == b, a == c)
c.x = 100
print(a.x, b.x)
```

```text
false true
100 1
```

`a` and `b` were made with the same field values but are two separate objects, so `a == b` is
`false`. `c` is another name for `a`, so changing `c.x` changes `a.x` too. To compare contents,
compare the fields, or give the class its own `==`:
`operator ==(other: Point): boolean => self.x == other.x && self.y == other.y`, written inside
the class like a method.

## Enums: one of several kinds

Some values can be exactly one of a fixed list of possibilities: a traffic light is red, yellow or
green; a payment is cash, a card or a voucher. An **enum** (short for *enumeration*, a list of
possibilities) describes such a type. Each possibility is a **variant**:

```aevium
enum Light {
    Red,
    Yellow,
    Green,
}

function next(light: Light): Light {
    switch (light) {
        case Light.Red: return Light.Green
        case Light.Green: return Light.Yellow
        case Light.Yellow: return Light.Red
    }
}

let light = Light.Red
for (const i of 0..4) {
    print(light)
    light = next(light)
}
print(light == Light.Green)
```

```text
Light.Red
Light.Green
Light.Yellow
Light.Red
true
```

Why not just use strings like `"red"`? Because a string could be anything, including `"rde"`.
A `Light` can only ever be one of the three variants, and Aevium knows the list. That is what makes
the `switch` check from chapter 3 really pay off: forget a variant, and Aevium names it
(`light.av`):

```text
enum Light {
    Red,
    Yellow,
    Green,
}

function action(light: Light): string {
    switch (light) {
        case Light.Red: return "stop"
        case Light.Green: return "go"
    }
}
```

```text
error[E0322]: a `switch` without `default` must name every case
  --> light.av:8:13
   |
 8 |     switch (light) {
   |             ^^^^^ not handled: `Light.Yellow`
   |
   = note: the compiler checks that a `switch` on an enum (also `T || Error`) handles every value
   = help: add a `case` for each one, or a `default:` case
```

In a big program, when you add a new variant to an enum, this check finds every `switch` that needs
updating. (So prefer listing the variants over a `default:`, which would silently swallow the new
one.)

### Variants that carry data

A variant can carry values of its own, and each variant can carry different ones:

```aevium
enum Payment {
    Cash,
    Card(lastDigits: string),
    Voucher(code: string, value: integer),
}

function describe(p: Payment): string {
    switch (p) {
        case Payment.Cash: return "paid in cash"
        case Payment.Card(digits): return `paid by card ending in ${digits}`
        case Payment.Voucher(code, value): return `voucher ${code} worth ${value}`
    }
}

const payments = [Payment.Cash, Payment.Card("4242"), Payment.Voucher("SPRING", 10)]
for (const p of payments) {
    print(describe(p))
}
print(payments[2])
```

```text
paid in cash
paid by card ending in 4242
voucher SPRING worth 10
Payment.Voucher(code: "SPRING", value: 10)
```

`Payment.Card("4242")` builds a `Card` variant carrying `"4242"`. In the `switch`, the pattern
`Payment.Card(digits)` both checks that the payment is a card and gives the carried value the name
`digits`, ready to use in the statements of that case. A card always has digits and cash never does, so
there is no way to read digits that are not there.

## Exercises

1. Define a type `Student` with a `name` and an array of `grades` (integers). Add a method
   `average(): number`, and print the average of a student with grades 80,
   92 and 71.
2. Write a class `Stopwatch` with a field `seconds`, a constructor that starts it at 0, a method
   `tick(n: integer)` that adds `n` seconds, and a method `display(): string` that returns the time
   as `minutes:seconds` with two digits for the seconds, such as `2:05`. (Hint: `padStart`.)
3. Define an enum `Shape` with variants `Circle(radius: number)` and `Rectangle(width: number,
   height: number)`, and a function `area(s: Shape): number`. Print the total area of an array of
   shapes. (Use `3.14159` for π, or `Math.PI`, which Aevium has built in.)

<details>
<summary>Solution to exercise 1</summary>

```aevium
class Student {
    declare {
        name: string
        grades: integer[]
    }

    function average(): number => number(self.grades.sum()) / number(self.grades.length)
}

const s = Student { name: "Ada", grades: [80, 92, 71] }
print(`${s.name}: ${s.average()}`)
```

```text
Ada: 81.0
```

</details>

<details>
<summary>Solution to exercise 2</summary>

```aevium
class Stopwatch {
    declare {
        seconds: integer
    }

    constructor() {
        self.seconds = 0
    }

    function tick(n: integer) {
        self.seconds += n
    }

    function display(): string {
        const minutes = self.seconds / 60
        const rest = self.seconds % 60
        return `${minutes}:${string(rest).padStart(2, "0")}`
    }
}

const w = new Stopwatch()
w.tick(65)
print(w.display())
w.tick(60)
print(w.display())
```

```text
1:05
2:05
```

</details>

<details>
<summary>Solution to exercise 3</summary>

```aevium
enum Shape {
    Circle(radius: number),
    Rectangle(width: number, height: number),
}

function area(s: Shape): number {
    switch (s) {
        case Shape.Circle(r): return Math.PI * r * r
        case Shape.Rectangle(w, h): return w * h
    }
}

const shapes = [Shape.Circle(1.0), Shape.Rectangle(2.0, 3.0)]
let total = 0.0
for (const s of shapes) {
    total += area(s)
}
print(total)
```

```text
9.141592653589793
```

</details>

Next: [Chapter 8: When things go wrong](08-errors.md)
