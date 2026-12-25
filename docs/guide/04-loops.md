# Chapter 4: Repeating things

Computers are good at doing the same thing many times without getting bored. A **loop** runs a
block of code again and again. In this chapter you will meet the `while` loop, the `for` loop
with ranges, and the two ways to cut a loop short, `break` and `continue`.

## `while`: repeat as long as something is true

```aevium
let count = 3
while (count > 0) {
    print(count)
    count -= 1
}
print("Lift off!")
```

```text
3
2
1
Lift off!
```

A `while` loop looks like an `if`: a condition, then a block. The difference is what happens at
the end of the block. An `if` carries on with the rest of the program; a `while` goes back up and
asks the question again. Step by step:

1. `count` is 3. Is `3 > 0`? Yes: print `3`, and `count` becomes 2.
2. Is `2 > 0`? Yes: print `2`, `count` becomes 1.
3. Is `1 > 0`? Yes: print `1`, `count` becomes 0.
4. Is `0 > 0`? No: the loop ends, and the program continues with `print("Lift off!")`.

Each trip through the block is called an **iteration**.

### Loops that never end

If the condition never becomes false, the loop never ends. Forget the line `count -= 1` above,
and `count` stays 3 forever: the program prints `3` until you stop it. To stop a running program,
click in the terminal and press **Ctrl+C**. Every programmer does this now and then, and it does
no harm.

## `for` with a range: counting

Counting is so common that it has its own loop:

```aevium
for (const i of 1..=5) {
    print(`${i} squared is ${i * i}`)
}
```

```text
1 squared is 1
2 squared is 4
3 squared is 9
4 squared is 16
5 squared is 25
```

Read it as "for each `i` in the numbers 1 to 5, run the block". `1..=5` is a **range**: the whole
numbers from 1 up to and including 5. Each iteration, `i` is the next number. The name `i` is a
tradition (for "index"), but you can choose any name.

There are two kinds of range:

- `a..=b` includes the end: `1..=5` is 1, 2, 3, 4, 5.
- `a..b` stops **before** the end: `0..5` is 0, 1, 2, 3, 4.

```aevium
let out = ""
for (const i of 0..5) {
    out += `${i} `
}
print(out.trim())
```

```text
0 1 2 3 4
```

(Each number is added with a space after it, so `out` ends with a space; `trim()` removes it
before printing.)

Why would you want to stop before the end? Because counting from 0 is the norm in programming
(remember that the first character of a string is at position 0). `0..n` gives exactly `n`
numbers, `0` to `n - 1`, which are the positions of something with `n` items.

The ends of a range can be variables or calculations:

```aevium
const lo = 3
const size = 4
for (const i of lo..lo + size) {
    print(i)
}
```

```text
3
4
5
6
```

A range only counts upward. Written as `5..0`, with the end below the start, it is an error that
says to add `step -1`; `5..0 step -1` counts 5, 4, 3, 2, 1. (When the ends are worked out while
the program runs, a range whose end is below its start just contains no numbers.)

The loop variable is created with `const`, so the block cannot change it. That is a protection: in
a counting loop, the loop itself is in charge of the count.

### Building up a result

A very common pattern is to start a variable before the loop and add to it in each iteration:

```aevium
let total = 0
for (const n of 1..=100) {
    total += n
}
print(`1 + 2 + ... + 100 = ${total}`)
```

```text
1 + 2 + ... + 100 = 5050
```

The variable must be created *before* the loop (with `let`, since it changes). If it were created
inside the block, it would start again at 0 in every iteration and disappear at the end of each
one.

## `for` over the characters of a string

A `for` loop can also walk through a string, one character at a time:

```aevium
let vowels = 0
for (const ch of "programming") {
    if (ch == "a" || ch == "e" || ch == "i" || ch == "o" || ch == "u") {
        vowels += 1
    }
}
print(`${vowels} vowels`)
```

```text
3 vowels
```

Each `ch` is itself a string of one character. In chapter 6 you will use the same kind of loop to
walk through lists of anything.

