# internal.log

> **In short.** Logging: messages with a level (`debug`, `info`, `warn`, `error`), dropped below
> a minimum level, written to the error output (or a file), optionally with a timestamp, or kept
> in memory for tests. `log.info("started")` uses a shared default logger; `new Logger(name:
> "db", level: log.DEBUG)` makes one of your own. Written in Aevium; works on every target.

**On this page**: [levels](#levels) · [the default logger](#the-default-logger) ·
[`Logger`](#logger) · [`levelName`](#loglevelnamelevel) · [`parseLevel`](#logparseleveltext)

A line looks like `2026-01-31T12:00:00.000Z WARN  db: disk almost full` (the time only with
`timestamps: true`, the name only when the logger has one). Lines go to the error output, so they
do not mix with the program's results.

## Levels

| Constant | Value | For |
|---|---|---|
| `log.DEBUG` | 10 | details for finding problems |
| `log.INFO` | 20 | what the program is doing (the default minimum) |
| `log.WARN` | 30 | something unusual that is not yet a failure |
| `log.ERROR` | 40 | a failure |
| `log.OFF` | 100 | as a minimum level: nothing is logged |

A logger writes a message only if its level is at least the logger's minimum. Your own levels in
between work too (`l.log(25, "...")`).

## The default logger

### `log.debug(message)`, `log.info(message)`, `log.warn(message)`, `log.error(message)`

Log a message through the default logger (no name, minimum level `INFO`, to the error output).

### `log.setLevel(level)`

`setLevel(level: integer)`: sets the minimum level of the default logger, for every task.

### `log.defaultLogger()`

`defaultLogger(): Logger`: the default logger itself (to capture its lines, for example). In a
task other than the main one: a new logger of that task's own, at the level of `setLevel`.

### `log.setDefaultLogger(logger)`

`setDefaultLogger(logger: Logger)`: replaces the default logger, to log to a file or with
timestamps everywhere at once. Only the main task can do this.

**In tasks.** The default logger is an object, and objects are not shared between tasks
([concurrency](concurrency.md)): it belongs to the main task. In another task, `log.info` and the
others write to the error output, at the level of the last `setLevel` (made by any task).

```aevium
import * as log from internal.log

const d = log.defaultLogger()
d.startCapture()                 // keep the lines instead of writing them, for this example
log.info("via default")
log.setLevel(log.ERROR)
log.warn("dropped")
log.error("bad")
print(d.stopCapture())
```

```text
["INFO  via default", "ERROR bad"]
```

<a id="logger"></a>

## `Logger`

`new Logger(name: string = "", level: integer = log.INFO, timestamps: boolean = false, file: string
= "")`: a logger with its own name, minimum level, timestamps, and, with `file`, appending to that
file instead of writing to the error output. (Import the class: `import { Logger } from
internal.log`.)

| Method | Does |
|---|---|
| `debug(message)`, `info(message)`, `warn(message)`, `error(message)` | logs at that level |
| `log(level, message)` | logs at any level |
| `enabled(level): boolean` | whether a message of that level would be written (to skip building expensive messages) |
| `format(level, message): string` | the line as it would be written |
| `startCapture()` | from now on keeps lines in memory instead of writing them |
| `stopCapture(): string[]` | stops keeping, and gives the kept lines |

```aevium
import * as log from internal.log
import { Logger } from internal.log

const l = new Logger(name: "db", level: log.DEBUG)
l.startCapture()
l.debug("connecting")
l.info("ready")
l.warn("slow")
l.error("lost")
l.log(25, "custom")
print(l.stopCapture())
print(l.enabled(log.DEBUG), l.format(log.WARN, "x"))

const quiet = new Logger(level: log.WARN, timestamps: true)
quiet.startCapture()
quiet.info("dropped")
quiet.warn("kept")
print(quiet.stopCapture()[0].endsWith("WARN  kept"))
```

```text
["DEBUG db: connecting", "INFO  db: ready", "WARN  db: slow", "ERROR db: lost", "25    db: custom"]
true WARN  db: x
true
```

### `log.levelName(level)`

`levelName(level: integer): string`: `"DEBUG"`, `"INFO"`, `"WARN"`, `"ERROR"`, or the number as
text for another level.

### `log.parseLevel(text)`

`parseLevel(text: string): integer || null`: a level written as text, for settings and command-line
options: `"debug"`, `"INFO"`, `"warning"`, `"off"`, ... (any capitals, spaces around ignored);
`null` for anything else.

```aevium
import * as log from internal.log

print(log.levelName(log.ERROR), log.levelName(25), log.parseLevel("warning"), log.parseLevel("OFF"), log.parseLevel("loud"))
```

```text
ERROR 25 30 100 null
```

See also: [internal.process](internal-process.md#output), [internal.time](internal-time.md),
[internal.args](internal-args.md) (a `--log-level` option with `parseLevel`).
