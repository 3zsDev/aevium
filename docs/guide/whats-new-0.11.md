# What's new in Aevium 0.11

Version 0.11 lets a function say what it needs and what it promises, and checks it. The language version stays 0.9:
there is nothing to run after the update, and code for 0.10 works as it is.

What changed in 0.10 is on [its own page](whats-new-0.10.md).

## Contracts

```av
function withdraw(balance: integer, amount: integer): integer
    requires amount > 0 && amount <= balance
    ensures result >= 0
{
    return balance - amount
}
```

- `requires` says what must be true when the function is called, `ensures` what it promises when it returns. `result` is
  what it gives back, `old(x)` the value `x` had when it was called.
- A broken rule stops the program with an error. A call that can never be right, such as `withdraw(100, -5)`, does not
  even build.
- `contracts` in `control/config.avc` says what is checked: `"force"` (both), `"requires"`, or `"ignore"`, with nothing of
  the rules in the program. `av test` always checks both.

[All about contracts](../reference/contracts.md).

## A function that needs no memory

`allocates nothing` after a signature: the build stops when the function, or anything it calls, could ask for memory,
and shows the way there. For interrupt handlers, sound callbacks and everything else that must not wait.
[More](../reference/contracts.md#a-function-that-needs-no-memory-allocates-nothing).

## An enum's values by name

```av
switch (shape) {
    case Shape.Circle(radius: r): print(r)      // before: Shape.Circle(_, _, r, _)
    case Shape.Dot: print("dot")
}
```

The values you do not name are left out. The way with `_` still works. [More](../reference/pattern-matching.md#values-by-name).

## Tests: only what changed

`av test` leaves out the tests that passed and that nothing has changed for: their code, the files they read and the
settings are the same. `av test --all` runs every one. [More](../reference/tools.md#only-what-changed).

## Version 0.11.1

- The compiler and the libraries now use contracts and `allocates nothing` themselves. A wrong call of a library function
  that has a rule is an error at that call, for example `daysInMonth(2026, 13)` of `internal.date` or a `count` over 8 for
  `put` of `internal.pack`; before, the result was wrong without a word.
- `parallel` uses every processor of a very large computer. On Windows it stopped at 64; on Linux, more than 1024 were not counted.
- `indexFrom` of `internal.strings` stays quick when it is called again and again on a long text.

## Version 0.11.2

A security update. Please update, also when nothing seems wrong.

- `av install npm:...` and `pylib:...` run no code of the packages when they are installed. A package that needs it says so;
  `av install --scripts npm:<name>` allows that one. [More](../reference/projects-and-settings.md)
- `av install` and `av fetch` start no program that came with the project: not its `npm`, not its Python, not one its `.npmrc` names.
  A Python environment that `av` did not make on this computer is made again.
- TLS refuses certificates below eight CA keys that became known in 2026, and everything Windows refuses, wherever it stands in the chain.
- Source with characters that turn the direction of text is an error (E0007); names with invisible letters or letters of several scripts
  get a warning (W0020, W0021).
- `unzip` refuses an archive whose entries share their bytes, and one that comes to more than 1 GiB unless the program allows more.
- `av serve` answers only `localhost`.
- Where `av` downloads Python or Node, it takes Python 3.14.11 and Node 24.24.0.
- Compile-time code has a limit for memory too.
- When two files import each other, `Math.max` could give a wrong number without a message in programs made by `av`'s own backends. It is right now:
  build such programs again.
