# internal.sqlite

> **In short.** SQLite databases, in a file or in memory, written in Aevium: the engine reads and
> writes SQLite's own file format (a file made by `sqlite3` opens here; a file made here passes
> `PRAGMA integrity_check` in `sqlite3`), and no C library is used. `open(path)` gives a
> `Database`; `execute` and `query` run SQL with **bound parameters**; `prepare` gives a
> `Statement`; `transaction(db, f)` groups changes. It runs on every target that has files:
> native code, the interpreter, and the x86 target's own backends (Windows and Linux, 32- and 64-bit).

**On this page**: [`open`](#sqliteopenpath) · [`openMemory`](#sqliteopenmemory) ·
[`Database`](#database) · [`Statement`](#statement) · [`Value`](#value) ·
[`transaction`](#sqlitetransactiondb-f) · [`SqliteError`](#sqliteerror) ·
[`show`](#sqliteshowv) · [`version`](#sqliteversion) · [parameters, never pasted SQL](#parameters-never-pasted-sql) ·
[the SQL it runs](#the-sql-it-runs) · [the file](#the-file) · [limits](#limits)

```text
import * as sqlite from internal.sqlite
import { Value } from internal.sqlite

const db = sqlite.open("shop.db")               // created if it does not exist
db.execute("CREATE TABLE IF NOT EXISTS fruit (id INTEGER PRIMARY KEY, name TEXT, price REAL)")
db.execute("INSERT INTO fruit (name, price) VALUES (?, ?)", [Value.Text("apple"), Value.Real(0.5)])
print(db.lastInsertId())                      // 1

for (const row of db.query("SELECT name, price FROM fruit WHERE price < ?", [Value.Real(1.0)])) {
    switch (row[0]) {
        case Value.Text(name):
            print(name, sqlite.show(row[1]))   // apple 0.5
            break
        default:
            break
    }
}
db.close()
```

### `sqlite.open(path)`

`open(path: string): Database`: opens the database in the file at `path`, creating the file if
it does not exist (a path that starts with `file:` is read as an SQLite URI). Throws a
`SqliteError` if it cannot (``sqlite: unable to open database file (`no/such/folder/x.db`)``).

### `sqlite.openMemory()`

`openMemory(): Database`: a new, empty database that lives in memory and is gone after `close`.

## `Database`

What `open` gives. `db.handle` is 1 while it is open and 0 once closed, `db.path` the name it
was opened with.

| Method | |
| --- | --- |
| `db.execute(sql, params = [])` | runs SQL that gives no rows; gives the number of rows changed. Without parameters `sql` may hold several statements separated by `;` |
| `db.query(sql, params = [])` | runs a query; gives `Value[][]`: one array per row, one `Value` per column in the order of the `SELECT` |
| `db.columns(sql)` | the names of the columns a query gives |
| `db.prepare(sql)` | compiles one statement: a [`Statement`](#statement) |
| `db.lastInsertId()` | the row id of the last row inserted through this connection |
| `db.changes()` | the rows changed by the last `INSERT`, `UPDATE` or `DELETE` |
| `db.begin()`, `db.commit()`, `db.rollback()` | a transaction by hand |
| `db.inTransaction()` | whether a transaction is open |
| `db.close()` | closes the database (a transaction still open is rolled back) |

`params` fill the `?`s in order; their number must match (a `?` left without a value would
otherwise be `NULL` without a word), else a `SqliteError`.

Rows are arrays of `Value` rather than maps from column names: they keep the columns' order,
allow two columns with one name (`a.id`, `b.id`), and cost nothing to build. `db.columns(sql)`
gives the names when they are needed.

## `Statement`

A compiled statement from `db.prepare(sql)`: bind, step, read, reset, and finalize at the end.

```text
const insert = db.prepare("INSERT INTO fruit (name, price) VALUES (:name, ?2)")
for (const (name, price) of [("pear", 0.75), ("plum", 1.25)]) {
    insert.bindNamed(":name", Value.Text(name))
    insert.bind(2, Value.Real(price))
    insert.step()
    insert.reset()
}
insert.finalize()

const q = db.prepare("SELECT name, price FROM fruit ORDER BY price")
while (q.step()) {
    print(q.columnText(0), q.columnReal(1))
}
q.finalize()
```

| Method | |
| --- | --- |
| `st.bind(index, value)` | binds a `Value` to parameter `index` (from 1, as in SQLite) |
| `st.bindNamed(name, value)` | binds by name: `":name"`, `"@name"`, `"$name"` |
| `st.bindAll(params)` | binds `params` to 1, 2, 3, ...; the count must match |
| `st.parameterCount()`, `st.parameterIndex(name)` | the parameters (index 0: no such name) |
| `st.step()` | runs to the next row: `true` when a row is ready, `false` when done |
| `st.columnCount()`, `st.columnName(i)` | the columns (from 0) |
| `st.column(i)` | column `i` of the current row as a `Value` of its own kind |
| `st.columnInteger(i)`, `st.columnReal(i)`, `st.columnText(i)`, `st.columnBlob(i)` | column `i` converted, as SQLite converts (`NULL` gives 0, `""`, `[]`) |
| `st.columnIsNull(i)` | whether column `i` is `NULL` |
| `st.row()` | the whole row: `Value[]` |
| `st.reset()` | ready to run again; the bound values stay |
| `st.clear()` | sets every parameter back to `NULL` |
| `st.finalize()` | frees the statement (a second call does nothing) |

## `Value`

One value of a column or parameter, SQLite's five kinds:

```text
export enum Value {
    Null,
    Integer(value: integer),      // 64 bits
    Real(value: number),
    Text(value: string),          // UTF-8, may hold any character
    Blob(value: u8[]),
}
```

Parameters are `Value`s too, so a number is bound as exactly the kind written: `Value.Real(2.0)`
stays a real, `Value.Blob(bytes)` is never taken for text.

### `sqlite.show(v)`

`show(v: Value): string`: a value as SQL would write it, for printing: `NULL`, `42`, `2.5`,
`'it''s'`, `x'01ff'`.

### `sqlite.transaction(db, f)`

`transaction(db: Database, f: () => void)`: runs `f` in a transaction. When `f` returns, the
changes are committed; when it throws, they are rolled back and the error goes on to the caller.
Inside a transaction that is already open it uses a savepoint, so only `f`'s own changes are
undone.

```text
try {
    sqlite.transaction(db, () => {
        db.execute("UPDATE account SET balance = balance - ? WHERE id = ?", [Value.Integer(100), Value.Integer(1)])
        db.execute("UPDATE account SET balance = balance + ? WHERE id = ?", [Value.Integer(100), Value.Integer(2)])
        if (tooMuch) {
            throw new Error("not enough money")      // both updates are undone
        }
    })
} catch (e) {
    print(e.message)
}
```

### `sqlite.version()`

`version(): string`: the version of the SQLite library in use, such as `"3.45.1"`.

## `SqliteError`

What every failure throws: an `Error` whose `message` is SQLite's own text after `sqlite: `, with
SQLite's result code in `code` (1 for most SQL errors, 19 for a broken constraint, 14 when a file
cannot be opened).

```text
try {
    db.query("SELEC * FROM fruit")
} catch (e: SqliteError) {
    print(e.code, e.message)        // 1 sqlite: near "SELEC": syntax error
}
```

## Parameters, never pasted SQL

Values go into SQL as **parameters** (`?`), bound with `Value`s, never pasted into the SQL text.
Pasted text can end the string and add SQL of its own (SQL injection), and quotes break it:

```text
db.execute(`DELETE FROM users WHERE name = '${name}'`)                    // wrong: name = "x' OR '1'='1"
db.execute("DELETE FROM users WHERE name = ?", [Value.Text(name)])         // right
```

A bound value is only ever a value: quotes, `;` and `--` in it are just characters.

## The SQL it runs

One statement kind per line below; anything else throws a `SqliteError` whose message starts
`unsupported SQL:` and names the feature (`unsupported SQL: compound SELECT (UNION)`).

- `CREATE TABLE [IF NOT EXISTS]`: column types (affinity as SQLite decides it), `PRIMARY KEY` (an
  `INTEGER PRIMARY KEY` is the row id; other keys and `UNIQUE` make an index and are enforced),
  `NOT NULL`, `DEFAULT` (a constant), `CHECK` (enforced). `REFERENCES` is read and not enforced (SQLite's own default: foreign keys are off).
  `DROP TABLE [IF EXISTS]`, `CREATE [UNIQUE] INDEX [IF NOT EXISTS]` (ascending columns), `DROP INDEX`.
- `INSERT INTO t [(cols)] VALUES (...), (...)`, `INSERT ... SELECT`, `DEFAULT VALUES`.
  `UPDATE t SET c = expr, ... [WHERE ...]`, `DELETE FROM t [WHERE ...]`. A statement that fails
  (a broken constraint in the third row) changes nothing.
- `SELECT [DISTINCT] columns | * | t.*` `[FROM t [AS a] {, | [INNER|LEFT [OUTER]|CROSS] JOIN t ON ...}]
  [WHERE] [GROUP BY] [HAVING] [ORDER BY expr [ASC|DESC], ...] [LIMIT n [OFFSET m]]`; output names may be
  used in `WHERE`, `GROUP BY`, `HAVING` and `ORDER BY` (also by number). `FROM` may be left out.
  `sqlite_master` (or `sqlite_schema`) can be read.
- Expressions: literals (`NULL`, numbers, `'text'`, `x'ab'`, `TRUE`/`FALSE`), `?`, `?NNN`, `:name`,
  `@name`, `$name`, columns (`rowid` too), `+ - * / %`, `||`, `& | << >> ~`, comparisons, `AND OR NOT`,
  `IS [NOT]`, `IS NULL`, `NOTNULL`, `[NOT] LIKE`, `[NOT] IN (list)`, `[NOT] BETWEEN`, `CASE`, and the
  functions `count sum total avg min max group_concat` (aggregates, `DISTINCT` allowed),
  `abs length lower upper coalesce ifnull nullif typeof substr round trim ltrim rtrim replace instr hex`
  and `min`/`max` of several values.
- `BEGIN`, `COMMIT` (`END`), `ROLLBACK`, `SAVEPOINT`, `RELEASE`, `ROLLBACK TO`.

**Not supported** (each throws `unsupported SQL: ...`): compound selects (`UNION`, `INTERSECT`,
`EXCEPT`), subqueries (`IN (SELECT ...)`, `EXISTS`, scalar, in `FROM`), `WITH`, window functions,
`RIGHT`/`FULL`/`NATURAL` joins and `JOIN ... USING`, `CAST`, `GLOB`, `LIKE ... ESCAPE`,
`COLLATE` other than `BINARY`, `INSERT OR ...`/`REPLACE`/upsert, `RETURNING`, `UPDATE ... FROM`/`LIMIT`,
`ALTER`, `PRAGMA`, `VACUUM`, `ANALYZE`, `ATTACH`, views and triggers (`CREATE`; a table that has a trigger in
its file can be read but not changed, as triggers do not run here), `AUTOINCREMENT` (a table that has it can be
read, not written), `WITHOUT ROWID` and `STRICT` tables, generated columns, `DESC` and expressions
in indexes, partial indexes, `CURRENT_TIMESTAMP` and the other date functions, `random()`, `printf()`.

Indexes are used for `col = constant` (and several columns of one index, and the row id); every other
`WHERE` and every join reads the whole table.

## The file

The file is SQLite's: 100-byte header, b-tree pages (tables and indexes), overflow pages for long
values, the free-page list, the `sqlite_schema` table, UTF-8 text, a rollback journal. A commit writes the old
pages to `<file>-journal` first and removes it when the file is complete; a crash in between leaves a journal that
is rolled back the next time the file is opened, by this module or by `sqlite3`. Refused with a
`SqliteError`: a database in WAL mode, with UTF-16 text, or in auto-vacuum mode.

## Limits

- The whole file is read into memory at `open` and each commit writes it again (only the changed pages
  are copied, but the file is written whole): good for files up to some tens of megabytes. Rows are
  collected in memory by `query`.
- A connection is used from one task at a time, and one program at a time per file (no file locking).
- Not yet: user functions in SQL (callbacks), the backup and blob-stream APIs, and a Postgres
  client.

See also: [errors](errors.md).
