# The JavaScript engine (lib/js)

> **In short.** The engine the [browser modules](internal-browser.md) run page scripts with, written in Aevium:
> it parses JavaScript, keeps its values and objects, and runs it. A program can use it alone, to run scripts in a
> box of their own: a script reaches only what the program gives it.

A script runs in a **realm**: a global object with the built-in objects of JavaScript, and nothing else (no
files, no network, no page). `newRealm()` of `internal.jsEval` makes one. The files are separate modules:

| Module | Holds |
|---|---|
| `internal.jsEval` | `newRealm`, `runSource` and the other ways to run a script |
| `internal.jsRuntime` | the values (`Val`), the objects (`JsObject`), the realm, reading, writing, calling and converting values |
| `internal.jsModules` | ES modules: `setModuleLoader`, `setImportMetaHook`, `runModule` |
| `internal.jsParse` | the parser: [its own page](internal-jsParse.md) |
| `internal.jsBuiltins`, `internal.jsTyped`, `internal.jsIntl`, `internal.jsRegExp`, `internal.jsDate` | the built-in objects, which `newRealm` puts in place |

`av internal jsRuntime` prints every name of a module with its description.

## Run a script

`runSource(realm, text)` runs a script, then the promise jobs it left, and gives the value of its last
expression. `console.log` prints at once; with `realm.echo = false` the lines are only collected, in
`realm.output`.

```aevium
import * as ev from internal.jsEval

const realm = ev.newRealm()
ev.runSource(realm, "console.log([1, 2].map(x => x * 2))")

realm.echo = false
ev.runSource(realm, "console.log('kept')")
print(realm.output)

ev.runSource(realm, "var total = 40")
print(ev.errorText(realm, ev.runSource(realm, "total + 2")))
```

```text
[ 2, 4 ]
["[ 2, 4 ]", "kept"]
42
```

## Give a script functions, and take its values

A JavaScript value is a `Val`: `Undef`, `Null`, `Bool(b)`, `Num(n)`, `Str(s)`, `Sym(s)`, `Big(n)` or
`Obj(o)`. `hostFunction` turns a function of the program into one that scripts can call. An uncaught
exception of the script arrives as a `JsThrow` that carries the thrown value; `errorText` turns any value into
text.

```aevium
import * as ev from internal.jsEval
import * as rt from internal.jsRuntime

const realm = ev.newRealm()
// `double(n)`, a function of this program that scripts can call
const double = rt.hostFunction(realm, "double", 1, (args) => rt.num(rt.toNumber(realm, rt.arg(args, 0)) * 2.0))
rt.set(realm, realm.global, "double", rt.Val.Obj(double))

const result = ev.runSource(realm, "[1, 2, 3].map(double).join('-')")
if (result is rt.Val.Str(text)) { print(text) }

try {
    ev.runSource(realm, "null.x")
} catch (e: rt.JsThrow) {
    print(ev.errorText(realm, e.value))
}
```

```text
2-4-6
TypeError: Cannot read properties of null (reading 'x')
```

## Limit a script

A script that never ends would hold the program. A `Budget` sets the longest time one script may run, in
milliseconds, and the most memory its objects and strings may take, in bytes. A stopped script
arrives as a `JsThrow` too. After the second stop, or after one for memory, the realm runs no more scripts.

```aevium
import * as ev from internal.jsEval
import * as rt from internal.jsRuntime
import * as process from internal.process
import * as time from internal.time

const realm = ev.newRealm()
realm.budget = rt.newBudget(50.0, 64_000_000, () => time.clock(), () => process.allocBytes(), (walk) => {}, (walk, slot) => {})
try {
    ev.runSource(realm, "for (;;) {}")
} catch (e: rt.JsThrow) {
    print(ev.errorText(realm, e.value).slice(0, 29))
}
```

```text
Error: the script was stopped
```

## Modules

`setModuleLoader` says where modules come from: the function gets the name in the `import`, the module that asks
and the type (`""` or `"json"`), and gives `[id, source]`, or `[]` when there is no such module. `runModule` takes a
module parsed with `parseModule`, runs everything it imports first, and gives its namespace object. Without a
loader, `import()` in a script rejects with a TypeError.

```aevium
import * as ev from internal.jsEval
import * as js from internal.jsParse
import * as modules from internal.jsModules

const realm = ev.newRealm()
modules.setModuleLoader(realm, (name, from, kind) => {
    if (name == "./add.js") { return [name, "export const add = (a, b) => a + b"] }
    const none: string[] = []
    return none
})
const program = js.parseModule("import { add } from './add.js'\nconsole.log(add(2, 3))")
modules.runModule(realm, program, "main.js")
```

```text
5
```

## The main functions

In `internal.jsEval`:

| Function | What it does |
|---|---|
| `newRealm()` | A realm with all built-in objects |
| `runSource(realm, text)` | Parses and runs a script; a mistake in the script's text is a SyntaxError of the script |
| `runSourceReporting(realm, text)` | The same, but prints `Uncaught <error>` instead of throwing |
| `runScript(realm, program)`, `runScriptReporting(realm, program)` | The same two for a program that is already parsed |
| `errorText(realm, value)` | A value as text; for an error its name and message |
| `setScriptId(realm, id)` | The name that `import()` in scripts starts from |

In `internal.jsRuntime`:

| Function | What it does |
|---|---|
| `num`, `bool`, `obj` | A number, a boolean, an object as a `Val` (a text: `Val.Str(s)`) |
| `arg(args, i)` | An argument of a host function; `undefined` when it was not given |
| `hostFunction(realm, name, length, f)` | A function of the program as a JavaScript function |
| `newObject(realm)`, `newArray(realm, items)` | New objects |
| `get(realm, object, name)`, `set(realm, object, name, value)` | Reads and writes a property (getters and setters run) |
| `call(realm, f, this, args)`, `construct(realm, f, args, newTarget)` | Calls a function, makes an object with `new` |
| `toNumber`, `toString`, `toBoolean` | Convert as JavaScript does |
| `throwError(realm, kind, text)`, `typeError(realm, text)` | Throw a JavaScript error from a host function |
| `runJobs(realm)` | Runs the promise jobs that wait (after a call from outside a script) |
| `newBudget(…)` | The limits of a realm |

## What runs

The language of ECMAScript 2025: functions, closures, classes with fields and `#private` names, exceptions, the
iterator protocol, destructuring, spread, template literals, BigInt, generators, async functions, async
generators, `for await`, `with`, direct and indirect `eval`, modules (`import` / `export`, `import()`,
`import.meta`, JSON modules), promises, Proxy and Reflect, typed arrays, Atomics, regular expressions with all flags,
Date and Intl.

## Differences from other engines

- **Dates** have a fixed distance from UTC (`realm.localOffsetMin`, 0 at first) and no daylight-saving rules.
  `Intl.DateTimeFormat` takes UTC, `Etc/GMT±n` and distances such as `+02:00`, not names such as `Europe/Paris`.
- **Intl** has the data of en, de, fr, es, ja, zh and ar (other languages fall back to one of these), the Gregorian
  calendar and Latin digits. `Intl.Segmenter`, `DisplayNames` and `DurationFormat` do not exist.
- **Weak collections** keep their keys: a `WeakRef` never becomes empty, and `FinalizationRegistry` never calls
  back.
- **Depth:** more than 400 calls inside each other are a RangeError.
- **Where it runs:** the interpreter and native programs. On the js and wasm targets, scripts with generators and
  async functions do not run, because these need [fibers](internal-fiber.md).
