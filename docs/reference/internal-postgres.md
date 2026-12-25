# internal.postgres

> **In short.** A PostgreSQL client written in Aevium over [`internal.net`](internal-net.md): the
> server's own protocol (version 3), no C library needed. `connect(url)` signs in
> (SCRAM-SHA-256; MD5 and clear text only when asked for by name) and gives a `Connection`; `query` and `execute` run SQL with **bound
> parameters** (`$1`, `$2`, ...); `simple` runs several statements; `transaction(c, f)` groups
> changes; `listen` and `notifications` receive `NOTIFY`s. Works where `internal.net` works:
> the interpreter, native code and the x86 target. **TLS** through
> [internal.tls](internal-tls.md) (`sslmode`, below); that module is not reviewed by cryptographers.

**On this page**: [`connect`](#postgresconnecturl) · [`connectWith`](#postgresconnectwithconfig) ·
[`parseUrl`](#postgresparseurlurl) · [`Config`](#config) · [`Connection`](#connection) ·
[`Value`](#value) · [`Result`](#result) · [`transaction`](#postgrestransactionc-f) ·
[`pool`](#pool) · [`Notification`](#notifications) · [`PgError`](#pgerror) · [`show`](#postgresshowv) ·
[`quoteName`](#postgresquotenamename) · [`decode`](#postgresdecodeoid-raw) ·
[`scramFinal`](#postgresscramfinalpassword-clientfirstbare-serverfirst-binding) · [limits](#limits)

```text
import * as pg from internal.postgres
import { Value } from internal.postgres

const db = pg.connect("postgres://shop:secret@localhost:5432/shop")
db.execute("CREATE TABLE IF NOT EXISTS fruit (id serial PRIMARY KEY, name text, price float8)")
db.execute("INSERT INTO fruit (name, price) VALUES ($1, $2)", [Value.Text("apple"), Value.Real(0.5)])
for (const row of db.query("SELECT name, price FROM fruit WHERE price < $1", [Value.Real(1.0)])) {
    print(pg.show(row[0]), pg.show(row[1]))           // 'apple' 0.5
}
db.close()
```

(The examples on this page need a PostgreSQL server. The module is tested with a server written in Aevium that replays
the protocol (the SCRAM exchange of RFC 7677, TLS, the pool) and with a real PostgreSQL 17: SCRAM, MD5 and cleartext
sign-in, every decoded type, parameters, errors, transactions, LISTEN/NOTIFY.)

### `postgres.connect(url)`

`connect(url: string): Connection`: reads the URL (`parseUrl`), connects and signs in. Throws a
`PgError` if nobody listens there (code `08001`), the password is wrong (`28P01`), or the server
refuses for another reason.

### `postgres.connectWith(config)`

`connectWith(config: Config): Connection`: the same with settings made by hand.

### `postgres.parseUrl(url)`

`parseUrl(url: string): Config`: reads `postgres://user:password@host:port/database?key=value`
(or `postgresql://`). Parts left out keep the defaults of `Config`; the database defaults to the
user's name. `%40` and the like are decoded; an IPv6 host goes in brackets
(`postgres://me@[::1]/shop`). Known keys: `sslmode`, `sslrootcert`, `sslnegotiation`, `application_name`, `user`,
`password`, `dbname`, `sslcert`, `sslkey`, `require_auth`, `channel_binding`, `connect_timeout` (in seconds, as libpq's; one that is not a number of
seconds, 0 or more, makes `connect` throw `08001`).

## `Config`

`new Config(host = "localhost", port = 5432, user = "postgres", password = "", database = "")`,
with the fields of those names and:

| Field | |
| --- | --- |
| `sslmode` | `"prefer"` (default), see the table below |
| `sslrootcert` | a PEM file of trusted root certificates for `verify-ca` and `verify-full`; `""` (default): the roots `internal.tls` trusts by default (the system's) |
| `sslnegotiation` | `"postgres"` (default): an SSLRequest first; `"direct"` (PostgreSQL 17): the TLS handshake at once, ALPN `postgresql`; needs `sslmode` `require` or stricter |
| `sslcert`, `sslkey` | the client's certificate (a PEM file: the certificate, then the intermediates) and its private key (a PEM file: PKCS #8, `EC PRIVATE KEY` or `RSA PRIVATE KEY`, not encrypted); `""` (default): none. Both or neither (else `08001`). The certificate is shown when the server asks for one (`clientcert=verify-ca` / `verify-full`, or the `cert` sign-in method in `pg_hba.conf`). The files are read before any socket is opened, so a bad file is no reason to connect |
| `requireAuth` | the sign-in methods the server may ask for, separated by commas, see [below](#signing-in-requireauth-and-channelbinding); `""` (default): `scram-sha-256`, and `none` when no password is given. In a URL `require_auth` |
| `channelBinding` | `"prefer"` (default), `"require"` or `"disable"`: whether the SCRAM sign-in is bound to the TLS connection. In a URL `channel_binding` |
| `connectTimeout` | the most milliseconds the server may take at each step of connecting, default `30000` (0: no limit): the TCP connection, the answer to the SSLRequest, each wait of the TLS handshake (which also has its own limit of 30 s) and the sign-in as a whole (the time this side spends on the SCRAM proof is not counted). A second attempt (`prefer` after an old server's error, `allow` after a refusal) has its own. Past it: a `PgError` `08001` (or `08006` while signing in) that says which limit |
| `applicationName` | what the server shows in `pg_stat_activity` (default `"aevium"`) |
| `nonce` | the SCRAM client nonce; `""` (default) picks 18 random bytes. Set it only to replay a recorded sign-in in a test |

### Signing in: `requireAuth` and `channelBinding`

The server picks the sign-in method, so whoever answers at the server's address could ask for the weakest
one. This client decides what it agrees to:

| Name in `requireAuth` | |
| --- | --- |
| `scram-sha-256` | the password is proved, never shown, and the server has to prove that it knows it too (the default) |
| `md5` | an MD5 of the password: whoever listens can find a weak password from it, or sign in with the stored one. PostgreSQL itself is giving it up; better: `SET password_encryption = 'scram-sha-256'` and set the password again |
| `password` | the password itself, in clear text. Use it only with `sslmode=verify-full`, where nobody else can ask |
| `none` | the server lets the client in without asking (`trust`, `peer`, a client certificate). Allowed by default only when no password is given: with one, such a server has not shown that it knows it |

```text
pg.connect("postgres://old:secret@db.example/shop?sslmode=verify-full&require_auth=md5,scram-sha-256")
```

A method that is not named is an error before anything of the password is sent: ``08004 the server asks for
the password in clear text, and only scram-sha-256 is allowed here``. The names are libpq's (`gss`, `sspi`,
`creds` and the `!name` form are not supported); libpq's own default allows everything, this client's does not.
A server that asks twice, or goes on without saying that the client is let in, is refused (`08P01`).

**Channel binding.** Over TLS, with a server that offers `SCRAM-SHA-256-PLUS` (PostgreSQL 11 and later), the proof
also covers the server's certificate (`tls-server-end-point`, RFC 5929). Someone in the middle with a
certificate of their own cannot pass such a sign-in on, even under `sslmode=require`, which does not check
certificates. When the offer is missing the client says so in its first message, and a server that did make it
refuses the sign-in (somebody took it out). One way around `"prefer"` stays: a server that also takes connections
without TLS, where someone in the middle passes the sign-in on over such a one. `"require"` closes that too; it
needs `sslmode` `prefer` or stricter. Not defined for a certificate signed with Ed25519 or ML-DSA: `"prefer"` then signs in without it.

**0 bytes.** The protocol ends texts with a 0 byte, so a user name, database, application name, password
(`08001`) or SQL text (`22021`) that holds one is refused before anything is sent.

### TLS and `sslmode`

Before the startup message the client sends an SSLRequest (length 8, code 80877103) and reads one
byte: `S` starts a TLS handshake on the same socket and the whole protocol, the sign-in too, runs
over it; `N` means the server has no TLS; `E` is a server from before TLS (see below); anything else, or more
than that one byte after `S` or `N`, is an error (`08001`). The server's name is sent as SNI when it is a name, not an IP address. A certificate that is not
accepted is found out before the user name and password are sent.

| `sslmode` | |
| --- | --- |
| `disable` | no SSLRequest, plain |
| `allow` | a plain connection first, and TLS only when the server refuses that one with its own error (a `pg_hba.conf` with only `hostssl` lines), on a new connection. A network failure (`08...`) is not retried. If the second try finds that the server has no TLS, the first refusal is the error shown. |
| `prefer` (default) | TLS when the server says `S`, a plain connection when it says `N` or answers with an error (a man in the middle can make it say `N`: this protects against listening in only) |
| `require` | TLS or an error (`08001`). The certificate is **not checked**, as in libpq: encrypted, but anyone in the middle can pose as the server |
| `verify-ca` | TLS; the certificate chain must lead to a trusted root (`sslrootcert`, else the default roots); the **name is not checked** |
| `verify-full` | `verify-ca` and the certificate must be for `host` (a name or an IP address in the certificate) |

**An `E` answer.** Servers from before TLS answer the SSLRequest with an error message. Under `prefer` the client
closes that connection and tries again without asking (as libpq does), on a new connection; under `allow` the
first refusal is the error shown. Under `require` and stricter it is a `08001` error: ``the server does not support
TLS: it answered the SSLRequest with an error (not shown: nothing checked who sent it)``. The server's own text
is never shown, because at that point nothing has proved who sent it and a man in the middle could write
anything there (CVE-2024-10977). The fallbacks look at the error's `detail`, not its code.

**Client certificates.** With `sslcert` and `sslkey` the client's certificate is offered in the handshake when
the server asks for one. No `sslcert` means none is offered.

Failures are `PgError`s with SQLSTATE `08001`: ``the server does not support TLS, and sslmode=require
needs it``, ``the TLS handshake with the server failed: tls: ...``, ``the server's certificate is not
trusted: ...``. A `Pool` passes its `Config` on, so pooled connections use TLS too (each handshake is
paid once per connection).

## `Connection`

What `connect` gives. One task uses it at a time.

| Member | |
| --- | --- |
| `c.query(sql, params = [])` | the rows of one statement: `Value[][]`, one `Value` per column in the order of the `SELECT` |
| `c.execute(sql, params = [])` | runs one statement; gives the number of rows it changed (the number in the command tag) |
| `c.run(sql, params = [])` | runs one statement; gives its whole [`Result`](#result) |
| `c.columns(sql, params = [])` | the column names a query gives |
| `c.simple(sql)` | runs SQL with several statements separated by `;`, without parameters; a `Result` per statement |
| `c.begin()`, `c.commit()`, `c.rollback()` | a transaction by hand |
| `c.inTransaction()` | whether a transaction is open (also a failed one, which only `rollback` ends) |
| `c.status` | what the server said last: `"I"` idle, `"T"` in a transaction, `"E"` in a failed one |
| `c.listen(channel)`, `c.unlisten(channel)` | start / stop receiving `NOTIFY channel` |
| `c.notifications()` | the notifications received so far (they arrive with other answers), oldest first, each given once |
| `c.waitNotification()` | waits until a notification arrives and gives it |
| `c.parameters` | the server's settings: `server_version`, `TimeZone`, `client_encoding` (always `UTF8`), ... |
| `c.processId` | this session's process on the server |
| `c.notices` | warnings the server sent (as `PgError`s) |
| `c.ping(ms = 10000)` | whether the connection still works: an empty query and its answer within `ms` milliseconds (notifications and notices that were waiting are kept). `false` (and the connection is closed) when it broke, the server ended the session, it did not answer in time, or it is not idle (`c.status` is not `"I"`) |
| `c.close()` | says goodbye and closes the connection (a second call does nothing) |

`params` fill `$1`, `$2`, ... in order. They travel apart from the SQL text (the extended query
protocol: Parse, then Bind with the values), so a value is only ever a value: quotes, `;` and
`--` in it are just characters. Text values are sent as text and the server works out their
types from the SQL; `Value.Bytes` are sent as binary.

```text
db.execute("DELETE FROM users WHERE name = '" + name + "'")         // wrong: SQL injection
db.execute("DELETE FROM users WHERE name = $1", [Value.Text(name)]) // right
```

After an error the connection stays usable (the client reads on until the server is ready
again); inside a transaction the server then refuses everything up to `rollback`.

## `Value`

```text
export enum Value {
    Null,
    Bool(value: boolean),
    Integer(value: integer),
    Real(value: number),
    Text(value: string),
    Bytes(value: u8[]),
}
```

Columns come back by their type: `boolean` as `Bool`; `smallint`, `integer`, `bigint`, `oid` as
`Integer`; `real`, `double precision` as `Real` (also `NaN` and the infinities); `bytea` as
`Bytes`; every other type (`numeric`, `text`, `date`, `timestamp`, `json`, `uuid`, arrays, ...)
as its text in `Text`, so a `numeric` keeps every digit.

## `Result`

What `run` gives and `simple` gives per statement: `columns: string[]`, `rows: Value[][]`,
`command` (the command tag: `"SELECT 2"`, `"INSERT 0 1"`, `"UPDATE 3"`), and `affected()`, the
number at the end of the tag (0 if none).

### `postgres.transaction(c, f)`

`transaction(c: Connection, f: () => void)`: runs `f` in a transaction. When `f` returns, the
changes are committed; when it throws, they are rolled back and the error goes on to the caller.
Inside a transaction that is already open it uses a savepoint, so only `f`'s own changes are
undone.

## Pool

### `postgres.pool(url, max, waitMs)`

`pool(url: string, max: integer = 4, waitMs: integer = 30000): Pool`: a `Pool` of at most `max`
connections to the database of `url`; the same as `poolWith(parseUrl(url), max, waitMs)`.

### `postgres.poolWith(config, max, waitMs)`

`poolWith(config: Config, max: integer = 4, waitMs: integer = 30000): Pool`: the same with a `Config`
made by hand (its `sslmode` and so on apply to every connection of the pool).

### `Pool`

The class `postgres.Pool` that `pool` and `poolWith` give; its members are in the table below.`pool(url, max = 4, waitMs = 30000): Pool` (and `poolWith(config, max, waitMs)`): up to `max`
connections that tasks share. Nothing is opened at first; a connection is made when `take` finds
none idle and fewer than `max` exist. The `Pool` object is copied into each task that uses it, but
its channels are shared, so all copies are one pool.

| Member | |
| --- | --- |
| `p.take()` | an idle connection, a new one, or (when `max` are in use) the next one given back. After `waitMs` it throws a `PgError` with code `"53300"`; on a closed pool, `"08003"`; when the server cannot be reached, the error of `connect` |
| `p.give(c)` | gives a connection back; do not use `c` after this. A broken or closed one is dropped and its place stays free for a new one; one left in a transaction is rolled back first |
| `p.use(f)` | `take`, call `f(c)`, `give`; gives `f`'s result, and gives the connection back also when `f` throws (the error goes on). `f` may return nothing (`void`) |
| `p.idleCheckMs` | an idle connection is checked (`Connection.ping`) before `take` hands it out when it sat idle this many milliseconds or more (default `5000`; 0: every time), or when the server sent something while it was idle (it ended the session: an administrator, a restart, `idle_session_timeout`). One that fails is closed and replaced by a new connection |
| `p.pingMs` | the most milliseconds such a check may take (default `5000`) |
| `p.close()` | closes the idle connections; later `take`s fail, connections given back later are closed, tasks that wait are woken with `"08003"` (a second call does nothing) |

```text
const p = pg.pool("postgres://shop:secret@localhost/shop", 8)
const n = p.use((c) => c.query("SELECT count(*) FROM fruit")[0][0])
const c = p.take()
c.execute("UPDATE fruit SET price = $1", [Value.Real(0.6)])
p.give(c)
p.close()
```

A connection that fails while talking (a socket error, the server closing it) is closed by the
client, so `give` and `use` drop it. A connection that sat idle is tested by `take` as the table says (`idleCheckMs`, `pingMs`), so a connection
the server closed meanwhile is replaced, not handed out; a connection that dies after `take` throws `"08006"` on
its next query and the pool drops it. New connections of a pool are limited by the config's `connectTimeout`. Session state
(`LISTEN`, `SET`) stays on the connection that is given back.

## Notifications

```text
db.listen("orders")
// ... another session runs: NOTIFY orders, 'new'
const n = db.waitNotification()
print(n.channel, n.payload, n.sender)     // orders new 12345
```

A `Notification` has `channel`, `payload` and `sender` (the process number of the session that
sent it).

## `PgError`

What every failure throws: an `Error` whose `message` is the server's text after `postgres: `,
with the SQLSTATE in `code` (`"42601"` a syntax error, `"42P01"` no such table, `"23505"` a
unique value taken, `"28P01"` a wrong password, `"08001"` / `"08006"` the connection could not be
made / failed), `severity` (`"ERROR"`, `"FATAL"`), `detail` and `hint` (`""` when the server gave
none).

```text
try {
    db.query("SELEC 1")
} catch (e: PgError) {
    print(e.code, e.message)        // 42601 postgres: syntax error at or near "SELEC"
}
```

### `postgres.show(v)`

`show(v: Value): string`: a value as SQL would write it, for printing: `NULL`, `true`, `42`,
`2.5`, `'it''s'`, `'\x01ff'`.

### `postgres.quoteName(name)`

`quoteName(name: string): string`: a name in double quotes, as SQL writes an identifier that
may hold any character: `quoteName("my table")` is `"my table"`. (Names cannot be bound as
parameters; values can.)

### `postgres.decode(oid, raw)`

`decode(oid: integer, raw: u8[]): Value`: one column value in the server's text format, decoded
by its type number (`pg_type.oid`), as `query` does it.

### `postgres.scramFinal(password, clientFirstBare, serverFirst, binding)`

`scramFinal(password: string, clientFirstBare: string, serverFirst: string, binding: u8[] = "n,,"): (string, string)`:
the client's step of SCRAM-SHA-256 (RFC 5802, RFC 7677): its final message and the server
signature (Base64) the server's final message must carry. `binding` is the header of the client's
first message as bytes (default `n,,`: no channel binding), with the channel's data after it for `SCRAM-SHA-256-PLUS`. `connect` uses it; it is exported for
tests and other SCRAM users.

## Limits

- TLS: `require` does not use a root file the way libpq does (libpq makes it
  `verify-ca` when `root.crt` exists: here only `verify-ca` and `verify-full` read `sslrootcert`); no
  encrypted client keys, no `sslcrl`, no `sslcompression`, no
  `hostaddr`: the host given is both the address and the name checked. `prefer` and `allow` give no
  protection against an attacker who answers `N` (or `E`) or cuts the connection. The default `sslmode` is `prefer`, so a
  connection to a server with TLS runs a handshake (15 to 20 s on the interpreter, 60 to 160 ms as native code): use
  `sslmode=disable` on a trusted local network where that matters. `internal.tls` is not constant-time and has
  not been reviewed ([internal.tls](internal-tls.md)); the module's build now includes the TLS stack.
- Sizes the server may send (a hostile or broken server): one DataRow or CopyData message up to
  `connection.maxMessage` bytes (default 64 MiB), any other message 1 MiB, and the DataRows of one
  `simple` / `run` call up to `connection.maxResult` bytes in all (default 256 MiB, over every
  statement and row). Past a limit the connection is closed and a `PgError` thrown (`08P01` for a
  message, `54000` for a result); read a large table in pieces (`LIMIT` / `OFFSET`) or raise the field.
- Not yet: `COPY`, binary result formats,
  prepared statements kept by name, cancelling a running query, Kerberos / GSSAPI / SSPI sign-in,
  SASLprep of passwords that are not ASCII.

See also: [internal.sqlite](internal-sqlite.md), [internal.net](internal-net.md),
[errors](errors.md).
