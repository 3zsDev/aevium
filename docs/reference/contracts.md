# Contracts: `requires` and `ensures`

> **In short.** `requires` says what must be true when a function is called, `ensures` what it promises when it
> returns. Both stand between the signature and the body. While you test, a broken rule stops the program; with
> `contracts = "ignore"` nothing of them is in the program. (Since `av` 0.11.0.)

- [Writing rules](#writing-rules)
- [What a function changed: `old`](#what-a-function-changed-old)
- [Which rules are checked: `contracts`](#which-rules-are-checked-contracts)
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

## Which rules are checked: `contracts`

A setting in `control/config.avc`, for the whole program:

| `contracts` | `requires` | `ensures` | For |
|---|---|---|---|
| `"force"` (default) | checked | checked | writing and testing |
| `"requires"` | checked | left out | most programs in use |
| `"ignore"` | left out | left out | programs where every bit of speed counts |

- What is left out is not in the program at all: it costs neither time nor space.
- `--contracts ignore` chooses for one `av run` or `av build`.
- `av test` always checks both.
- With a rule left out, the compiler does not assume that it holds. Its own checks (bounds, null, division by zero)
  stay.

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
