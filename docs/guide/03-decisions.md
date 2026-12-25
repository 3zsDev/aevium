# Chapter 3: Making decisions

So far every program ran each of its lines, top to bottom. Real programs need to choose: do
this if the password is right, that if it is wrong. In this chapter you will learn to ask
questions with comparisons, act on the answers with `if` and `else`, combine questions with
`&&` and `||`, and choose between many cases with `switch`.

## Comparisons

A **comparison** asks a question about two values and answers with a `boolean`, `true` or
`false`:

| Operator | Question |
|---|---|
| `a == b` | is `a` equal to `b`? |
| `a != b` | is `a` different from `b`? |
| `a < b` | is `a` less than `b`? |
| `a <= b` | is `a` less than or equal to `b`? |
| `a > b` | is `a` greater than `b`? |
| `a >= b` | is `a` greater than or equal to `b`? |

```aevium
const age = 15
print(age == 15, age != 15)
print(age < 18, age >= 18)
print("cat" == "cat", "cat" == "Cat")
print("apple" < "banana")
```

```text
true false
true false
true false
true
```

Equality is written with **two** equals signs. One `=` means "set to" (as in `const age = 15`),
two `==` means "is it equal?". Mixing them up is one of the most common mistakes in programming;
Aevium catches it, as you will see below.

Strings compare letter by letter, like words in a dictionary, so `"apple" < "banana"`. Capital
letters count as different from small ones (and come before them), so `"cat" == "Cat"` is
`false`.

## `if`: doing something only sometimes

```aevium
const temperature = 30
if (temperature > 25) {
    print("It is hot today.")
    print("Remember to drink water.")
}
print("Have a nice day!")
```

```text
It is hot today.
Remember to drink water.
Have a nice day!
```

The shape is `if (condition) { ... }`. The **condition** in parentheses is a question with a
`boolean` answer. When it is `true`, the lines between the braces `{` and `}` run; when it is
`false`, they are skipped. Either way the program then carries on after the `}`. Change
`temperature` to `10` and only the last line is printed.

The lines between braces are called a **block**. They are indented (moved right by four spaces)
so you can see at a glance what belongs to the `if`. Aevium does not require the indentation, but
everybody uses it, and `av fmt` fixes it for you.

## `else`: doing one thing or another

`else` adds a block that runs when the condition is `false`:

```aevium
const password = "swordfish"
if (password == "swordfish") {
    print("Welcome in!")
} else {
    print("Wrong password.")
}
```

```text
Welcome in!
```

With `else if` you can ask several questions in turn. Aevium tries them from the top and runs the
block of the **first** one that is `true` (and only that one). The final `else` catches
everything that is left:

```aevium
const temperature = 18
if (temperature > 30) {
    print("hot")
} else if (temperature > 15) {
    print("warm")
} else if (temperature > 5) {
    print("chilly")
} else {
    print("cold")
}
```

```text
warm
```

18 is not above 30, but it is above 15, so `warm` is printed, and the questions below are not
even asked (18 is also above 5, but that does not matter any more).

## Conditions must be `boolean`

In some languages you can write `if (apples)` to mean "if there are any apples". Aevium does not
allow that. A condition must be a real yes-or-no answer. `apples.av`:

```text
const apples = 3
if (apples) {
    print("We have apples")
}
```

```text
error[E0301]: `if` condition must be a `boolean`
  --> apples.av:2:5
   |
 2 | if (apples) {
   |     ^^^^^^ this is an `integer`
   |
   = note: Aevium has no implicit truthiness
   = help: compare explicitly, e.g. `x != 0`
```

("Truthiness" is the name for treating values like `0` or `""` as false.) The fix is to say what
you mean, `if (apples != 0)` or `if (apples > 0)`. Being explicit removes guesswork: is a count
of `-1` "true"? Is the text `"0"`? In Aevium the question never comes up.

And here is the `=`/`==` mix-up from earlier, in `equals.av`:

```text
const answer = 42
if (answer = 42) {
    print("right")
}
```

