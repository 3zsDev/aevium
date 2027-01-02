# Contracts: `requires`, `ensures` and `invariant`

> **In short.** `requires` says what must be true when a function is called, `ensures` what it promises when it
> returns. Both stand between the signature and the body. `invariant` says what is true at every turn of a loop. While
> you test, a broken rule stops the program; with `contracts = "prove"` the compiler looks for a proof of each rule, and
> a proved rule is not in the program. (Since `av` 0.11.0; `invariant` and `"prove"` since 0.11.3.)

- [Writing rules](#writing-rules)
- [What a function changed: `old`](#what-a-function-changed-old)
- [What stays true in a loop: `invariant`](#what-stays-true-in-a-loop-invariant)
- [Which rules are checked: `contracts`](#which-rules-are-checked-contracts)
- [Rules that are proved: `"prove"`](#rules-that-are-proved-prove)
- [Mistakes found while building](#mistakes-found-while-building)
- [What a rule may be](#what-a-rule-may-be)
- [Contract, `if` or `assert`?](#contract-if-or-assert)
- [A function that needs no memory: `allocates nothing`](#a-function-that-needs-no-memory-allocates-nothing)

## Writing rules

```aevium
function withdraw(balance: integer, amount: integer): integer
    requires amount > 0
    requires amount <= balance
    ensures result >= 0
{
    return balance - amount
}

print(withdraw(100, 30))
```

```text
70
```

- `requires <condition>`: the caller must see to it. If it is broken, the call is wrong.
- `ensures <condition>`: the function promises it. If it is broken, the function itself is wrong. `result` is the
  value the function gives back.
- A function may have any number of rules, in any order. They are checked from top to bottom: `requires` before the
  body, `ensures` at each `return` and at the end.
- Rules go on functions, methods, constructors and `=>` functions (`function half(n: integer): integer requires
  n % 2 == 0 => n / 2`). A lambda, a generator, an `extern` function and a method without a body cannot have any.
- `requires`, `ensures`, `result` and `old` mean this only here. Elsewhere they are names like any other.

A broken rule stops the program like [`panic`](errors.md#panic-and-assert), and points at the rule:

```aevium fails
function half(n: integer): integer
    requires n % 2 == 0
{
    return n / 2
}

for (const n of [4, 5]) { print(half(n)) }
```

```text
2

panic: `half` was called in a way that this `requires` rule does not allow
 --> main.av:2:14
   |
 2 |     requires n % 2 == 0
   |              ^

stack trace (most recent call first):
    0: half             at main.av:2:14
    1: <top level>      at main.av:7:33
```

`av run` and `av test` show the call in the stack trace. A program made by `av build` prints the message and the rule.

## What a function changed: `old`

In an `ensures`, `old(x)` is the value `x` had when the function was called:

```aevium
class Account {
    declare { balance: integer }

    function deposit(amount: integer)
        requires amount > 0
        ensures this.balance == old(this.balance) + amount
    {
        this.balance += amount
    }
}

const a = Account { balance: 100 }
a.deposit(50)
print(a.balance)
```

```text
150
```

`old` keeps numbers, texts, `boolean`s, enum values and `value class` values. An array or an object would be the same
object as at the end, with the changes in it, so `old(xs)` is an error: keep the part the rule is about, such as
`old(xs.length)`.

## What stays true in a loop: `invariant`

`invariant <condition>` stands at the start of a loop's body, before everything else. It says what is true whenever a
turn starts:

```aevium
function sumOfOdd(n: integer): integer
    requires n >= 0 && n < 1000
    ensures result >= n
{
    let sum = 0
    for (const i of 0..n) {
        invariant sum >= i
        sum += 2 * i + 1
    }
    return sum
}

print(sumOfOdd(5))
```

```text
25
```

- It works in every loop: `for`, `while` and `do`. A loop may have any number of them, one after the other.
- It is checked at the start of each turn. A broken one stops the program and points at the rule.
- It can use the variables of the function and the variable of the loop. `old` and `result` have no meaning here.
- `invariant` means this only there. `invariant(x)`, without a space, is a call of a function of that name.
- While a loop checks a rule as it runs, it keeps the checks of its indexes too, and is slower than without one. With `"prove"` (when
  the rule is proved), `"requires"` or `"ignore"` the rule is not in the loop, and the compiler leaves out what it can.
- It is there for proofs: without it, a proof knows nothing of what a loop changes.

## Which rules are checked: `contracts`

A setting in `control/config.avc`, for the whole program:

| `contracts` | `requires` | `ensures`, `invariant` | For |
|---|---|---|---|
| `"prove"` | checked where not proved | checked where not proved | programs that have to be right |
| `"force"` (default) | checked | checked | writing and testing |
| `"requires"` | checked | left out | most programs in use |
| `"ignore"` | left out | left out | programs where every bit of speed counts |

- What is left out is not in the program at all: it costs neither time nor space.
- `--contracts ignore` chooses for one `av run` or `av build`.
- `av test` always checks every rule, also one that `"prove"` proves.
- With a rule left out, the compiler does not assume that it holds. Its own checks (bounds, null, division by zero)
  stay.

## Rules that are proved: `"prove"`

With `contracts = "prove"` in `control/config.avc`, `av build` and `av check` look for a proof of each rule: of each
`requires` at every call, of each `ensures` at every `return`, and of each `invariant` for every turn.

- **Proved:** the check is not in the program. It costs nothing, and it cannot fail.
- **Broken for some values:** an error (E0466), with values that were tried and do break the rule.
- **Neither:** the rule is checked while the program runs, as with `"force"`, and the build lists it (W0022). It may still
  hold; the compiler only did not find out. Where it can, the list says what is missing, such as "`size` has no `ensures`, so
  nothing is known of what it gives back".

`unproved = "error"` beside it makes each rule of the third kind an error (E0467). The default is `"check"`.

```aevium
function next(n: integer): integer
    ensures result > n
    => n + 1

print(next(1))
```

```text
2
```

With `"prove"` this is an error: for the largest `integer`, 9223372036854775807, `n + 1` wraps around to the smallest. With
`requires n < 1000` the rule holds, and is proved.

### What can be proved

- Whole numbers of every size with `+`, `-`, `*`, `/`, `%`, `&`, `|`, `^`, `~`, `>>`, `>>>`, `Math.min`, `Math.max`,
  `Math.abs` and comparisons. Of the bits of a number, only how large it can be is known.
  `a + b` counts as the sum only where it is certain that it fits. Products of two variables, as in `y * width + x`, often
  are proved when the limits of both are known; products of three are not.
- Lengths of arrays and texts, also of `slice`, `map`, `filter` and `concat` of an array; elements that were just read or written;
  whether a map or set has a key, after `has`, `get`, `set`, `add` or `delete`.
- `boolean`s, `null`, the variants of an enum, and whether two values are equal.
- `number` only in comparisons, where a NaN is not above, below or equal to anything.
- `xs.every(...)` with a condition on numbers, texts or `boolean`s.

To get a proof, say what it needs:

- **Of a call, only its rules are known**, not what is in the function. A function whose result matters needs an `ensures`.
  Only a function without rules that gives back one short expression, such as `=> n + 1`, is looked into.
- **Of a loop, only its `invariant`s are known**, what it does not change, and that a variable with nothing but `i += 1` (or
  another plain number) stays between where it starts and where the loop ends.
- What a call, another name for the same object, a lambda or a `ref` may have changed is not known any more: fields, lengths,
  elements. Keep the value in a `const`, or ask again with an `if`.
- Top-level variables that change are never known.
- **Interrupts and tasks:** in a kernel, firmware, a shared library, and any program with an interrupt handler, a callback for
  C, `fnptr`, `asm` or `mem.data`, memory can change between any two steps, so there a field, an element, a length or a
  captured variable is known only once it is copied into a `const`; tasks have copies of their own, and nothing is known
  of what comes from another task.
- `assert(condition)` is always checked, so a proof may use it.

### What a proof says, and what it does not

It says: **if the function returns, the rule holds, for every value its types allow.** It does not say

- that the function returns. It may run forever, call itself without an end, or stop with an error or for want of memory;
- that the rule is the one you meant. A rule that says too little is easy to prove;
- anything about `extern` functions, `asm` and memory that devices change: they are taken at their word, or as unknown;
- that the compiler, the C compiler or the processor makes no mistake. The proof is about the program as it is written.

`av test` still checks every rule. When a test breaks a proved rule, the compiler is wrong: please report it.

In a shared library, a kernel or firmware, other code may call the functions. There each `requires` stays in the program,
proved or not. For JavaScript, WebAssembly in a browser and Python nothing is proved, because whole numbers do not wrap
around at 64 bits there; every rule stays checked.

## Mistakes found while building

A call that breaks a `requires` whatever the program does is an error when the program is built (E0463):

```aevium fails
function setLevel(level: integer)
    requires level >= 0 && level <= 100
{
    print(level)
}

setLevel(101)
```

## What a rule may be

A rule works something out and changes nothing: it may be left out, and the program must do the same without it. So a
rule cannot set a variable, call `print`, change an array, wait, or call something the compiler cannot look into
(E0462). It can call your own functions when these change nothing either:

```aevium
function isSorted(xs: integer[]): boolean {
    for (const i of 1..xs.length) {
        if (xs[i - 1] > xs[i]) { return false }
    }
    return true
}

function smallest(xs: integer[]): integer
    requires xs.length > 0 && isSorted(xs)
    => xs[0]

print(smallest([1, 4, 9]))
```

```text
1
```

## Contract, `if` or `assert`?

| Use | For |
|---|---|
| `requires` / `ensures` | mistakes in the program: a wrong call, a function that does not do what it says |
| `if` with an error | input: what a user types, a file, the network. **Never a contract**: `"ignore"` would take the check away |
| `assert(condition)` | what must be checked every time, also in the finished program |

## A function that needs no memory: `allocates nothing`

Some code must not ask for memory: an interrupt handler, code that runs while memory is being cleaned up, a sound
callback. `allocates nothing` stands beside the rules, and `av build` refuses the program when the function, or
anything it calls, could ask for memory (E0464):

```aevium target=x86
class Ring {
    declare {
        room: integer[]
        at: integer
    }

    function put(n: integer): boolean
        allocates nothing
    {
        if (this.at == this.room.length) { return false }
        this.room[this.at] = n
        this.at += 1
        return true
    }
}

const r = Ring { room: [0, 0], at: 0 }
print(r.put(3), r.put(4), r.put(5))
```

```text
true true false
```

- These need memory: a new object or array, `push` on an array, joining texts and `${...}`, a value of type `any`, a
  function made in the function. Make what is needed beforehand.
- The error shows the way there, function by function.
- A call through a function value or an interface cannot be followed, so it is refused too. Call the function by name.
- What happens on the way to a `panic` does not count: the program ends there.
- Code in a separate assembly file or in a library written in another language is not looked at. A call of it is taken as
  one that needs no memory.
- The finished machine code is looked at, so the answer is exact for the target. A function that returns two values, for
  example, needs no memory on x86-64 and 64-bit ARM, and does on 32-bit x86.
- It is checked by `av build` and `av run` for `-t x86` and `-t arm64`, not by `av check` and not for other targets, and
  the setting `contracts` does not change it. A function that nothing calls is not in the program, so it is not looked at.
