# internal.test

> **In short.** Checks for tests: `assertEq(actual, expected)`, `assertNe`, `assertNear` for
> calculated numbers, and `assertThrows` / `assertThrowsWith` for code that must fail. A check
> that fails stops with a message showing both values. `av test` runs every function whose name
> starts with `test` in the files under `tests/` ([tools](tools.md#av-test)).

**On this page**: [writing tests](#writing-tests) · [`assertEq`](#testasserteqactual-expected) ·
[`assertNe`](#testassertneactual-other) · [`assertNear`](#testassertnearactual-expected-tolerance) ·
[`assertThrows`](#testassertthrowsaction) · [`assertThrowsWith`](#testassertthrowswithaction-text)

## Writing tests

A test file (`tests/math_test.av`) holds functions named `testX` without parameters. Each one
calls the code under test and checks the results. `beforeEach()` and `afterEach()`, if the file
has them, run around every test of that file.

```text
// tests/greet_test.av
import { greet } from "../src/greet.av"
import { assertEq } from internal.test

function testGreet() {
    assertEq(greet("Ada"), "Hello, Ada!")
}
```

```text
$ av test
tests/greet_test.av (1 test)
  ok   testGreet 0.1 ms

test result: ok. 1 passed; 0 failed (0.00s)
```

A failing check stops that test only; `av test` reports it with the message and runs the rest. The
built-in `assert(condition, message)` works in tests too ([built-ins](builtins.md#assertcondition-message)).
The checks can also be used outside tests: they are ordinary functions that throw.

### `test.assertEq(actual, expected)`

`assertEq<T>(actual: T, expected: T)`: fails unless the two values **print the same**. So
objects, arrays and maps are compared by their contents (unlike `==`), and `0.1 + 0.2` is not
`0.3`. The message: `assertEq failed: expected "b", got "a"`.

### `test.assertNe(actual, other)`

`assertNe<T>(actual: T, other: T)`: fails if the two values print the same: `assertNe failed:
both are [1]`.

### `test.assertNear(actual, expected, tolerance?)`

`assertNear(actual: number, expected: number, tolerance?: number)`: fails unless the numbers
differ by at most `tolerance` (default `0.000000001`). Use it for calculated `number`s. Message:
`assertNear failed: expected 1.1 (give or take 0.05), got 1.0`.

### `test.assertThrows(action)`

`assertThrows(action)`: calls the function `action` (written `() => { ... }`) and fails unless
it stops with an error (a `throw`, a panic, a failed `assert`): `assertThrows failed: the function
finished without an error`.

### `test.assertThrowsWith(action, text)`

`assertThrowsWith(action, text: string)`: like `assertThrows`, and the error's message must
contain `text`: ``assertThrowsWith failed: the error message `disk full` does not contain `network` ``.

```aevium
import { assertEq, assertNe, assertNear, assertThrows, assertThrowsWith } from internal.test

class Point { declare { x: integer, y: integer } }

function check(label: string, action: () => void) {
    try {
        action()
        print(label, "passed")
    } catch (e) {
        print(label, "failed:", e.message)
    }
}

check("eq", () => { assertEq(Point { x: 1, y: 2 }, Point { x: 1, y: 2 }) })
check("eq", () => { assertEq("a", "b") })
check("eq", () => { assertEq(0.1 + 0.2, 0.3) })
check("near", () => { assertNear(0.1 + 0.2, 0.3) })
check("ne", () => { assertNe([1], [1]) })
check("throws", () => {
    assertThrows(() => {
        const zero = 0
        print(1 / zero)
    })
})
check("throws_with", () => { assertThrowsWith(() => { throw new Error("disk full") }, "network") })
```

```text
eq passed
eq failed: assertEq failed: expected "b", got "a"
eq failed: assertEq failed: expected 0.3, got 0.30000000000000004
near passed
ne failed: assertNe failed: both are [1]
throws passed
throws_with failed: assertThrowsWith failed: the error message `disk full` does not contain `network`
```

## Differences between targets

`av test -t js` and `av test -t native` run tests on those targets. Stand-alone WebAssembly made through C
(`-t native --os wasi`) cannot run `assertThrows`, because it has no `try`.

See also: [tools: `av test`](tools.md#av-test), [errors](errors.md), [built-ins](builtins.md).