```text
error[E0102]: expected `)`, found `=`
  --> equals.av:2:12
   |
 2 | if (answer = 42) {
   |            ^ expected `)` here
   |    - to close this `(`
   |
   = help: to compare two values, write `==` (a single `=` changes a variable)

error[E0104]: unmatched closing brace
  --> equals.av:4:1
   |
 4 | }
   | ^ this `}` has no matching `{`
```

The message points straight at the `=`, and the help line says what to write: a single `=`
cannot appear inside a condition. The second error is only a consequence of the first (Aevium lost track
of the braces after the mistake), which is why you fix the first error first.

## Combining conditions: `&&`, `||` and `!`

| Operator | True when |
|---|---|
| `a && b` | both `a` and `b` are true |
| `a \|\| b` | at least one of them is true |
| `!a` | `a` is false |

```aevium
const age = 15
const withParent = true
const isTeen = age >= 13 && age <= 19
print(isTeen)
if (age >= 18 || withParent) {
    print("You may see the film.")
}
if (!(age >= 18)) {
    print("You are not an adult yet.")
}
print(age > 10 && age < 20, !true)
```

```text
true
You may see the film.
You are not an adult yet.
true false
```

`&&` and `||` are **lazy**: they stop as soon as the answer is known. In `age >= 18 || withParent`,
if `age >= 18` is already true, `withParent` is not even looked at. This matters when the right
side would fail on its own; for example `count != 0 && total / count > 5` never divides by zero.

Notice also `const isTeen = ...`: a `boolean` is a value like any other, and you can store it in
a variable with a meaningful name. That often makes an `if` easier to read.

As in mathematics, you can also chain two comparisons: `13 <= age <= 19` means
`13 <= age && age <= 19`.

## Variables live inside their block

A variable created inside a block exists only until the end of that block. `hat.av`:

```text
const temperature = 30
if (temperature > 25) {
    const advice = "wear a hat"
}
print(advice)
```

```text
error[E0201]: cannot find `advice` in this scope
  --> hat.av:5:7
   |
 5 | print(advice)
   |       ^^^^^^ not found in this scope
```

The part of a program where a name can be used is its **scope** (now you know what the message
in chapter 1 meant). This is useful: a block can use short names for its own work without
clashing with the rest of the program. The next section shows the usual way to get a value out
of an `if`.

## Blocks have values

Here is something Aevium does that many languages do not: a block has a **value**, which is the
value of its last line. So `if`/`else` can produce a value directly:

```aevium
const n = 7
const kind = if (n % 2 == 0) { "even" } else { "odd" }
print(`${n} is ${kind}`)

const temperature = 30
const advice = if (temperature > 25) {
    const hat = "a sun hat"
    `wear ${hat}`
} else {
    "dress warmly"
}
print(advice)
```

```text
7 is odd
wear a sun hat
```

This is handy, and it means a variable that depends on a decision can still be a `const`. For a
value, the `if` needs an `else`: without one, there would be no value when the condition is
false, and Aevium reports an error.

For short choices there is also a compact form, `condition ? value_if_true : value_if_false`:

```aevium
const items = 1
print(`${items} ${items == 1 ? "item" : "items"}`)
```

```text
1 item
```

## `switch`: choosing between many cases

When you compare one value against a list of possibilities, a long `else if` chain gets tiring.
`switch` is made for that:

```aevium
const day = 6
let name: string
switch (day) {
    case 1:
        name = "Monday"
        break
    case 2:
        name = "Tuesday"
        break
    case 3:
        name = "Wednesday"
        break
    case 4:
        name = "Thursday"
        break
    case 5:
        name = "Friday"
        break
    case 6:
        name = "Saturday"
        break
    case 7:
        name = "Sunday"
        break
    default:
        name = "not a day"
}
print(name)
```

```text
Saturday
```

Each `case` is a **pattern** and the statements that run when it fits. Aevium checks the cases
from the top and uses the first pattern that fits. `break` ends the case (without it, the next
case would run too). `default:` fits anything, so it catches every value not handled by a `case`.

Patterns can do more than single values:

```aevium
function describe(age: integer): string {
    switch (age) {
        case 0: return "a newborn"
        case 1: case 2: case 3: return "a toddler"
        case 4..=12: return "a child"
        case 13..=19: return "a teenager"
        case a if a < 0: return "not born yet"
        default: return "an adult"
    }
}

print(describe(2), "/", describe(9), "/", describe(16), "/", describe(40), "/", describe(-1))
```

```text
a toddler / a child / a teenager / an adult / not born yet
```

(`describe` is a function; you will learn to write those in chapter 5. For now, read it as "a
`switch` that can be used again with different ages"; `return` ends the function, so these
cases need no `break`.)

- `case 1: case 2: case 3:` written one after the other fit any of the three values (each case
  without statements of its own shares the ones that follow).
- `4..=12` is a **range**: every whole number from 4 up to and including 12. (`4..12` would stop
  before 12; more on ranges in the next chapter.)
- `case a if a < 0:` gives the value the name `a`, then fits only if the condition after `if` is true.
  This is called a **guard**.

### When no case fits

A `switch` on a number or a string does nothing when no case fits and there is no `default:`.
`dice.av`:

```aevium
const dice = 4
switch (dice) {
    case 1: print("one"); break
    case 2: print("two"); break
    case 3: print("three"); break
}
print("done")
```

```text
done
```

Add a `default:` case when something should happen for the other values. This check becomes
more powerful in chapter 7, where you will define your own types with a fixed list of cases: a
`switch` on such a type without `default:` must name every case, and Aevium tells you exactly
which case you forgot (error E0322, "a `switch` without `default` must name every case").

`switch` also works on strings, and a case can run several lines:

```aevium
const command = "go"
switch (command) {
    case "stop":
        print("Stopping.")
        break
    case "go": case "start":
        print("Starting...")
        print("Off we go!")
        break
    default:
        print(`Unknown command: ${command}`)
}
```

```text
Starting...
Off we go!
```

## Exercises

1. Given `const year = 2024`, print whether it is a leap year. The rule: a year is a leap year
   if it can be divided by 4, except years that can be divided by 100, unless they can also be
   divided by 400. (So 2000 was a leap year, 1900 was not.) Try it with 2024, 1900 and 2000.
2. Given a score from 0 to 100, print a grade: 90 and up is `A`, 80 and up `B`, 70 and up `C`,
   60 and up `D`, below that `F`. Write it once with `if`/`else if`, then once with `switch`.
3. Rock, paper, scissors: given `const me = "rock"` and `const you = "scissors"`, print `draw`,
   `I win` or `you win`.

<details>
<summary>Solution to exercise 1</summary>

"Can be divided by 4" means "the remainder after dividing by 4 is 0":

```aevium
const year = 2024
const leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0
if (leap) {
    print(`${year} is a leap year`)
} else {
    print(`${year} is not a leap year`)
}
```

```text
2024 is a leap year
```

With 1900 it prints `1900 is not a leap year`, and with 2000 `2000 is a leap year`.

</details>

<details>
<summary>Solution to exercise 2</summary>

With `if`, check the highest grade first, so that the first matching question wins:

```aevium
const score = 84
let grade = ""
if (score >= 90) {
    grade = "A"
} else if (score >= 80) {
    grade = "B"
} else if (score >= 70) {
    grade = "C"
} else if (score >= 60) {
    grade = "D"
} else {
    grade = "F"
}
print(grade)
```

```text
B
```

With `switch` and ranges, the order does not matter:

```aevium
const score = 84
let grade: string
switch (score) {
    case 90..=100:
        grade = "A"
        break
    case 80..=89:
        grade = "B"
        break
    case 70..=79:
        grade = "C"
        break
    case 60..=69:
        grade = "D"
        break
    default:
        grade = "F"
}
print(grade)
```

```text
B
```

</details>

<details>
<summary>Solution to exercise 3</summary>

First rule out a draw, then list the three ways to win:

```aevium
const me = "rock"
const you = "scissors"
if (me == you) {
    print("draw")
} else if ((me == "rock" && you == "scissors") || (me == "scissors" && you == "paper") || (me == "paper" && you == "rock")) {
    print("I win")
} else {
    print("you win")
}
```

```text
I win
```

</details>

Next: [Chapter 4: Repeating things](04-loops.md)
