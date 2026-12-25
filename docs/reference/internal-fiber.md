# internal.fiber

> **In short.** A fiber is a function with a call stack of its own: `resume` runs it until it
> calls `suspend` (from any call depth), and the next `resume` goes on from there. It is a
> building block for a scheduler or an interpreter that must set a whole call stack aside.
> **It is not concurrency:** nothing runs at the same time, and a fiber runs only while its
> resumer waits. For work that runs at the same time, use [tasks](concurrency.md) (`spawn`); for a
> sequence of values, a [generator](functions.md#generators-function-and-yield) (`function*`). Works on the interpreter, native
> code and the x86 and arm64 targets (x86 and arm64: not yet in a program with tasks, E0914 / E0915 / E0954); not
> on JS or wasm (E0945), firmware, kernels or WASI.

**On this page**: [`make`](#fibermakebody-stackbytes) · [`resume`](#fiberresumefiber) ·
[`suspend`](#fibersuspend) · [errors](#errors) · [tasks](#fibers-and-tasks) · [targets](#targets)

```aevium
import * as fiber from internal.fiber

function walk(depth: integer) {
    if (depth == 3) {
        fiber.suspend()               // from three calls down: back to `resume`
        return
    }
    walk(depth + 1)
}

const f = fiber.make(() => {
    print("start")
    walk(0)
    print("end")
}, 1 << 20)

print(fiber.resume(f))   // start, then true: it suspended
print(fiber.resume(f))   // end, then false: its function returned
```

```text
start
true
end
false
```

A generator (`function*`) can only `yield` from its own body; a fiber can stop anywhere below its
function. That is what it is for: code written as ordinary nested calls (a parser, an interpreter,
a task runner) that must stop in the middle and go on later.

### `fiber.make(body, stackBytes)`

A new fiber that will run `body` (a function with no parameters) on a call stack of its own of
`stackBytes` bytes. It does not start until the first `resume`. The result is its handle, an
`integer`.

- `stackBytes` is at least 256 KiB (`256 << 10`) and is rounded up to 64 KiB. It is reserved, not
  used up front: the memory comes as the stack grows. A recursion deeper than the stack allows
  is the usual "stack overflow (too much recursion)" error, on the fiber's stack.
- Handles are numbers from 1, per task, never used twice. A handle sent to another task names
  nothing there (each task has its own fibers).
- A fiber whose function has returned lets go of its stack. One that is never resumed again keeps
  it until the program ends.

### `fiber.resume(fiber)`

Runs the fiber until it calls `suspend` (the result is `true`) or its function returns (`false`).
The first `resume` starts the function; each later one goes on after the `suspend` it stopped at.
A fiber may resume another one: each `suspend` goes back to the `resume` that ran it.

It is an error to resume a fiber that has ended (`fiber.resume: the fiber has ended`), one that is
running or is waiting inside a `resume` of its own (`fiber.resume: the fiber is running`), or a
number that names no fiber of this task (`fiber.resume: no such fiber (7)`).

### `fiber.suspend()`

Inside a fiber, at any call depth: goes back to the `resume` that ran it, which returns `true`.
The next `resume` of the fiber goes on from here, with every local of every call as it was.
Outside a fiber it is an error (`fiber.suspend: not inside a fiber`).

## Errors

Each fiber has its own call stack and so its own `try` blocks: an error caught inside the fiber
stays there. An error that leaves the fiber's function **ends the program**, with the usual
report and exit code 101, as one that leaves `main` does. It never comes out of `resume`, so a
`try` around `resume` does not see it:

```aevium fails
import * as fiber from internal.fiber

const f = fiber.make(() => {
    throw new Error("broken")     // ends the program: exit code 101
}, 1 << 20)
try {
    fiber.resume(f)
} catch (e) {
    print("never here")
}
```

```text

error: broken
 --> main.av:4:11
   |
 4 |     throw new Error("broken")     // ends the program: exit code 101
   |           ^^^

stack trace (most recent call first):
    0: <lambda>         at main.av:4:11
```

Catch the error inside the fiber's function when the program should go on.

## Fibers and tasks

A fiber belongs to the task that made it and runs as part of the task that resumes it. Inside a
fiber, code may wait as anywhere in that task (`channel.receive()`, `task.wait()`, `sleep`): the
task waits, and the other tasks run meanwhile. Fibers do not make anything run at the same time;
tasks do.

A callback that C calls on a thread it made itself (`mem.callback`) cannot use fibers: `make`,
`resume` and `suspend` stop there with `fiber.resume: a callback on a thread C made cannot use
fibers (they run on the main thread and on the threads of tasks)`. When such a callback runs as
the main task, the main task's fibers wait, and what they hold stays.

## Targets

| Target | Fibers |
|---|---|
| interpreter (`av app.av`) | yes |
| native code (`-t native`): Windows (32- and 64-bit), Linux (x86-64, 32-bit x86, arm64), macOS | yes; Linux riscv64 and 32-bit arm: E0910 |
| x86 (`-t x86`, 32- and 64-bit): Windows, Linux, macOS x86-64 | yes, except in a program with tasks (E0914) |
| arm64 (`-t arm64`): Linux, macOS | yes, except in a program with tasks or `mem.stackSwitch` (E0954); Windows on ARM: E0954 |
| JS, wasm | no: E0945 (JavaScript and WebAssembly cannot set a call stack aside) |
| firmware, kernels, WASI (`-t thumb`, `-t riscv`, `-t wasi`, `--freestanding`, `--os wasi`) | no: a kernel switches stacks itself ([`mem.stackSwitch`](internal-mem.md#threads-of-your-own-stackswitch-stackforget)) |