## The counting form of `for`

There is one more form of `for`, which you will recognize if you have seen C, Java or JavaScript.
It has three parts, separated by semicolons:

```aevium
for (let i = 10; i > 0; i -= 3) {
    print(i)
}
```

```text
10
7
4
1
```

1. `let i = 10` runs once, before the loop starts.
2. `i > 0` is the condition, checked before each iteration, as in a `while` loop.
3. `i -= 3` runs at the end of each iteration.

It is the most flexible form (it can count down, or in steps of 3), but also the easiest to get
wrong. Prefer `for (const i of a..b)` when it fits.

## `break` and `continue`

Inside any loop:

- `break` ends the loop immediately. The program continues after the loop.
- `continue` skips the rest of this iteration and goes on to the next one.

```aevium
// Find the first number above 50 that can be divided by 7.
let n = 51
while (true) {
    if (n % 7 == 0) {
        break
    }
    n += 1
}
print(`found ${n}`)

// Print the numbers from 1 to 10, skipping multiples of 3.
let out = ""
for (const i of 1..=10) {
    if (i % 3 == 0) {
        continue
    }
    out += `${i} `
}
print(out.trim())
```

```text
found 56
1 2 4 5 7 8 10
```

`while (true)` is a loop that would never end on its own; the `break` is its only way out. This
is a fine pattern when the stopping point is easiest to check in the middle of the block.

## Loops inside loops

The block of a loop can contain anything, including another loop. For each iteration of the outer
loop, the inner loop runs all the way through:

```aevium
for (const row of 1..=4) {
    let line = ""
    for (const col of 1..=4) {
        line += string(row * col).padStart(4, " ")
    }
    print(line)
}
```

```text
   1   2   3   4
   2   4   6   8
   3   6   9  12
   4   8  12  16
```

`padStart(4, " ")` adds spaces at the front of the text until it is 4 characters long, so the
columns line up.

## Exercises

1. Print every even number from 2 to 20 on one line, separated by spaces.
2. **FizzBuzz**, a classic: for the numbers 1 to 15, print `Fizz` if the number can be divided by
   3, `Buzz` if it can be divided by 5, `FizzBuzz` if both, and otherwise the number itself.
3. Draw this triangle, using a loop and the string method `repeat`:

   ```text
   *
   **
   ***
   ****
   *****
   ```

4. What is the smallest whole number whose square is greater than 2000? Find it with a loop and
   `break`.

<details>
<summary>Solution to exercise 1</summary>

Either loop over all the numbers and skip the odd ones, or (as here) count to 10 and double:

```aevium
let out = ""
for (const i of 1..=10) {
    out += `${i * 2} `
}
print(out.trim())
```

```text
2 4 6 8 10 12 14 16 18 20
```

</details>

<details>
<summary>Solution to exercise 2</summary>

Check "both" first: otherwise 15 would stop at the `Fizz` question. A `switch` with guards works
too; here is the `if` version:

```aevium
for (const n of 1..=15) {
    if (n % 3 == 0 && n % 5 == 0) {
        print("FizzBuzz")
    } else if (n % 3 == 0) {
        print("Fizz")
    } else if (n % 5 == 0) {
        print("Buzz")
    } else {
        print(n)
    }
}
```

```text
1
2
Fizz
4
Buzz
Fizz
7
8
Fizz
Buzz
11
Fizz
13
14
FizzBuzz
```

</details>

<details>
<summary>Solution to exercise 3</summary>

```aevium
for (const i of 1..=5) {
    print("*".repeat(i))
}
```

```text
*
**
***
****
*****
```

</details>

<details>
<summary>Solution to exercise 4</summary>

```aevium
let n = 1
while (true) {
    if (n * n > 2000) {
        break
    }
    n += 1
}
print(n, n * n)
```

```text
45 2025
```

The same loop without `break`: `while (n * n <= 2000) { n += 1 }`. Both are fine; use whichever
reads more clearly to you.

</details>

Next: [Chapter 5: Functions](05-functions.md)
