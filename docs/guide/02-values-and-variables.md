# Chapter 2: Values and variables

Programs work with **values**: numbers, pieces of text, yes-or-no answers. In this chapter you
will learn the basic kinds of values, how to calculate with them, and how to give them names so
you can use them again.

## Kinds of values

Every value in Aevium has a **type**, which says what kind of value it is. The four you will
use all the time are:

| Type | What it holds | Examples |
|---|---|---|
| `integer` | a whole number | `0`, `42`, `-7`, `1_000_000` |
| `number` | a number that can have a fractional part | `3.14`, `0.5`, `-2.0` |
| `string` | a piece of text | `"Hello"`, `"42"`, `""` (empty text) |
| `boolean` | a yes-or-no answer | `true`, `false` |

(The underscores in `1_000_000` are only there to make it easier to read; Aevium ignores them.
`boolean` is named after George Boole, a mathematician who studied true-and-false logic.)

```aevium
print(42, 3.14, "Hello", true)
print(1_000_000)
print("42")
```

```text
42 3.14 Hello true
1000000
42
```

Look at the last line. The value `"42"` is text: the two characters `4` and `2`. The value `42`
is a number you can calculate with. They print the same way, but they are different values, and
the difference will matter below.

## Arithmetic

Aevium can calculate with these operators:

| Operator | Meaning | Example | Result |
|---|---|---|---|
| `+` | add | `7 + 2` | `9` |
| `-` | subtract | `7 - 2` | `5` |
| `*` | multiply | `7 * 2` | `14` |
| `/` | divide | `7 / 2` | `3` (see below) |
| `%` | remainder after dividing | `7 % 2` | `1` |
| `**` | power | `7 ** 2` | `49` |

```aevium
print(7 + 2, 7 - 2, 7 * 2, 7 / 2, 7 % 2, 7 ** 2)
print(7.0 / 2.0)
```

```text
9 5 14 3 1 49
3.5
```

Two things to notice:

- **Dividing two whole numbers gives a whole number.** `7 / 2` is `3`: the fraction is dropped
  (not rounded). That is because both sides are `integer`s, so the answer is an `integer` too.
  When you want the fraction, use `number`s: `7.0 / 2.0` is `3.5`.
- **`%` gives the remainder.** 7 divided by 2 is 3, with 1 left over, so `7 % 2` is `1`. This is
  more useful than it looks: a number is even exactly when `n % 2` is `0`.

Multiplication and division happen before addition and subtraction, as in school mathematics.
Use parentheses to choose a different order:

```aevium
print(2 + 3 * 4)
print((2 + 3) * 4)
```

```text
14
20
```

A `number` always prints with a decimal point, even when it is whole, so you can tell the two
types apart in the output:

```aevium
print(3, 3.0, 1.5 * 2.0)
print(0.1 + 0.2)
```

```text
3 3.0 3.0
0.30000000000000004
```

The last line is not a bug in Aevium. Computers store `number`s in binary, and most decimal
fractions (like 0.1) cannot be stored exactly, just as 1/3 cannot be written exactly in
decimal. The tiny error shows up here. Every mainstream programming language does the same. For
money, people often count whole cents with `integer`s instead.

## Variables: giving values names

A **variable** is a name for a value. You create one with `const`:

```aevium
const price = 12
const quantity = 3
print(price * quantity)
```

```text
36
```

`const price = 12` means "from now on, `price` stands for `12`". The `=` here does not mean
"equals" as in mathematics; read it as "is set to".

Names help in two ways. They make a program readable (`price * quantity` says much more than
`12 * 3`), and they let you change a value in one place instead of everywhere it is used.

Rules for names:

- A name is made of letters, digits and underscores (`_`), and cannot start with a digit.
  `total`, `firstName`, `player2` are fine; `2cats` and `first name` are not.
- Upper and lower case are different: `Total` and `total` are two different names.
- A few words are reserved by the language, such as `const`, `let`, `if` and `for`, and cannot
  be names.

Aevium code writes multi-word names with a capital letter for each new word: `firstName`,
`totalPrice`. (A name with underscores, such as `total_price`, gets a warning.)

### `const` and `let`

`const` is short for **constant**: a value that never changes. If you try to change one, Aevium
stops you. This program, saved as `steps.av`:

```text
const steps = 100
steps = 200
```

gives:

```text
error[E0320]: cannot assign to `steps` because it is a constant
  --> steps.av:2:1
   |
 1 | const steps = 100
   |       ----- `steps` is declared as a constant here
 2 | steps = 200
   | ^^^^^ cannot change a `const`
   |
   = help: use `let` instead of `const` to allow changes: `let steps = ...`
```

