# internal.date

> **In short.** Calendar dates and times (UTC) on top of [internal.time](internal-time.md)'s
> milliseconds: a `DateTime` with `year`, `month`, `day`, `hour`, `minute`, `second`,
> `millisecond` fields; made with `date(...)`, `now()`, `fromMs(ms)` or `parse(text, pattern)`;
> methods to add days, months and years, compare, find the weekday, and `format` with a pattern
> such as `"YYYY-MM-DD HH:mm"`. A `DateTime` never changes: `addDays` and the others give a new
> one. Written in Aevium; works on every target.

**On this page**: [making a date](#making-a-date) · [`date`](#datedateyear-month-day-hour-minute-second-millisecond) ·
[`now`](#datenow) · [`fromMs`](#datefrommsms) · [`parse`](#dateparsetext-pattern) ·
[the `DateTime` methods](#the-datetime-methods) · [formatting patterns](#formatting-patterns) ·
[`isLeapYear`](#dateisleapyearyear) · [`daysInMonth`](#datedaysinmonthyear-month) ·
[`daysBetween`](#datedaysbetweena-b) · [`DateError`](#dateerror) · [limits](#limits)

```aevium
import * as date from internal.date

const d = date.date(2026, 1, 31, 13, 5)
print(d.format("YYYY-MM-DD HH:mm"), d.weekdayName(), d.addMonths(1).format("YYYY-MM-DD"))
```

```text
2026-01-31 13:05 Saturday 2026-02-28
```

Every date is in UTC (there is no time zone support yet). Months count from 1 (January) to 12.

## Making a date

### `date.date(year, month, day, hour?, minute?, second?, millisecond?)`

`date(year: integer, month: integer, day: integer, hour: integer = 0, minute: integer = 0,
second: integer = 0, millisecond: integer = 0): DateTime`: a checked date: a day that does not
exist throws a [`DateError`](#dateerror) (`2026-02 has no day 29`).

### `date.now()`

`now(): DateTime`: the current date and time (UTC).

### `date.fromMs(ms)`

`fromMs(ms: integer): DateTime`: the date and time `ms` milliseconds after 1970-01-01 00:00 UTC
(before it, if negative), the form `time.now()` and `fs.modified` give. `d.ms()` is the reverse.

### `date.parse(text, pattern?)`

`parse(text: string, pattern: string = "YYYY-MM-DD"): DateTime`: reads a date written in the
pattern's form (the tokens below; `M`, `D` and `H` accept one or two digits). Parts the pattern
leaves out are 0 (the month and day: 1). Text that does not fit, or a date that does not exist,
throws a `DateError` that says where: ``expected `-` at position 5``.

```aevium
import * as date from internal.date

print(date.date(2026, 11, 16).format(), date.fromMs(0).format())
print(date.parse("2026-11-16").format(), date.parse("16.11.2026 9:05", "D.M.YYYY H:mm").format())
print(date.now().year >= 2026)
for (const text of ["2026-02-29", "2026/11/16"]) {
    try {
        print(date.parse(text))
    } catch (e) {
        print(e.message)
    }
}
```

```text
2026-11-16T00:00:00.000Z 1970-01-01T00:00:00.000Z
2026-11-16T00:00:00.000Z 2026-11-16T09:05:00.000Z
true
2026-02 has no day 29
`2026/11/16` does not fit the pattern `YYYY-MM-DD`: expected `-` at position 5
```

## The `DateTime` methods

`DateTime` is a class with the fields `year`, `month`, `day`, `hour`, `minute`, `second`,
`millisecond` (read them directly: `d.year`). Its methods:

| Method | Gives |
|---|---|
| `addYears(n)`, `addMonths(n)` | a new date `n` years / months later (or earlier, for negative `n`); a day that does not exist in the new month becomes its last day (January 31 + 1 month is February 28) |
| `addDays(n)`, `addHours(n)`, `addMinutes(n)`, `addSeconds(n)`, `addMs(n)` | a new date that much later or earlier |
| `ms(): integer` | milliseconds since 1970 |
| `format(pattern?): string` | the date as text ([patterns](#formatting-patterns)); the default is ISO form, `2026-01-31T13:05:00.000Z` |
| `weekday(): integer` | the day of the week, 1 (Monday) to 7 (Sunday) |
| `weekdayName(): string`, `monthName(): string` | `"Saturday"`, `"January"` (English) |
| `dayOfYear(): integer` | 1 to 366 |
| `startOfDay(): DateTime` | the same day at 00:00 |
| `compare(other): integer` | negative if earlier than `other`, 0 if the same, positive if later |
| `equals(other): boolean` | the same moment (`==` would compare identity) |

```aevium
import * as date from internal.date

const d = date.date(2026, 1, 31, 13, 5)
print(d.addMonths(1).format("YYYY-MM-DD"), d.addDays(1).format("YYYY-MM-DD"), d.addYears(-1).format("YYYY-MM-DD"))
print(d.addHours(12).format(), d.addMinutes(-5).format("HH:mm"), d.addSeconds(61).format("HH:mm:ss"))
print(d.weekday(), d.weekdayName(), d.monthName(), d.dayOfYear(), d.startOfDay().format())
print(d.ms(), date.fromMs(d.ms()).equals(d), d.compare(date.date(2027, 1, 1)), d.compare(d), d.year, d.minute)
```

```text
2026-02-28 2026-02-01 2025-01-31
2026-02-01T01:05:00.000Z 13:00 13:06:01
6 Saturday January 31 2026-01-31T00:00:00.000Z
1769864700000 true -1 0 2026 5
```

## Formatting patterns

| Token | Writes |
|---|---|
| `YYYY` | the year, 4 digits |
| `MM`, `M` | the month, 2 digits / without a leading zero |
| `DD`, `D` | the day |
| `HH`, `H` | the hour (0 to 23) |
| `mm` | the minute, 2 digits |
| `ss` | the second, 2 digits |
| `SSS` | the millisecond, 3 digits |
| `[text]` | `text` exactly as written (for letters that would otherwise be tokens: `[T]`, `[Z]`) |

Other characters (`-`, `:`, `.`, spaces) are written as they are. The same tokens are used by
`parse`.

```aevium
import * as date from internal.date

const d = date.date(2026, 3, 5, 9, 7, 2)
print(d.format("YYYY-MM-DD HH:mm:ss"), d.format("D.M.YYYY"), d.format("[day] DD [of] MM"))
```

```text
2026-03-05 09:07:02 5.3.2026 day 05 of 03
```

## Other functions

### `date.isLeapYear(year)`

`isLeapYear(year: integer): boolean`: whether the year has a February 29: every fourth year,
except whole centuries that are not divisible by 400 (2000 is a leap year, 2100 is not).

### `date.daysInMonth(year, month)`

`daysInMonth(year: integer, month: integer): integer`: 28 to 31. (A month outside 1 to 12 is not
checked: `daysInMonth(2026, 13)` gives 31.)

### `date.daysBetween(a, b)`

`daysBetween(a: DateTime, b: DateTime): integer`: the number of calendar days from `a` to `b`
(negative if `b` is earlier). It counts midnights: from 23:00 one day to 01:00 the next is 1.

```aevium
import * as date from internal.date

print(date.isLeapYear(2024), date.isLeapYear(2100), date.isLeapYear(2000))
print(date.daysInMonth(2026, 2), date.daysInMonth(2024, 2))
print(date.daysBetween(date.date(2026, 1, 1, 23), date.date(2026, 1, 2, 1)), date.daysBetween(date.date(2026, 3, 1), date.date(2026, 1, 1)))
```

```text
true false true
28 29
1 -59
```

<a id="dateerror"></a>

### `DateError`

The class of the errors this module throws (an impossible date, text that does not fit a
pattern). It has `message` and `cause` like [`Error`](errors.md#the-error-class); catch it with
`catch (e: DateError)` after `import { DateError } from internal.date`, or test
`e is date.DateError`.

## Limits

Aevium has no ... yet: local time and time zones, durations as a type, week numbers, and month or
weekday names in other languages.

See also: [internal.time](internal-time.md), [errors](errors.md).
