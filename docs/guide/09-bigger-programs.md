# Chapter 9: Bigger programs

The programs so far fit in one file of a few dozen lines. Real programs are bigger: hundreds or
thousands of lines. In this chapter you will learn how to split a program into several files, how
to set up a **project** with `av new`, how to write **tests** that check your code automatically,
and how to use Aevium's **built-in library** to work with files, JSON, random numbers and time.

## Splitting a program into files

Each `.av` file has its own names. A file can share a name with other files by marking it
`export`, and another file takes it with `import`. Put these two files in the same folder.

`shapes.av`:

```text
export class Rect {
    declare {
        w: number
        h: number
    }
}

export function area(r: Rect): number => r.w * r.h

export const UNIT = 1.0

function helper(): string => "only used inside shapes.av"
```

`main.av`:

```text
import { Rect, area } from "./shapes.av"
import * as shapes from "./shapes.av"

const r = Rect { w: 2.0, h: 3.0 }
print(area(r), shapes.area(r), shapes.UNIT)
```

Run the file that starts the program:

```text
av main.av
```

```text
6.0 6.0 1.0
```

There are two ways to import:

- `import { Rect, area } from "./shapes.av"` takes the listed names, which can then be used
  directly.
- `import * as shapes from "./shapes.av"` takes everything the file exports, under one name:
  `shapes.area(...)`, `shapes.UNIT`. This makes it clear where each name comes from.

The text in quotes is the path to the file, relative to the file doing the importing; `./` means
"in the same folder". `internal.fs` and friends (later in this chapter) are imported the same way, but
without quotes.

Names without `export` stay private to their file. That is a feature: `shapes.av` can have
helpers that nobody else depends on, and can change them freely. Trying to import one
(`bad.av`):

```text
import { helper } from "./shapes.av"
```

```text
error[E0405]: `helper` is not exported from `shapes.av`
  --> bad.av:1:10
   |
 1 | import { helper } from "./shapes.av"
   |          ^^^^^^ not exported
   |
   = help: add `export` before its declaration in `shapes.av`
```

How to split a program is a judgment call. A good rule is one file per topic: everything about
shapes in one file, everything about saving and loading in another.

## Projects

For anything bigger than a single file, let `av` set up a **project**: a folder with a standard
layout. Run this in the folder where you keep your programs:

```text
av new scores
```

```text
Created scores in `scores`

    control/package.avm
    control/config.avc
    src/main.av
    src/greet.av
    tests/greet_test.av
    .gitignore
    README.md

Next:
    cd scores
    av run
    av test
```

What it created:

- `control/package.avm`: what the project is: its name, which file starts it
  (`entry = "src/main.av"`), and which version of the Aevium language its code is written in
  (`language = "0.8"`). When a newer `av` reads the language differently, it tells you, and
  `av fix` updates the code for you.
- `control/config.avc`: how its code is read, built and formatted. For example
  `typing = "static"` makes every variable say its type, and `[build] target = "native"` makes
  `av run` compile to a program. Each setting is explained inside the file.
- `src/`: the program's code. `main.av` imports a function from `greet.av` to show how files work
  together.
- `tests/`: tests for the code (see below).
- `README.md`: a description of the project, for people. `.gitignore`: a list of generated files
  for the version-control tool Git to ignore.

Inside the project folder, `av run` (with no file name) runs the entry file, and `av check` checks
the entry file and every file it imports.

Let us add a file with some real work, `src/stats.av`:

```text
/**
 * The average of some scores (0.0 for none).
 */
export function average(scores: integer[]): number {
    if (scores.isEmpty()) {
        return 0.0
    }
    return number(scores.sum()) / number(scores.length)
}

/**
 * The scores that are at least `limit`.
 */
export function passing(scores: integer[], limit: integer = 50): integer[] {
    return scores.filter(s => s >= limit)
}
```

