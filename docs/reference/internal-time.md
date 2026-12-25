# internal.time

> **In short.** The clock. `now()` is the current date and time as milliseconds since
> 1970-01-01 UTC; `iso(ms)` writes such a time as text and `parseIso(text)` reads it back;
> `clock()` is a steady timer for measuring how long code takes; `sleep(ms)` waits.

**On this page**: [`now`](#timenow) · [`clock`](#timeclock) · [`sleep`](#timesleepms) ·
[`iso`](#timeisoms) · [`parseIso`](#timeparseisotext) · [what is missing](#what-internaltime-cannot-do-yet)

Times are plain `integer`s: milliseconds since midnight at the start of 1 January 1970, UTC (the
"Unix epoch"). Earlier times are negative. Differences are durations in milliseconds: one day is
`86_400_000`.

### `time.now()`

`now(): integer`: the current wall-clock time. It can jump (when the computer's clock is
adjusted), so use `clock()` to measure durations.

### `time.clock()`

`clock(): number`: milliseconds from a steady clock that only moves forward, with fractions of a
millisecond. Its starting point means nothing; subtract two readings.

### `time.sleep(ms)`

`sleep(ms: integer)`: pauses the program for at least `ms` milliseconds.

```aevium
import * as time from internal.time

const start = time.clock()
time.sleep(20)
const took = time.clock() - start
print(took >= 19.0, time.now() > 1700000000000)
```

```text
true true
```

### `time.iso(ms)`

`iso(ms: integer): string`: the time as UTC text in the ISO 8601 form
`YYYY-MM-DDTHH:MM:SS.mmmZ` (the `Z` means UTC).

### `time.parseIso(text)`

`parseIso(text: string): integer`: reads a date or date and time into milliseconds since 1970.
Accepted forms:

| Text | Meaning |
|---|---|
| `2026-01-31` | midnight UTC at the start of that day |
| `2026-01-31T12:00:00Z` | that time, UTC |
| `2026-01-31T12:00:00` | the same (no zone means UTC) |
| `2026-01-31T12:00:00.500Z` | with milliseconds |
| `2026-01-31T14:00:00+02:00` | a time with an offset from UTC (here 2 hours ahead) |

Anything else, and dates that do not exist (`2026-02-30`), stop the program with
``invalid date `2026-02-30` (expected YYYY-MM-DD or YYYY-MM-DDTHH:MM:SSZ)``. Months and days need
two digits.

```aevium
import * as time from internal.time

print(time.iso(0), time.iso(1767225600123), time.iso(-1))
print(time.parseIso("2026-01-01"), time.parseIso("2026-01-01T02:00:00+02:00"))
const day = 86_400_000
print(time.iso(time.parseIso("2026-02-28") + day))
try {
    print(time.parseIso("2026-02-30"))
} catch (e) {
    print(e.message)
}
```

```text
1970-01-01T00:00:00.000Z 2026-01-01T00:00:00.123Z 1969-12-31T23:59:59.999Z
1767225600000 1767225600000
2026-03-01T00:00:00.000Z
invalid date `2026-02-30` (expected YYYY-MM-DD or YYYY-MM-DDTHH:MM:SSZ)
```

## What internal.time cannot do yet

Aevium has no ... yet: local time and time zones (everything is UTC); durations as a type. The
parts of a date (year, month, weekday), adding months, and formatting with a pattern are in the
module [internal.date](internal-date.md). Programs without an operating system
cannot use this module.

See also: [internal.process](internal-process.md), [internal.text](internal-text.md).