(From now on this guide leaves out the last two lines of an error message, `error: could not
compile ...` and `for more information ...`, because they are always the same.)

When a value needs to change, create the variable with `let`. After that, `name = new value`
replaces its value. This is called **assigning** to the variable.

```aevium
let score = 0
print(score)
score = 10
print(score)
score = score + 5
print(score)
```

```text
0
10
15
```

`score = score + 5` looks strange as mathematics, but makes sense as an instruction: work out
`score + 5` (that is `10 + 5`, so `15`), then make `score` refer to that.

Changing a variable by some amount is so common that there are short forms:

```aevium
let lives = 3
lives += 2      // the same as lives = lives + 2
lives -= 1      // lives = lives - 1
lives *= 10     // lives = lives * 10
lives++         // lives = lives + 1
lives--         // lives = lives - 1
print(lives)
```

```text
40
```

**Which should you use?** Use `const` unless you know the value will change. Then a reader (and
Aevium) knows that the value stays the same, and an accidental change is caught for you.

## Types stay the same

Aevium worked out by itself that `score` is an `integer`, because its first value was `0`. A
variable keeps its type for its whole life. So this program (`price.av`):

```text
let price = 10
price = 12.5
```

is an error:

```text
error[E0301]: mismatched types
  --> price.av:2:9
   |
 2 | price = 12.5
   |         ^^^^ expected `integer`, found `number`
   |
   = help: convert it with `integer(...)` (truncates) or `integer(Math.round(...))`
```

`price` became an `integer` when it was created with `10`, and `12.5` is not a whole number. If
a price can have cents, start it as `10.0`, and it will be a `number` from the start.

You can also write the type yourself, after the name and a colon. This is called a **type
annotation**:

```aevium
const name: string = "Ada"
let age: integer = 36
let height: number = 1.65
const likesCats: boolean = true
print(name, age, height, likesCats)
```

```text
Ada 36 1.65 true
```

Most of the time you do not need to, because Aevium works it out. You will need annotations
later in a few places where it cannot (chapters 5 and 6 show them). A handy effect of writing
`number` yourself: a whole number written in the program is then taken as a `number`.

```aevium
let height: number = 2
print(height)
```

```text
2.0
```

### Why so strict?

Some languages quietly convert values from one type to another. In JavaScript, for example,
`"5" + 1` is `"51"` (text), while `"5" - 1` is `4` (a number). Mistakes like that hide for a long
time. Aevium converts on its own only where nothing can be lost (a whole number used as a
`number`, next section): when types do not match, it tells you before the program runs, and you
say exactly what you want.

## Mixing `integer` and `number`

A whole number becomes a `number` wherever a `number` is wanted, because nothing is lost: `7 / 2.0`
gives `3.5`, and so does `distance / hours` below, where `distance` is an `integer`. The other way
is never automatic: a `number` is not turned into an `integer`, because that would drop the
fraction without saying so. A type's name, used like a function, converts a value to that type:

```aevium
const distance = 100
const hours = 1.5
print(distance / hours)
print(integer(9.99), integer(-9.99))
print(Math.round(9.5), Math.floor(9.5), Math.ceil(9.1))
print(integer(Math.round(9.5)))
```

```text
66.66666666666667
9 -9
10.0 9.0 10.0
10
```

`integer(...)` drops the fraction (it does not round). `round`, `floor` (round down) and `ceil`
(round up) round as you would expect, but give back a `number`, so wrap them in `integer(...)`
when you need an `integer`.

## Text

### Joining text

`+` joins two strings into one:

```aevium
const first = "Ada"
const last = "Lovelace"
const full = first + " " + last
print(full)
```

```text
Ada Lovelace
```

But `+` will not join a string and a number. `age.av`:

```text
const age = 36
print("I am " + age + " years old")
```

```text
error[E0304]: cannot apply `+` to `string` and `integer`
  --> age.av:2:7
   |
 2 | print("I am " + age + " years old")
   |       ^^^^^^^^^^^^^ invalid operands
   |       ------- this is a `string`
   |                 --- this is an `integer`
   |
   = help: to build a string from other values, use a template string: `text ${value}`
```

### Template strings