A comment that starts with `/**` and ends with `*/`, with ` * ` before each line (as in
TypeScript's JSDoc), documents the function below it. Editors show it when you hover over the
function, and `av doc` turns these comments into documentation.

Then change `src/main.av` to use it:

```text
import { greet } from "./greet.av"
import { average, passing } from "./stats.av"

function main() {
    print(greet("world"))
    const scores = [72, 45, 90, 38, 66]
    print(`average: ${average(scores)}`)
    print(`passing: ${passing(scores)}`)
}
```

```text
av run
```

```text
Hello, world!
average: 62.2
passing: [72, 90, 66]
```

## Tests

How do you know `average` is right? You could run the program and look. But each time you change
something, you would have to look again, at everything. **Tests** do the looking for you: small
functions that call your code and check the answers. You write them once and run them whenever you
like, in a second.

In an Aevium project, a test is a function in the `tests/` folder whose name starts with `test`
and that takes no parameters. Create `tests/stats_test.av`:

```text
import { average, passing } from "../src/stats.av"
import { assertEq } from internal.test

function testAverage() {
    assertEq(average([1, 2, 3]), 2.0)
    assertEq(average([]), 0.0)
}

function testPassing() {
    assertEq(passing([72, 45, 90]), [72, 90])
    assertEq(passing([72, 45, 90], limit: 80), [90])
}
```

`assertEq(actual, expected)` checks that the first value equals the second. (`../src/stats.av`
means: go up one folder from `tests/`, then into `src/`.) Run all tests with:

```text
av test
```

```text

tests/greet_test.av (1 test)
  ok   testGreet 0.1 ms

tests/stats_test.av (2 tests)
  ok   testAverage 0.1 ms
  ok   testPassing 0.0 ms

test result: ok. 3 passed; 0 failed (0.00s)
```

(The times will be different on your computer.) Now suppose we got an expectation wrong, and
wrote `[72, 45, 90]` as the expected result of the first `passing` check:

```text

tests/greet_test.av (1 test)
  ok   testGreet 0.1 ms

tests/stats_test.av (2 tests)
  ok   testAverage 0.1 ms
  FAIL testPassing 0.0 ms
      panic: assertEq failed: expected [72, 45, 90], got [72, 90]
       --> tests/stats_test.av:10:5
         |
      10 |     assertEq(passing([72, 45, 90]), [72, 45, 90])
         |     ^^^^^^^^
      
      stack trace (most recent call first):
          0: testPassing      at tests/stats_test.av:10:5

failures:
    tests/stats_test.av: testPassing

test result: FAILED. 2 passed; 1 failed (0.01s)
```

Each test runs separately, so one failure does not stop the others, and the report shows exactly
which check failed, with the expected and the actual value. A failing test means that either the
code or the test is wrong; here it was the test, but often it will be the code, and you will have
caught a bug before anybody else did.

Good habits: test the ordinary cases, and also the edge cases (an empty array, zero, a negative
number), because that is where bugs like to hide. And when you find a bug, first write a test that
shows it, then fix the code; the test makes sure it never comes back.

Two more things `av test` can do. With many tests, run only some of them by giving a part of
their name: `av test tests/ passing` (or `av test --filter passing`) runs the tests with
`passing` in their name and says how many it left out. And if several tests of a file need the
same preparation, put it in a function named `beforeEach`; it runs before every test of that
file, and a function named `afterEach` runs after every test, also after a failing one.

To see how fast a piece of code is, write a function whose name starts with `bench` (no
parameters) and run `av bench`: it calls the function again and again for half a second and
prints how long one call takes.

### Tidy code: `av fmt`

`av fmt` tidies every `.av` file in the project: the indentation, one space around operators
such as `+` and `=`, a space after each comma, no spaces at the ends of lines, and never more
than one blank line in a row. It does not join or split lines, and it cannot change what a
program does. `av fmt --check` only reports which files would change.

## The built-in library

Aevium comes with a **built-in library**: modules of ready-made functions for common jobs. You
import a module with `import * as name from internal.module`, or single functions with
`import { functionName } from internal.module`. `av internal` lists all modules, and `av internal fs` (for
example) shows every function in one module with a short explanation.

`Math` is a global, as in JavaScript: there is nothing to import.

```aevium
print(Math.PI, Math.sqrt(16.0), Math.max(3, 9), Math.abs(-5))
print(Math.floor(2.7), Math.round(2.5), Math.hypot(3.0, 4.0))
```

```text
3.141592653589793 4.0 9 5
2.0 3.0 5.0
```

`Math.max`, `Math.min`, `Math.abs` and `Math.pow` keep whole numbers whole: `Math.max(3, 9)` is
`9`, while `Math.max(3.0, 9.0)` is `9.0`.

### Files: `internal.fs`

Programs often need to save things so they are still there next time. `internal.fs` (file system)
reads and writes files:

```aevium
import * as fs from internal.fs

const name = "aevium_guide_notes.txt"
fs.writeFile(name, "buy milk\n")
fs.appendFile(name, "call Ada\n")
const text = fs.readFile(name)
print(text.lines())
print(fs.exists(name))
fs.remove(name)
print(fs.exists(name))
```

```text
["buy milk", "call Ada"]
true
false
```

- `writeFile` creates the file, or replaces everything in it.
- `appendFile` adds to the end.
- `readFile` gives back the whole contents as one string; `lines()` splits it into an array of
  lines.
- `remove` deletes the file. (This example cleans up after itself; a real program would keep its
  file, of course.)

The name is a path relative to the folder the terminal is in when you run the program. Reading a
file that does not exist is an error you can catch:

```aevium
import * as fs from internal.fs

try {
    const text = fs.readFile("no_such_file_here.txt")
    print(text)
} catch (e) {
    print("could not read it:", e.message)
}
```

```text
could not read it: cannot read `no_such_file_here.txt`: no such file or folder
```

### JSON: `internal.json`

**JSON** is a popular text format for structured data. Almost every programming language and web
service can read and write it, which makes it a good choice for saving your data or exchanging it
with other programs. `json.stringify` turns a value into JSON text, and `json.parse` turns JSON
text back into a value. If you say what type you expect, Aevium checks the JSON against it and
builds a real value of that type:

```aevium
import * as json from internal.json

class Pet {
    declare {
        name: string
        age: integer
        tags: string[]
    }
}

const rex = Pet { name: "Rex", age: 3, tags: ["good", "loud"] }
const text = json.stringify(rex)
print(text)

const back: Pet = json.parse(text)
print(back.name, back.age + 1)

try {
    const broken: Pet = json.parse("{\"name\": \"Tom\", \"age\": \"old\", \"tags\": []}")
    print(broken.name)
} catch (e) {
    print(e.message)
}
```

```text
{"name":"Rex","age":3,"tags":["good","loud"]}
Rex 4
JSON does not match: expected integer at $.age, found string
```

The error message says exactly where the JSON did not fit: `$.age` means "the field `age` of the
whole value", which held a string where the type says `integer`. `json.stringify(value, 2)`
spreads the text over several lines, indented by 2 spaces, which is easier for people to read.

Together with `internal.fs`, this is all you need to save a program's data in a file and load it again
next time.

### Random numbers: `internal.random`

Games and simulations need chance. `random.int(min, max)` gives a whole number from `min` up to,
but not including, `max`; so a die roll is `random.int(1, 7)`. The output of this example is the
same every time, because it only prints facts that are always true:

```aevium
import * as random from internal.random

let allOk = true
for (const i of 0..1000) {
    const roll = random.int(1, 7)
    if (roll < 1 || roll > 6) {
        allOk = false
    }
}
print("every roll was between 1 and 6:", allOk)

const colors = ["red", "green", "blue"]
const pick = random.choice(colors)
print("picked one of the colors:", colors.includes(pick))

// A generator made with seeded(n) gives the same numbers every time.
const one = random.seeded(7)
const first = [one.int(0, 100), one.int(0, 100), one.int(0, 100)]
const two = random.seeded(7)
const again = [two.int(0, 100), two.int(0, 100), two.int(0, 100)]
print("same sequence from the same seed:", first.join(",") == again.join(","))
```

```text
every roll was between 1 and 6: true
picked one of the colors: true
same sequence from the same seed: true
```

`random.shuffle(xs)` mixes up an array, and `random.random()` gives a `number` from 0.0 up to (not
including) 1.0. All of these come from the operating system's secure generator, so nobody can guess
them: they are fine for passwords too. `random.seeded(n)` is useful for tests and for finding
bugs: with a fixed seed, a "random" program does exactly the same thing every run.

### Time: `internal.time`

Computers count time in **milliseconds** (thousandths of a second) since the start of 1970, a
convention that almost all systems share. `time.now()` gives the current time that way, and
`time.iso` turns such a number into readable text (in UTC, the time at longitude 0):

```aevium
import * as time from internal.time

print(time.iso(0))
const newYear = time.parseIso("2027-01-01")
const day = 24 * 60 * 60 * 1000
print(time.iso(newYear - day))

const start = time.clock()
let total = 0
for (const i of 0..100000) {
    total += i
}
const elapsed = time.clock() - start
print(total, elapsed >= 0.0)
```

```text
1970-01-01T00:00:00.000Z
2026-12-31T00:00:00.000Z
4999950000 true
```

`time.clock()` is meant for measuring how long something takes: subtract a reading taken before
from one taken after. (This example prints only `elapsed >= 0.0`, because the exact time differs
on every run.) `time.sleep(ms)` pauses the program.

### More modules

Run `av internal` for the full list. A few more you may find useful:

- `internal.text`: `format(x, digits)` shows a number with a fixed number of decimals, for example
  `format(3.14159, 2)` is `"3.14"`; `toBase(255, 16)` is `"ff"`; `isDigit(s)` and `isLetter(s)`
  check what kind of characters a text has.
- `internal.path`: building and taking apart file paths (`join`, `basename`, `stem`, `normalize`, ...).
- `internal.fs` has more than reading and writing: `readLines`, `copy`, `rename`, `size`, `walk` (every
  file under a folder) and `removeAll` (deletes a whole folder: there is no undo).
- `internal.process`: the program's command-line arguments, environment variables, running other
  programs (`run`, `exec`), `write(text)` to print without ending the line, and reading what the
  user types. (For simple questions there is also the built-in `input("What is your name? ")`,
  which shows the question, waits for the user to type a line and press Enter, and returns the line
  as a `string`.)
- `internal.regex`: searching text with patterns.

```aevium
import { format } from internal.text

const price = 19.0 / 3.0
print(price, format(price, 2))
```

```text
6.333333333333333 6.33
```

## Exercises

These exercises use several files, so their solutions are shown as files rather than run here.
Do try them for real.

1. Make a project with `av new temps`. In `src/convert.av`, export `cToF(c: number): number` and
   `fToC(f: number): number`. Use them from `src/main.av`, and write tests for both, including
   that converting there and back gives the original number.
2. Write a single-file program that keeps a list of tasks in a JSON file: it loads the list if the
   file exists (or starts with an empty one), adds a task, saves the list, and prints all tasks.
   Run it a few times and watch the list grow.

<details>
<summary>Solution to exercise 1</summary>

`src/convert.av`:

```text
export function cToF(c: number): number => c * 9.0 / 5.0 + 32.0

export function fToC(f: number): number => (f - 32.0) * 5.0 / 9.0
```

`src/main.av`:

```text
import { cToF, fToC } from "./convert.av"

function main() {
    print(`20 C is ${cToF(20.0)} F`)
    print(`212 F is ${fToC(212.0)} C`)
}
```

```text
20 C is 68.0 F
212 F is 100.0 C
```

`tests/convert_test.av`:

```text
import { cToF, fToC } from "../src/convert.av"
import { assertEq } from internal.test

function testKnownValues() {
    assertEq(cToF(0.0), 32.0)
    assertEq(cToF(100.0), 212.0)
    assertEq(fToC(32.0), 0.0)
}

function testRoundTrip() {
    assertEq(fToC(cToF(37.0)), 37.0)
}
```

```text

tests/convert_test.av (2 tests)
  ok   testKnownValues 0.1 ms
  ok   testRoundTrip 0.0 ms

tests/greet_test.av (1 test)
  ok   testGreet 0.0 ms

test result: ok. 3 passed; 0 failed (0.00s)
```

Be careful when comparing `number`s that went through several calculations: as chapter 2 showed,
they can be off by a tiny amount. This round trip happens to come out exact; for others, check that
the difference is small, for example `assert(Math.abs(result - expected) < 0.000001)`.

</details>

<details>
<summary>Solution to exercise 2</summary>

`tasks.av`:

```text
import * as fs from internal.fs
import * as json from internal.json

const file = "tasks.json"

let tasks: string[] = []
if (fs.exists(file)) {
    tasks = json.parse(fs.readFile(file))
}

tasks.push(`task number ${tasks.length + 1}`)
fs.writeFile(file, json.stringify(tasks, 2))

for (const t of tasks) {
    print("-", t)
}
```

Running `av tasks.av` three times prints, the third time:

```text
- task number 1
- task number 2
- task number 3
```

and `tasks.json` contains:

```text
[
  "task number 1",
  "task number 2",
  "task number 3"
]
```

</details>

Next: [Chapter 10: Where to go next](10-next-steps.md)
