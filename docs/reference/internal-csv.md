# internal.csv

> **In short.** CSV ("comma-separated values"), the plain-text table format spreadsheets read
> and write. `parse(text)` gives the rows as arrays of strings; `parseRecords(text)` uses the
> first row as column names and gives one `Map<string, string>` per row; `stringify` and
> `stringifyRecords` write them back; `quote` and `columns` help. Mistakes throw a `CsvError`
> that names the line. Written in Aevium; works on every target.

**On this page**: [`parse`](#csvparsetext-separator) · [`parseRecords`](#csvparserecordstext-separator) ·
[`columns`](#csvcolumnstext-separator) · [`stringify`](#csvstringifyrows-separator-lineend) ·
[`stringifyRecords`](#csvstringifyrecordsrecords-columns-separator-lineend) ·
[`quote`](#csvquotefield-separator) · [`CsvError`](#csverror)

The rules: fields are separated by a comma (or the `separator` you give: one character, such as
`";"` or `"\t"`); a field in double quotes may contain the separator, line breaks, and `""` for a
quote; lines may end with `\n`, `\r\n` or `\r`. All fields are strings: convert with `integer(...)`
and friends.

### `csv.parse(text, separator?)`

`parse(text: string, separator: string = ","): string[][]`: the rows, each an array of its fields.
Empty lines are skipped, and so is a line break at the very end; `""` gives `[]`. Rows may have
different numbers of fields.

### `csv.parseRecords(text, separator?)`

`parseRecords(text: string, separator: string = ","): Map<string, string>[]`: for text whose first
row names the columns: one map per following row, from column name to field. Every row must have
as many fields as the first (a `CsvError` otherwise).

### `csv.columns(text, separator?)`

`columns(text: string, separator: string = ","): string[]`: the first row (the column names), in
order; `[]` for empty text.

```aevium
import * as csv from internal.csv

print(csv.parse("name,age\nAda,36\n\"Smith, J\",\"say \"\"hi\"\"\"\n"))
const people = csv.parseRecords("name,age\nAda,36\nBob,25\n")
print(people, csv.columns("name,age\nAda,36"))
let total = 0
for (const p of people) {
    total += integer(p.get("age") ?? "0")
}
print(total, csv.parse("a;b\tc", ";"), csv.parse(""))
```

```text
[["name", "age"], ["Ada", "36"], ["Smith, J", "say \"hi\""]]
[Map { "name" => "Ada", "age" => "36" }, Map { "name" => "Bob", "age" => "25" }] ["name", "age"]
61 [["a", "b\tc"]] []
```

### `csv.stringify(rows, separator?, lineEnd?)`

`stringify(rows: string[][], separator: string = ",", lineEnd: string = "\n"): string`: CSV text,
one line per row, each ended by `lineEnd`; fields are quoted where needed. `"\r\n"` is what the CSV
standard (RFC 4180) asks for.

### `csv.stringifyRecords(records, columns?, separator?, lineEnd?)`

`stringifyRecords(records: Map<string, string>[], columns: string[] = [], separator: string = ",",
lineEnd: string = "\n"): string`: a first row of column names, then one row per map. `columns`
chooses the columns and their order; by default the keys of the first map, then other keys in the
order they appear. A missing value is an empty field.

### `csv.quote(field, separator?)`

`quote(field: string, separator: string = ","): string`: the field as CSV writes it: in quotes
(with each `"` doubled) when it contains the separator, a quote or a line break, or has a space at
either end; otherwise unchanged.

```aevium
import * as csv from internal.csv

print(csv.stringify([["a", "b,c"], ["1", ""]]))
const m: Map<string, string> = new Map()
m.set("x", "1")
m.set("y", "2")
print(csv.stringifyRecords([m], columns: ["y", "x"]))
print(csv.quote("a,b"), csv.quote("plain"), csv.quote(" x"), csv.quote("q\"q"), csv.quote("a;b", ";"))
```

```text
a,"b,c"
1,

y,x
2,1

"a,b" plain " x" "q""q" "a;b"
```

<a id="csverror"></a>

## `CsvError`

Thrown for a quote that is never closed, text after a closing quote, or (in `parseRecords`) a row
with the wrong number of fields. It has `message`, `cause`, and `line`: the line (from 1) where
the bad row starts.

```aevium
import * as csv from internal.csv
import { CsvError } from internal.csv

for (const text of ["a,\"b\n", "\"a\"b"]) {
    try {
        csv.parse(text)
    } catch (e: CsvError) {
        print(e.line, e.message)
    }
}
try {
    csv.parseRecords("a,b\n1\n")
} catch (e: CsvError) {
    print(e.line, e.message)
}
```

```text
1 line 1: a quoted field is never closed (a `"` is missing)
1 line 1: unexpected `b` after the closing quote of a field (a quote inside a quoted field is written `""`)
2 line 2: this row has 1 field, but the first row has 2
```

See also: [internal.fs](internal-fs.md) (`readFile`, `writeFile`), [maps](maps.md),
[strings](strings.md#ssplitseparator).