The help points at the best tool for building text: a **template string**. It is written
between backticks `` ` `` instead of quotes (on most keyboards the backtick is at the top left,
below Esc). Inside it, `${...}` is replaced by the value of whatever is between the braces:

```aevium
const age = 36
print(`I am ${age} years old`)
print(`Next year I will be ${age + 1}`)
const name = "Ada"
print(`${name} has ${name.length} letters`)
```

```text
I am 36 years old
Next year I will be 37
Ada has 3 letters
```

A template string can also span several lines:

```aevium
const poem = `Roses are red,
violets are blue.`
print(poem)
```

```text
Roses are red,
violets are blue.
```

To turn a single value into text, use `string(...)`, and to go the other way, `integer(...)` or
`number(...)`:

```aevium
const text = string(42)
print(text + "!")
print(integer("42") + 1, number("2.5") * 2.0)
```

```text
42!
43 5.0
```

`integer("forty")` cannot work. It is a runtime error (a panic) that stops the program, with the
message `cannot parse "forty" as an integer`. Chapter 8 shows how to handle that gracefully.

### Special characters

Inside quotes, a backslash `\` starts a special character:

| You write | You get |
|---|---|
| `\n` | a new line |
| `\t` | a tab (a wide space) |
| `\"` | a double quote, without ending the string |
| `\\` | one backslash |

```aevium
print("one\ntwo")
print("She said \"hi\"")
print('Single quotes work too, and "double quotes" need no backslash inside them')
```

```text
one
two
She said "hi"
Single quotes work too, and "double quotes" need no backslash inside them
```

### Asking text questions: methods

Values come with **methods**: functions that belong to the value, called with a dot after it.
`name.length` means "the length of `name`" (it is read without parentheses, as in TypeScript).
Here are some string methods:

```aevium
const name = "Ada Lovelace"
print(name.length)              // how many characters
print(name.toUpperCase())            // in capitals
print(name.toLowerCase())
print(name.includes("Love"))   // does it appear inside?
print(name.startsWith("Ada"))
print(name.replaceAll("Ada", "Augusta"))
print(name[0], name[4])        // single characters, counting from 0
print(name.slice(0, 3))        // characters 0, 1 and 2
print("  spaces around  ".trim())
print("ha".repeat(3))
```

```text
12
ADA LOVELACE
ada lovelace
true
true
Augusta Lovelace
A L
Ada
spaces around
hahaha
```

Two things about positions in a string: counting starts at **0**, not 1, so `name[0]` is the
first character; and `slice(0, 3)` includes position 0 but stops *before* position 3. You will
see both habits again with lists in chapter 6. Methods never change the string itself: strings
in Aevium cannot be changed, so `toUpperCase()` gives back a new string.

## `true` and `false`

A `boolean` is the answer to a yes-or-no question. You saw `includes` and `startsWith` produce
them. `!` (pronounced "not") turns one into the other:

```aevium
const isRaining = false
print(isRaining, !isRaining)
print("cat".includes("a"), !"cat".includes("a"))
```

```text
false true
true false
```

Booleans become really useful in the next chapter, where they decide what a program does.

## Exercises

1. How many seconds are there in a day? Use variables `hours`, `minutes` and `seconds` (24, 60
   and 60) and print the answer with a template string, as `There are ... seconds in a day`.
2. Convert a temperature. Given `const celsius = 21.5`, print the temperature in Fahrenheit
   (multiply by 9, divide by 5, add 32). Be careful to use `number`s.
3. You have `const minutes = 135`. Print it as hours and minutes: `2 h 15 min`. (Hint: `/` and
   `%`.)
4. This program has two mistakes. Find them using the error messages, and fix them:

   ```text
   const count = 0
   count = count + 1
   print("count is " + count)
   ```

<details>
<summary>Solution to exercise 1</summary>

```aevium
const hours = 24
const minutes = 60
const seconds = 60
print(`There are ${hours * minutes * seconds} seconds in a day`)
```

```text
There are 86400 seconds in a day
```

</details>

<details>
<summary>Solution to exercise 2</summary>

Writing `9.0`, `5.0` and `32.0` keeps everything a `number`. (Here `9`, `5` and `32` would work
too, because numbers written in the program adapt to the `number` next to them.)

```aevium
const celsius = 21.5
const fahrenheit = celsius * 9.0 / 5.0 + 32.0
print(`${celsius} °C is ${fahrenheit} °F`)
```

```text
21.5 °C is 70.7 °F
```

</details>

<details>
<summary>Solution to exercise 3</summary>

Whole-number division drops the fraction, which is exactly what we want here, and `%` gives
what is left over:

```aevium
const minutes = 135
print(`${minutes / 60} h ${minutes % 60} min`)
```

```text
2 h 15 min
```

</details>

<details>
<summary>Solution to exercise 4</summary>

The first error (E0320) says `count` is a constant, so use `let`. The second (E0304) says `+`
cannot join a string and an integer, so use a template string:

```aevium
let count = 0
count = count + 1
print(`count is ${count}`)
```

```text
count is 1
```

</details>

Next: [Chapter 3: Making decisions](03-decisions.md)
