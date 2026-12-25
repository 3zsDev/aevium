# internal.args

> **In short.** Reading a program's command line properly: declare the flags (`--loud`),
> options with values (`--times 3`) and positional arguments (`Ada`) with a `Parser`, then
> `parseOrExit(process.args())` gives a `Parsed` with typed getters, prints `--help` text, and
> ends the program with a clear message (exit code 2) when the command line is wrong. Written in
> Aevium; works on every target.

**On this page**: [a whole program](#a-whole-program) · [`Parser`](#parser) ·
[`Parsed`](#parsed) · [what the command line may contain](#what-the-command-line-may-contain) ·
[`UsageError`](#usageerror) · [`Spec`](#spec)

## A whole program

```aevium args=-l,Ada
import { Parser } from internal.args
import * as process from internal.process

const cli = new Parser("greet", about: "Says hello.")
cli.flag("loud", short: "l", help: "shout")
cli.positional("name", help: "who to greet")

const args = cli.parseOrExit(process.args())
const text = `Hello, ${args.string("name")}!`
print(if (args.flag("loud")) { text.toUpperCase() } else { text })
```

```text
HELLO, ADA!
```

Run as `av run greet.av -- -l Ada` (or `greet -l Ada` when built). With `--help` it prints the
help text and ends with exit code 0; with a mistake it prints the problem and a hint and ends with
exit code 2:

```aevium fails args=--bogus
import { Parser } from internal.args
import * as process from internal.process

const cli = new Parser("greet", about: "Says hello.")
cli.flag("loud", short: "l", help: "shout")
cli.positional("name", help: "who to greet")
const args = cli.parseOrExit(process.args())
print(args.string("name"))
```

```text
error: unknown option `--bogus`

Usage: greet [options] <name>
For more, run `greet --help`.
```

<a id="parser"></a>

## `Parser`

`new Parser(program: string, about: string = "")`: `program` is the name shown in the help, `about`
a line describing the program. Then declare what the command line may contain:

| Method | Declares |
|---|---|
| `flag(name, short = "", help = "")` | an on/off switch: `--name` (or `-x` with `short: "x"`) |
| `option(name, short = "", help = "", default = null, required = false, many = false, choices = [], valueName = "")` | an option that takes a value: `--name value`, `--name=value`, `-x value` |
| `positional(name, help = "", required = true, many = false)` | an argument without a name, by its position; `many: true` takes all the remaining ones (declare it last) |

- `default` is the value when the option is not given; `required: true` makes leaving it out a
  mistake; `many: true` allows it several times (read them with `list`); `choices` limits the
  values; `valueName` is the placeholder in the help (`<N>`).
- `-h` / `--help` is added by itself.

Then read the command line:

| Method | Gives |
|---|---|
| `parseOrExit(argv: string[]): Parsed` | the parsed command line; on `--help` prints the help and exits with 0; on a mistake prints it and exits with 2 |
| `parse(argv: string[]): Parsed` | the same, but a mistake throws a [`UsageError`](#usageerror) instead (for tests, or your own handling) |
| `usage(): string` | the one-line usage |
| `help(): string` | the whole help text |

```aevium
import { Parser } from internal.args

const cli = new Parser("greet", about: "Says hello.")
cli.flag("loud", short: "l", help: "shout")
cli.flag("verbose", short: "v", help: "more output")
cli.option("times", short: "t", help: "how often", default: "1", valueName: "N")
cli.option("lang", help: "language", choices: ["en", "de"], default: "en")
cli.option("tag", help: "a tag", many: true)
cli.positional("name", help: "who to greet")
cli.positional("rest", help: "more names", required: false, many: true)
print(cli.help())
```

```text
Says hello.

Usage: greet [options] <name> [<rest>...]

Arguments:
  <name>             who to greet
  <rest>...          more names

Options:
  -l, --loud         shout
  -v, --verbose      more output
  -t, --times <N>    how often (default: 1)
      --lang <lang>  language (one of: en, de; default: en)
      --tag <tag>    a tag
  -h, --help         Show this help and exit

```

<a id="parsed"></a>

## `Parsed`

Every getter takes the long name of something declared. Asking for a name that was never declared
is a mistake in the program and throws an ordinary `Error` (``no flag, option or argument named
`undeclared` was declared``).

| Method | Gives |
|---|---|
| `flag(name): boolean` | whether the flag was given |
| `count(name): integer` | how often a flag was given (`-vv` is 2) |
| `get(name): string \|\| null` | the value (or the default), or `null` |
| `has(name): boolean` | whether it was given on the command line (a default does not count) |
| `string(name): string` | the value as text |
| `integer(name): integer`, `number(name): number` | the value as a number; text that is not one is a usage mistake (`` `--times` needs a whole number, not `abc` ``) |
| `list(name): string[]` | every value of a `many` option or positional |

```aevium
import { Parser } from internal.args

const cli = new Parser("greet")
cli.flag("loud", short: "l")
cli.flag("verbose", short: "v")
cli.option("times", short: "t", default: "1")
cli.option("lang", choices: ["en", "de"], default: "en")
cli.option("tag", many: true)
cli.positional("name")
cli.positional("rest", required: false, many: true)

const p = cli.parse(["--loud", "-t", "3", "--tag=a", "--tag", "b", "-vv", "Ada", "Bob", "Cy"])
print(p.flag("loud"), p.count("verbose"), p.integer("times"), p.number("times"), p.string("lang"), p.has("lang"))
print(p.list("tag"), p.string("name"), p.list("rest"), p.get("lang"))
```

```text
true 2 3 3.0 en false
["a", "b"] Ada ["Bob", "Cy"] en
```

## What the command line may contain

- `--name` for a flag; `--name value` or `--name=value` for an option; `-x` / `-x value` for short
  names; several short flags together: `-vv`, `-lv`.
- Everything else is a positional argument, in order.
- Mistakes (a `UsageError`): an unknown option, a missing value, a missing required positional or
  option, a value not in `choices`, a number that is not a number.

<a id="usageerror"></a>

## `UsageError`

The error `parse` throws for a wrong command line (an `Error` with `message` and `cause`).
`parseOrExit` catches it for you.

```aevium
import { Parser, UsageError } from internal.args

const cli = new Parser("greet")
cli.option("times", short: "t", default: "1")
cli.option("lang", choices: ["en", "de"], default: "en")
cli.positional("name")

for (const argv of [["--nope", "x"], [], ["--times"], ["--lang", "fr", "x"], ["-t", "abc", "x"]]) {
    try {
        print(cli.parse(argv).integer("times"))
    } catch (e: UsageError) {
        print(e.message)
    }
}
```

```text
unknown option `--nope`
missing `<name>`
`--times` needs a value
`--lang` must be one of en, de, not `fr`
`--times` needs a whole number, not `abc`
```

<a id="spec"></a>

## `Spec`

The record of one declared flag, option or positional argument, made by `flag`, `option` and
`positional`; its `label()` is how it is shown in messages (`--times`, `<name>`). You rarely use it
directly.

See also: [internal.process](internal-process.md#processargs), [tools](tools.md#av-run).
