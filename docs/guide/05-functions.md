# Chapter 5: Functions

You have been calling functions since your first program: `print`, `string`, `Math.round`. In this
chapter you will write your own. A **function** is a named piece of code that you can run (call)
whenever you need it, giving it different values each time.

Functions are the main tool for keeping a program understandable as it grows. Instead of one long
list of instructions, you build small pieces that each do one job and have a good name, and then
combine them.

## Defining and calling a function

```aevium
function sayHello() {
    print("Hello!")
    print("Nice to meet you.")
}

sayHello()
sayHello()
```

```text
Hello!
Nice to meet you.
Hello!
Nice to meet you.
```

The first four lines **define** the function: `function`, its name, a pair of parentheses, and a
block with the code to run. Defining a function does not run it; it only teaches Aevium a new
name. The code runs each time you **call** it by writing its name followed by `()`.

A function can be defined below the place where it is called; Aevium reads the whole file before
it runs anything, so the order of functions in the file does not matter.

## Parameters: giving a function values

A function becomes much more useful when you can hand it values to work with:

```aevium
function greet(name: string, times: integer) {
    for (const i of 0..times) {
        print(`Hello, ${name}!`)
    }
}

greet("Ada", 2)
greet("Grace", 1)
```

```text
Hello, Ada!
Hello, Ada!
Hello, Grace!
```

`name` and `times` are the function's **parameters**: variables that get their values from the
call. In `greet("Ada", 2)`, `name` is `"Ada"` and `times` is `2`. The values in a call are called
**arguments**. They are matched to the parameters in order.

Every parameter needs a type, written after a colon. Aevium cannot guess it, because the function
could be called from anywhere. Leaving it out (`untyped.av`):

```text
function area(width, height) {
    return width * height
}
```

```text
error[E0309]: parameter `width` needs a type
  --> untyped.av:1:15
   |
 1 | function area(width, height) {
   |               ^^^^^ missing type annotation
   |
   = note: function parameters must be typed; lambdas can infer theirs
   = help: write `width: integer` (or whichever type it should be)

error[E0309]: parameter `height` needs a type
  --> untyped.av:1:22
   |
 1 | function area(width, height) {
   |                      ^^^^^^ missing type annotation
   |
   = note: function parameters must be typed; lambdas can infer theirs
   = help: write `height: integer` (or whichever type it should be)
```

("Lambdas" are explained at the end of this
chapter.)

The types are also a promise that Aevium checks at every call. Call a function with too few
arguments, or the wrong kind, and you hear about it before the program runs (`rect.av`):

```text
function area(width: integer, height: integer): integer {
    return width * height
}
print(area(5))
```

```text
error[E0315]: function `area` is missing 1 argument
  --> rect.av:4:7
   |
 1 | function area(width: integer, height: integer): integer {
   |          ---- function defined here
...
 4 | print(area(5))
   |       ^^^^^^^ missing `height: integer`
```

The `...` means some lines of the file were skipped in the message.

Parameters are constants inside the function: the function cannot assign to them. If you need a
variable that changes, make one with `let`, starting from the parameter's value.

## Return values: getting an answer back

`print` shows something, but often you want a function to work out a value and hand it back, so
the caller can use it. That is a **return value**:

```aevium
function area(width: integer, height: integer): integer {
    return width * height
}

const kitchen = area(3, 4)
const hall = area(1, 6)
print(kitchen, hall, kitchen + hall)
```

```text
12 6 18
```

Two new things:

- `: integer` after the parameters is the **return type**: the type of value this function gives
  back.
- `return` ends the function at once and hands the value after it back to the caller. The call
  `area(3, 4)` then *is* that value, `12`, and can be used anywhere a value can.

Printing and returning are different things. A function that prints shows text to the person
running the program; a function that returns gives a value to the rest of the program. Most
functions should return, and leave printing to whoever called them. That way the same function
can be used to print, to calculate further, or to test.

### Forgetting the return type

If a function returns a value but you forget to say its type (`double.av`):

```text
function double(n: integer) {
    return n * 2
}
print(double(21))
```

```text
error[E0306]: returning a value from a function without a return type
  --> double.av:2:12
   |
 2 |     return n * 2
   |            ^^^^^ this is an `integer`
   |
   = help: declare the return type after the parameters: `): integer`

error[E0302]: cannot print a `void` value
  --> double.av:4:7
   |
 4 | print(double(21))
   |       ^^^^^^^^^^ this expression produces no value
```

