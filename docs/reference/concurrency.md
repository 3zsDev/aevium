# Concurrency: tasks and channels

> **In short.** `spawn { ... }` starts a *task*: a piece of the program that runs while the rest
> goes on. Tasks do not share data. A task gets its own copies of the values it uses, and values
> travel from task to task through a `Channel<T>` (`send`, `receive`) or come back as the task's
> result (`task.wait()`). `parallel(items, f)` calls `f` for every item at the same time and
> gives the results in order. Because nothing is shared, two tasks can never change the same
> object at the same moment, and there are no locks. In native and x86 code tasks run on several
> processor cores; on the interpreter, JavaScript and WebAssembly they take turns.

**On this page**

- [Starting a task: `spawn`](#starting-a-task-spawn)
- [What a task may use](#what-a-task-may-use)
- [Channels](#channels)
- [`select`: whichever channel has something first](#select-whichever-channel-has-something-first)
- [Stopping a task: `task.cancel()`](#stopping-a-task-taskcancel)
- [`parallel(items, f)`](#parallelitems-f)
- [`sleep(milliseconds)`](#sleepmilliseconds)
- [What can go to another task](#what-can-go-to-another-task)
- [Errors in tasks](#errors-in-tasks)
- [The end of a program](#the-end-of-a-program)
- [When no task can go on](#when-no-task-can-go-on)
- [What is ordered and what is not](#what-is-ordered-and-what-is-not)
- [Targets](#targets)
- [How it works](#how-it-works)
- [The names are ordinary names](#the-names-are-ordinary-names)
- [What is missing](#what-is-missing)
- [Common mistakes](#common-mistakes)

## Starting a task: `spawn`

`spawn { ... }` starts the block as a task and goes on at once with the next line. Its value is
a `Task<T>`, where `T` is the type of the block's value (`Task<void>` when the block gives
none).

### `task.wait()`

`wait()` waits until the task has ended and gives its result. It can be called more than once;
each call gives a copy of the result.

```aevium
function countPrimes(limit: integer): integer {
    let count = 0
    for (let n = 2; n < limit; n++) {
        let prime = true
        for (let d = 2; d * d <= n; d++) {
            if (n % d == 0) {
                prime = false
                break
            }
        }
        if (prime) {
            count++
        }
    }
    return count
}

const small = spawn { countPrimes(1000) }
const large = spawn { countPrimes(20000) }
// Both tasks are counting now.
print(small.wait(), large.wait())
```

```text
168 2262
```

`return` inside the block ends the task with that value. A task that is never waited for still
runs to its end: see [the end of a program](#the-end-of-a-program).

### `task.waitWithin(milliseconds)`

Waits for the task for at most that long. Gives its result, or `null` when the time ran out;
the task goes on either way, and can be waited for again. A task that failed raises its error,
as `wait()` does. For a `Task<void>` (a block that gives nothing) the answer is a `boolean`:
whether the task ended in time. (For a `Task<T || null>`, a `null` result looks the same as "not
yet".)

```aevium
const go = Channel<integer>()
const slow = spawn { go.receive() * 2 }
print(slow.waitWithin(5))
go.send(21)
print(slow.waitWithin(10000))

const quiet = spawn {
    const n = go.receive()
}
print(quiet.waitWithin(5))
go.send(1)
print(quiet.waitWithin(10000))
```

```text
null
42
false
true
```

`spawn` is a word only directly before a `{` on the same line. Everywhere else it is an
ordinary name.

## What a task may use

A task may use the `const` values around it, and gets **its own copy** of each one when it
starts: of the whole value, with everything it holds. Changing the copy changes nothing outside
the task, and the other way round.

```aevium
const list = [1, 2, 3]
const longer = spawn {
    list.push(4)
    list.length
}
print(longer.wait(), list)
```

```text
4 [1, 2, 3]
```

So that the copy is all there is to it, three things cannot be used in a task's block:

- **A `let` variable.** The task would not see later changes, and the code around it would not
  see the task's. Copy it into a `const` first; to get something back, use the task's result or
  a channel.

```aevium fails
let total = 0
const t = spawn { total += 1 }
t.wait()
print(total)
```

```text
error[E0480]: a task cannot use the variable `total`, which can change
  --> main.av:2:19
   |
 1 | let total = 0
   |     ----- a top-level variable, declared with `let` here
 2 | const t = spawn { total += 1 }
   |                   ^^^^^ used in the task here
   |
   = note: a task gets its own copy of what it uses, so the two would not see each other's changes
   = help: copy it first: `const now = total`, and use `now` in the task; to get a result back, use the task's value (`.wait()`) or a `Channel`
```

- **`this`** (and `self`): the object would be shared. Copy the fields the task needs into
  `const`s.
- **A `ref`**: it is another name for a place of the task that made it.

**Top-level variables belong to the main task.** Written directly in a task's block, a top-level
`const` is copied like any other. A *function* that a task calls, however far down, must not
use a top-level variable, with one exception: a `const` number, boolean, string or channel may
be read from anywhere, because it cannot change.

```aevium fails
const LIMIT = 3                 // a simple constant: fine everywhere
let done = 0                    // belongs to the main task

function work(n: integer): integer {
    done += 1
    return n * LIMIT
}

const t = spawn { work(2) }
print(t.wait())
```

```text
error[E0483]: a task cannot use the top-level variable `done`
  --> main.av:5:5
   |
 5 |     done += 1
   |     ^^^^ used here, in `work`
...
 9 | const t = spawn { work(2) }
   |           ----- this task runs `work`
   |
   = note: top-level variables belong to the main task; another task may only read a `const` number, boolean, string or channel
   = help: give `work` the value as a parameter, so that the task gets a copy of its own
```

The built-in library can be used in tasks, all of it. Its settings are numbers and booleans that
every task shares: the color choice of `term.setColor` and the level of `log.setLevel` apply
to every task, whichever task sets them. The default logger *object* belongs to the main task
(an object cannot be shared): in another task, `log.info` and the others write to the error
output at the level of `log.setLevel`, `log.defaultLogger()` gives a new logger of that task's
own, and `log.setDefaultLogger` stops the task with an error.

```aevium
import * as log from internal.log
import * as term from internal.term

term.setColor(false)
log.setLevel(log.WARN)
const t = spawn {
    log.info("not shown: below the level")
    term.red("plain: color is off for every task")
}
print(t.wait())
```

```text
plain: color is off for every task
```

Give the function what it needs as a parameter instead, and count in the task that owns the
variable:

```aevium
const LIMIT = 3
let done = 0

function work(n: integer): integer {
    return n * LIMIT
}

const t = spawn { work(2) }
print(t.wait())
done += 1
print(done)
```

```text
6
1
```

## Channels

A `Channel<T>` carries values of type `T` from one task to another. Any number of tasks can
send to a channel and receive from it. A channel is the one thing that tasks share: a task that
uses a channel from outside, or receives one, has the same channel, not a copy.

### `Channel<T>(capacity?)`

Makes a channel. Without a capacity it takes any number of values, and `send` never waits. With
one (`Channel<integer>(16)`, at least 1), `send` waits while that many values are waiting to be
received, so a fast sender cannot run far ahead of a slow receiver. Where the type is known
from the declaration, it need not be repeated: `const c: Channel<string> = Channel()`.

### `channel.send(value)`

Puts a copy of `value` into the channel. Waits while a channel with a capacity is full. Sending
to a closed channel is an error.

### `channel.receive()`

Takes the next value out of the channel; waits until there is one. On a channel that is closed
and empty it is an error (`receive on a closed channel`).

```aevium
const lengths = Channel<integer>()
const words = ["task", "channel", "parallel"]
for (const word of words) {
    spawn { lengths.send(word.length) }
}
let total = 0
for (const _ of words) {
    total += lengths.receive()
}
print(total)
```

```text
19
```

### `channel.close()`

Says that nothing more will be sent. The values already in the channel can still be received.
Tasks that wait in `receive` or `send` are woken up. Closing twice does nothing.

### `for (const x of channel)`

Takes every value until the channel is closed and empty. This is how a task works through a
channel of jobs.

```aevium
const squares = Channel<integer>(2)
spawn {
    for (const n of 1..=5) {
        squares.send(n * n)
    }
    squares.close()
}
for (const s of squares) {
    print(s)
}
```

```text
1
4
9
16
25
```

### `channel.tryReceive()`

Takes the next value if one is there right now, and never waits: `null` when the channel is
empty (open or closed). (For a `Channel<T || null>`, a `null` that was sent looks the same as
"nothing there".) To wait, use `receive()`, `receiveWithin(ms)` or a `for` loop over the channel.

```aevium
const jobs = Channel<integer>()
print(jobs.tryReceive())
jobs.send(7)
print(jobs.tryReceive(), jobs.tryReceive())
```

```text
null
7 null
```

On the interpreter, JS and wasm, tasks take turns only where one waits: a loop that does nothing
but call `tryReceive()` never lets the sending task run. Wait with `receiveWithin(ms)` or
`sleep(ms)` in such a loop.

(Before language 0.6, `tryReceive()` waited while the channel was open and gave `null` only when
it was closed and empty. A project recorded as 0.5 keeps that meaning until `av fix`, which lists
each call.)

### `channel.receiveWithin(milliseconds)`

Waits for the next value for at most that long. Gives `null` when none came in time, or the
channel is closed and empty.

```aevium
const news = Channel<string>()
spawn {
    sleep(150)
    news.send("here it is")
    news.close()
}
print(news.receiveWithin(10))
print(news.receive())
print(news.tryReceive())
```

```text
null
here it is
null
```

## `select`: whichever channel has something first

`select` waits until one of several channels has a value, takes it, and runs that arm:

```aevium
const jobs = Channel<string>()
const quit = Channel<boolean>()
spawn {
    jobs.send("wash")
    jobs.send("dry")
    quit.send(true)
}
while (true) {
    select {
        job from jobs => print("doing", job)
        stop from quit => break
        after 1000 => print("nothing for a second")
    }
}
print("done")
```

```text
doing wash
doing dry
done
```

The arms, one per line (or separated by `,`):

- **`name from channel => ...`**: when `channel` has a value, it is taken (as `receive()` would)
  and is `name` in the arm. Each channel expression is computed once, when the `select` starts.
- **`after milliseconds => ...`** (at most one): runs when nothing came in that time. `after 0`
  takes what is there right now and never waits.
- **`closed => ...`** (at most one): runs when every channel of the `select` is closed and
  empty, so nothing can ever come.

What comes after `=>` is one statement or a block. `break`, `continue` and `return` in an arm
work as anywhere else: they leave the loop or the function around the `select`.

**`select` as a value.** Where a value is wanted (after `=`, as an argument, after `return`, as
the body of `=>`), `select` gives the value of the arm that ran. Each arm is then an expression,
or a block whose last line is its value; every arm gives the same type (or what the wanted type
accepts, `T || null` say). An arm that leaves (`break`, `continue`, `return`, `throw`) gives no
value, so it fits any type:

```aevium
const numbers = Channel<integer>(4)
numbers.send(21)
const doubled = select {
    v from numbers => v * 2
    after 1000 => 0
}
print(doubled)
const quiet = Channel<integer>()
print(select { v from quiet => v, after 5 => -1 })
```

```text
42
-1
```

```aevium
const feed = Channel<integer>()
spawn {
    feed.send(1)
    feed.send(2)
    feed.close()
}
let total = 0
while (true) {
    const got = select {
        n from feed => n * 10
        closed => break
    }
    total += got
}
print(total)
```

```text
30
```

**When several channels have a value**, the arm written first wins (the interpreter, JS and
WebAssembly always see the same; in native and x86 code the channels fill at the same time as the
`select` looks, so which comes first there depends on timing).

**Closed channels.** An arm whose channel is closed and empty is skipped. When all of them are,
the `closed` arm runs; without one, the `after` arm runs at once; without either, it is an error
(`select on closed channels`), as `receive()` on a closed channel is. So a loop over several
channels ends with a `closed` arm:

```aevium
const words = Channel<string>()
const numbers = Channel<integer>()
spawn {
    words.send("one")
    numbers.send(2)
    words.close()
    numbers.close()
}
let seen = 0
while (true) {
    select {
        w from words => seen += w.length
        n from numbers => seen += n
        closed => break
    }
}
print(seen)
```

```text
5
```

`select`, `from`, `after` and `closed` are words only in this form (`select {` followed by an
arm on the same line); everywhere else they are ordinary names.

## Stopping a task: `task.cancel()`

`task.cancel()` asks a task to stop. It goes on until its next wait (`send`, `receive`,
`tryReceive`, `receiveWithin`, a `for` loop over a channel, `wait`, `waitWithin`, `select`,
`sleep`); there, or at once if it waits right now, that call raises a `Cancelled` error (a class
that extends `Error`). The task's own code can catch it to clean up, and `defer` blocks run as
for any error. The error is raised once: the waits after it work as usual.

```aevium
const jobs = Channel<string>()
const took = Channel<string>()
const done = Channel<string>()
const worker = spawn {
    defer done.send("worker closed its files")
    let count = 0
    try {
        for (const job of jobs) {
            count++
            took.send(job)
        }
    } catch (e: Cancelled) {
        print("stopping after", count, "jobs:", e.message)
    }
    count
}
for (const job of ["a", "b"]) {
    jobs.send(job)
    took.receive()
}
worker.cancel()
print(worker.wait())
print(done.receive())
```

```text
stopping after 2 jobs: the task was cancelled
2
worker closed its files
```

- `wait()` on a task that let the error through raises it, as any error of a task: `catch (e:
  Cancelled)` there too. A task that did not catch it, and that nobody waits for, is **not**
  reported when the program ends: it stopped because it was asked to.
- Cancelling a task that has ended does nothing; cancelling twice is the same as once.
- `cancelled()` tells a task whether it has been asked to stop, so a long computation that
  never waits can stop by itself: `while (!cancelled() && more) { ... }`. (On the interpreter,
  JS and WebAssembly, a task that never waits keeps the turn, so the task that would cancel it
  only runs before or after. A `sleep(0)` in the loop now and then lets it run; the loop then
  ends with the `Cancelled` error that `sleep` raises.)
- Tasks that a cancelled task started go on: cancel them too if they should stop.
- `parallel` is not a place where a task stops: its items run to their end, and the error comes
  at the next wait after it.
- The main task cannot be cancelled (nothing holds a `Task` of it).

## `parallel(items, f)`

The common case in one line: calls `f` for every item of an array, each call in a task of its
own, and gives the results as an array in the order of the items (nothing, when `f` gives
nothing).

```aevium
function slowDouble(n: integer): integer {
    sleep(5)
    return n * 2
}

print(parallel([1, 2, 3, 4], slowDouble))
const unit = "kg"
print(parallel([1, 2], n => `${n * 10} ${unit}`))
```

```text
[2, 4, 6, 8]
["10 kg", "20 kg"]
```

- `f` is a lambda written in the call, or the name of a function. A function kept in a
  variable is not accepted: what it uses from its surroundings is not known.
- Every call gets its own copy of its item and of the `const` values the lambda uses, under
  the [same rules](#what-a-task-may-use) as a task's block.
- Every call runs to its end. If some fail, `parallel` raises the error of the first item (in
  the order of the array) that failed.

In native and x86 code the calls run on as many threads as the computer has processor cores, so
`parallel` is the way to use them all. Where tasks take turns, the calls take turns too, which helps
when they wait (`sleep`, channels) and does not make computing faster.

## `sleep(milliseconds)`

Pauses the task that calls it for at least that long; the other tasks go on meanwhile.
`sleep(0)` lets every other task that is ready run once.

(`sleep` from `internal.time` pauses the whole program on the targets where tasks take turns.
Without that import, `sleep` is this one.)

## What can go to another task

Everything a task uses from outside, every value sent on a channel, and every result is
copied on its way: numbers, booleans, strings, arrays, maps, sets, tuples, enums, objects of
classes (with the class they have, also behind an interface), `value class`
values, and `null`. An object that is reached twice inside one value is one object in the copy
too, also when it reaches itself.

**Functions** (top-level functions and lambdas used as values, also inside objects) go too, when
they use nothing of the task they were made in that cannot be copied: a top-level function, or a
lambda that uses only its parameters and `const`s and parameters of the code around it (whose
values can be copied: they go with it as copies), whose code (and the functions it calls,
however far down) uses no top-level variable of the main task (as for a task's own code, see
[what a task may use](#what-a-task-may-use)). A lambda that calls itself through the `const` it
is stored in goes too, and so does a function declared inside another one that calls itself: the
copy calls the copy, never the function of the task that sent it:

```aevium
function main() {
    const fact = (n: integer): integer => if (n < 2) { 1 } else { n * fact(n - 1) }
    function fib(n: integer): integer {
        return if (n < 2) { n } else { fib(n - 1) + fib(n - 2) }
    }
    const t = spawn { fact(10) + fib(20) }
    print(t.wait())
}
```

```text
3635565
```

Sending any other function value (one that uses a `let` of the code around it, a `ref` or
`this`) is an error (a panic) that says why:

```aevium
function twice(n: integer): integer => n * 2

function main() {
    const handlers = Channel<(integer) => integer>()
    handlers.send(twice)
    const step = 1
    handlers.send((n: integer) => n + step)
    const f = handlers.receive()
    print(f(4), handlers.receive()(4))
    let total = 0
    try {
        handlers.send((n: integer) => n + total)
    } catch (e) {
        print(e.message)
    }
}
```

```text
8 5
this function cannot be sent to another task: it uses `total` of the code around it, a variable that can change (only `const`s and parameters can go with a function)
```

The refusal is an error that `catch` gets, as above. That is how `internal.webserver` gives
each connection's task a copy of the router with its handlers.

Not possible, and refused when the program is checked:

- **`any`** values;
- a **`Task`**: it belongs to the task that started it;
- objects of low-level types (`raw`, `packed`, `union`).

```aevium fails
const anything = Channel<any>()
```

```text
error[E0482]: a channel cannot carry an `any`
  --> main.av:1:26
   |
 1 | const anything = Channel<any>()
   |                          ^^^ this cannot be copied to another task
   |
   = note: an `any` value could be anything, also something that cannot be copied
   = note: tasks do not share data: every value that goes from one task to another is copied
   = help: send plain data (numbers, strings, arrays, maps, objects of classes) and build the rest inside the task
```

Because `send` copies, the sender can keep using and changing what it sent:

```aevium
class Order { declare { id: integer, items: string[] } }

const orders = Channel<Order>()
const order = Order { id: 1, items: ["tea"] }
orders.send(order)
order.items.push("cup")
print(orders.receive(), order)
```

```text
Order { id: 1, items: ["tea"] } Order { id: 1, items: ["tea", "cup"] }
```

Copies cost time for big values. Send what the other task needs, not everything there is.

## Errors in tasks

An error in a task (a `throw`, or a panic such as an index out of range) ends that task, not
the program. It is kept:

- `task.wait()` raises it in the task that waits, as the same kind of error (`catch (e:
  MyError)` works), every time it is called;
- `parallel` raises the error of the first item that failed;
- an error of a task that **nobody waited for** is reported when the program ends, which then
  ends with exit code 101 (of several such errors: the one of the task that was started first).

```aevium
function half(n: integer): integer {
    if (n % 2 != 0) {
        throw new Error(`${n} is odd`)
    }
    return n / 2
}

const task = spawn { half(7) }
try {
    print(task.wait())
} catch (e) {
    print("the task failed:", e.message)
}
try {
    print(parallel([8, 6, 5, 3], half))
} catch (e) {
    print("parallel failed:", e.message)
}
```

```text
the task failed: 7 is odd
parallel failed: 5 is odd
```

```aevium fails
function check(n: integer): integer {
    if (n > 1) {
        throw new Error(`task ${n} failed`)
    }
    return n
}

for (const n of 1..=3) {
    spawn { check(n) }
}
print("the main task is done")
```

```text
the main task is done

error: task 2 failed
 --> main.av:3:15
   |
 3 |         throw new Error(`task ${n} failed`)
   |               ^^^

stack trace (most recent call first):
    0: check            at main.av:3:15
    1: <lambda>         at main.av:9:13
```

## The end of a program

A program ends when its main task (the top-level code, then `main`) is done **and** every task
has ended. Tasks that are still running are waited for, so what they print is not cut off.

Two things end it at once, whatever the tasks do: an error nobody catches in the main task, and
`process.exit(code)`.

## When no task can go on

If every task waits and nothing can wake any of them (a `receive` on a channel that nobody
sends to, two tasks that wait for each other), the program does not hang. It stops with exit
code 101:

```aevium fails
const numbers = Channel<integer>()
print("waiting for a number that nobody sends")
print(numbers.receive())
```

```text
waiting for a number that nobody sends

error: all tasks are waiting
 = note: every task waits for a channel or for another task, so none of them can go on
```

The usual reason is a task that failed before it could send what another one waits for. If
there is such an error that nobody has seen, the program reports that error instead.

A task that sleeps, waits with `receiveWithin`, or reads input can still go on, so it does not
count as stuck. The same happens at the end of a program: a task that still waits for a channel
that is never closed stops it with this error. Close the channels your tasks loop over.

What a program printed before a task starts to wait is written out at that moment, on every
target, so a program that waits for a slow task shows its output so far.

**In `av test`** every test is a program of its own in this respect: after a test function
returns, the tasks it started are waited for, and the test fails if no task can go on (no
`catch` takes that error) or if one of its tasks failed without anybody waiting for it. The
other tests still run.

## What is ordered and what is not

Tasks run at the same time, so some things have no fixed order. A program whose output does not
depend on them prints the same on every run and on every target.

Fixed:

- The results of `parallel` are in the order of the items.
- `wait()` gives the task's result, whenever the task ended.
- The values of **one** sender arrive in the order that task sent them.
- A `for` loop over a channel sees every value sent before the `close()`.
- Which error is reported: the first failed item for `parallel`; the task started first for
  errors nobody waited for.

Not fixed:

- The order in which values of **different** senders arrive on one channel.
- Which of several receivers gets a value.
- The order of lines that different tasks print.
- Whether something is done "in time" for `receiveWithin`, `waitWithin`, an `after` arm, or
  after a `sleep`.
- In native and x86 code, which arm of a `select` runs when several channels fill at about the same
  time, and how far a task has got when `cancel()` reaches it.

To get the same output every time, put results in order yourself (send the item's number with
the answer, or sort), or use `parallel`.

```aevium
class Answer { declare { number: integer, shout: string } }

const texts = ["one", "two", "three"]
const answers = Channel<Answer>()
for (let i = 0; i < texts.length; i++) {
    const number = i
    const text = texts[i]
    spawn { answers.send(Answer { number: number, shout: text.toUpperCase() }) }
}
const shouts = ["", "", ""]
for (const _ of texts) {
    const answer = answers.receive()
    shouts[answer.number] = answer.shout
}
print(shouts)
```

```text
["ONE", "TWO", "THREE"]
```

## Targets

| Target | How tasks run | Several cores |
|---|---|---|
| Native code (`-t native`), also for other systems (`--os linux`, `--os macos`, `--arch arm64`, ...) | every task is a thread of the operating system | yes |
| Interpreter (`av run`) | tasks take turns: one runs until it waits or ends | no |
| JavaScript (`-t js`), WebAssembly (`-t wasm`) | tasks take turns on the event loop | no |
| CircuitPython (`-t circuitpython`), Python (`-t python`) | tasks take turns as on the interpreter: each task is a Python generator, run by a small scheduler written into the program ([circuitpython](circuitpython.md#tasks-generators-and-unions)) | no |
| WASI (`--os wasi`), `--freestanding` | not available: error E0927 | |
| x86 (`-t x86`) | every task is a thread, as in native code | yes |
| ARM64 Linux and macOS (`-t arm64`, `--os macos`) | every task is a thread, as in native code (`--freestanding` and Windows: not yet) | yes |

Where tasks take turns, the one that has been ready the longest goes next, and a task that
never waits (a long loop without `receive`, `send`, `wait` or `sleep`) keeps the turn until it
is done. The program still means the same; only where tasks run on several cores does computing get
faster with tasks.

**One limit of the JS, WebAssembly and Python targets.** There, waiting is JavaScript's `await`
(on CircuitPython and Python, a generator called with `yield from`), and only a call that is written out can wait for a function to finish. So a function that waits
(for a channel, a task, `sleep` or `parallel`) cannot be passed around as a value: not to
`map` or `forEach`, not to a function that takes a callback, and not through an interface. That is
error E0928 when the program is built for those targets; the interpreter and native code run
it. A task's block, a function with a name, a function declared inside another one and called
by its name, and `try` used as a value are all fine.

```aevium
const numbers = Channel<integer>()
spawn {
    for (const n of [3, 4, 5]) {
        numbers.send(n)
    }
}
// On every target: a loop. (`[1, 2, 3].map(_ => numbers.receive())` would be E0928 for JS and Python.)
const got: integer[] = []
for (const _ of 1..=3) {
    got.push(numbers.receive())
}
print(got)
```

```text
[3, 4, 5]
```

## How it works

**Native code.** Every task is a thread with a heap and a garbage collector of its own. Since no
object can be reached from two tasks, a collection never stops or looks at another task, and
tasks that make many objects do not slow each other down. A value that goes to another task is
copied into blocks of memory that belong to no heap; the receiving task takes those blocks into
its own heap, so a value is copied once, not twice. Channels live outside the heaps and are
freed when no task can reach them any more. `parallel` uses as many threads as the computer has
processor cores; when all of them wait, another thread takes over the items nobody has started,
so calls that wait for each other all run.

What it costs: a thread per task (start tasks for pieces of work, not for every element of a
big array: that is what `parallel` is for), and the copy of everything that crosses.

**The interpreter, JavaScript, WebAssembly and Python.** One task runs at a time. Values are copied in the same places, so that
a program behaves the same everywhere.

## The names are ordinary names

`spawn`, `Channel`, `Task`, `parallel`, `sleep`, `cancelled` and `Cancelled` are not keywords,
and neither are `select`, `from`, `after` and `closed` (words only inside `select { ... }`). A program that has its own
function, type or variable with one of these names keeps working and uses its own; nothing has
to be changed in existing code, and there is no new language version for them.

```aevium
function parallel(a: integer, b: integer): boolean => a == b

const spawn = 3
print(parallel(spawn, 3))
```

```text
true
```

## What is missing

(Not missing, and not concurrency: [`internal.fiber`](internal-fiber.md) gives a function a call
stack of its own that stops and goes on at any call depth, for a scheduler or an interpreter.
Nothing runs at the same time there; tasks stay the way to do that.)

- A time limit for `send`, and `send` as an arm of `select`.
- Cancelling the tasks a task started together with it.
- Sending an `any`, a `Task`, or a function that uses a `let`, a `ref` or `this` of the code
  around it, to another task.
- Moving a value instead of copying it.
- Tasks in WASI and freestanding programs.
- On the JS and WebAssembly targets, tasks do not use more than one core (no Web Workers).

## Common mistakes

| Code | What happened | What to do |
|---|---|---|
| E0480 | A task's block uses a `let` variable. | Copy it into a `const` before the `spawn`; get results back through `wait()` or a channel. |
| E0481 | A task's block uses `this`, `self` or a `ref`. | Copy the fields or the value into `const`s. |
| E0482 | A value that cannot be copied to another task: an `any`, a `Task`, a low-level object, or something that holds one. | Send plain data and make the rest inside the task. |
| E0483 | A function that a task calls uses a top-level variable. | Give the function the value as a parameter. |
| E0484 | `parallel` was not given an array and a lambda or function name. | `parallel(items, item => f(item))` |
| E0927 | Tasks in a WASI or freestanding program. | Build that part for a system with threads. |
| E0928 | For JS, WebAssembly or Python: a function that waits is passed around as a value. | Wait in a `for` loop or in a function with a name. |
| E0966 | An arm of `select` receives `from` something that is not a channel. | `x from channel => ...`; for a task, `task.waitWithin(ms)`. |
| E0967 | A `select` with two `after` or two `closed` arms, or without a `from` arm. | One of each at most; to only wait, `sleep(ms)`. |
| `select on closed channels` | Every channel of a `select` without `after` or `closed` is closed and empty. | Add `closed => break` (or another arm for it). |
| `all tasks are waiting` | Every task waits for something nobody will do. | Send what is waited for, or `close()` the channel. |