The help line shows the fix: the return type goes after the closing `)` of the parameters, with
a colon: `function double(n: integer): integer`. (Some other languages write `->` there; Aevium
gives an error that says so if you do.)

A function without a return type returns nothing; its type is called `void` ("empty"). That is
why the second error says you cannot print the result of `double(21)`: there is none.

### Every path must return

If a function promises a value, it must produce one however it ends. `sign.av`:

```text
function sign(n: integer): string {
    if (n > 0) {
        return "positive"
    } else if (n < 0) {
        return "negative"
    }
}
print(sign(5))
```

```text
error[E0305]: function `sign` may not return a value
  --> sign.av:2:5
   |
 1 | function sign(n: integer): string {
   |                            ------ `sign` is declared to return `string`
 2 |     if (n > 0) {
   |     ^^^^^^^^^^^^ the body ends here without producing a value
   |
   = help: end the body with the value to return (without `;`), or use `return <value>`
```

What does `sign(0)` return? Nothing, and Aevium noticed. Adding a final `else` (or a `return
"zero"` after the `if`) fixes it.

### Shorter ways to return

Remember that a block's value is its last line. The body of a function is a block too, so a
function can simply end with the value it returns. And a function whose whole body is one value
can be written with `=>`:

```aevium
function sign(n: integer): string {
    if (n > 0) {
        "positive"
    } else if (n < 0) {
        "negative"
    } else {
        "zero"
    }
}

function square(n: integer): integer => n * n

print(sign(-3), sign(0), square(9))
```

```text
negative zero 81
```

Use `return` when you want to leave a function early, in the middle; otherwise, all three styles
mean the same thing.

## Default values and named arguments

A parameter can have a **default value**, used when the caller leaves that argument out:

```aevium
function greet(name: string, greeting: string = "Hello", mark: string = "!"): string {
    return `${greeting}, ${name}${mark}`
}

print(greet("Ada"))
print(greet("Ada", "Hi"))
print(greet("Ada", mark: "?"))
print(greet(name: "Bob", greeting: "Welcome"))
```

```text
Hello, Ada!
Hi, Ada!
Hello, Ada?
Welcome, Bob!
```

`mark: "?"` is a **named argument**: it says which parameter the value is for, so you can skip
`greeting` and still set `mark`. Names also make a call easier to read: compare
`box(2, 3, 5)` with `box(width: 2, height: 3, depth: 5)`.

## Variables inside and outside functions

Parameters and variables created inside a function belong to that function. They are created
fresh for each call and disappear when it ends, so two functions can both have a variable called
`total` without any confusion.

A function can also use variables from the top level of the file:

```aevium
const taxRate = 0.25
let sales = 0

function sell(price: number): number {
    sales += 1
    return price * (1.0 + taxRate)
}

print(sell(10.0), sell(4.0))
print(`${sales} sales`)
```

```text
12.5 5.0
2 sales
```

This is convenient, but use it sparingly. A function that only works with its parameters is
easier to understand and to test: everything it depends on is in plain sight.

## Functions that call functions

Functions are built from other functions. A function can even call **itself**; this is called
**recursion**:

```aevium
// n! ("n factorial") is 1 * 2 * 3 * ... * n.
function factorial(n: integer): integer {
    if (n <= 1) {
        return 1
    }
    return n * factorial(n - 1)
}

print(factorial(5), factorial(20))
```

```text
120 2432902008176640000
```

`factorial(5)` is `5 * factorial(4)`, which is `5 * 4 * factorial(3)`, and so on until
`factorial(1)`, which returns 1 without calling itself again. Every recursive function needs such
a stopping case, or it calls itself forever. Recursion feels like magic at first; do not worry if
it takes a while to click. A loop can do the same job.

## `main`

A function named `main` is special: it runs automatically, after the top-level statements of the
file. Many programs put their starting point there, which keeps the top level for definitions:

```aevium
function main() {
    print("Starting the program")
    print(addUp(10))
}

function addUp(n: integer): integer {
    let total = 0
    for (const i of 1..=n) {
        total += i
    }
    return total
}
```

```text
Starting the program
55
```

Do not also call `main()` yourself at the end of the file: Aevium already calls it, so an
explicit `main()` would run it a second time and print everything twice.

## Functions are values: lambdas

A function is a value, like a number or a string. You can store one in a variable and pass it to
another function. The short way to write a function value is a **lambda**:

```aevium
const double = (n: integer) => n * 2
const shout = (text: string) => text.toUpperCase() + "!"
print(double(21), shout("hello"))
```

```text
42 HELLO!
```

`(n: integer) => n * 2` is a function that takes `n` and gives back `n * 2`. It has no name of its
own; it is stored in the variable `double`. (The name "lambda" comes from the Greek letter λ,
which mathematicians used for such functions.) A lambda's return type is worked out for you.

Passing a function to another function is where this shines. Here `applyTwice` takes a function
as its first parameter. Its type, `(integer) => integer`, reads "a function that takes an
`integer` and returns an `integer`":

```aevium
function applyTwice(f: (integer) => integer, x: integer): integer {
    return f(f(x))
}

print(applyTwice(n => n + 10, 1))
print(applyTwice(n => n * n, 3))
```

```text
21
81
```

When a lambda is passed straight to a function like this, Aevium already knows what its
parameter must be, so you can write just `n => n + 10`, without the type. You will use this all
the time in the next chapter, to tell a list how to transform, filter or sort its items.

A lambda can use, and even change, variables from around it. It remembers them for as long as it
exists (this is called a **closure**):

```aevium
function makeCounter(): () => integer {
    let count = 0
    return () => {
        count += 1
        count
    }
}

const nextTicket = makeCounter()
print(nextTicket(), nextTicket(), nextTicket())
```

```text
1 2 3
```

`() => integer` is the type "a function that takes nothing and returns an `integer`". Each call of
`nextTicket` changes the same `count`, which lives on inside the lambda after `makeCounter` has
finished.

## Exercises

1. Write a function `isEven(n: integer): boolean` and use it to print whether 10 and 7 are even.
2. Write `maxOfThree(a: integer, b: integer, c: integer): integer` that returns the largest of
   its three arguments, without using `Math.max`.
3. Write `describeTemperature(celsius: number, unit: string = "C"): string`. With unit `"C"` it
   returns e.g. `21.5 degrees C`; with unit `"F"` it converts first (multiply by 9, divide by 5,
   add 32) and returns e.g. `70.7 degrees F`. Call it once without `unit` and once with
   `unit: "F"`.
4. Write `countMatching(limit: integer, test: (integer) => boolean): integer`, which counts how
   many of the numbers from 1 to `limit` pass `test`. Use it to count the multiples of 7 up to 100,
   and the numbers up to 100 whose square ends in 1.

<details>
<summary>Solution to exercise 1</summary>

The comparison already is the `boolean` answer, so there is no need for an `if`:

```aevium
function isEven(n: integer): boolean => n % 2 == 0

print(isEven(10), isEven(7))
```

```text
true false
```

</details>

<details>
<summary>Solution to exercise 2</summary>

```aevium
function maxOfThree(a: integer, b: integer, c: integer): integer {
    let best = a
    if (b > best) {
        best = b
    }
    if (c > best) {
        best = c
    }
    return best
}

print(maxOfThree(3, 9, 4), maxOfThree(-1, -5, -2))
```

```text
9 -1
```

</details>

<details>
<summary>Solution to exercise 3</summary>

```aevium
function describeTemperature(celsius: number, unit: string = "C"): string {
    if (unit == "F") {
        return `${celsius * 9.0 / 5.0 + 32.0} degrees F`
    }
    return `${celsius} degrees C`
}

print(describeTemperature(21.5))
print(describeTemperature(21.5, unit: "F"))
```

```text
21.5 degrees C
70.7 degrees F
```

</details>

<details>
<summary>Solution to exercise 4</summary>

```aevium
function countMatching(limit: integer, test: (integer) => boolean): integer {
    let count = 0
    for (const n of 1..=limit) {
        if (test(n)) {
            count += 1
        }
    }
    return count
}

print(countMatching(100, n => n % 7 == 0))
print(countMatching(100, n => (n * n) % 10 == 1))
```

```text
14
20
```

</details>

Next: [Chapter 6: Lists, maps and sets](06-collections.md)
