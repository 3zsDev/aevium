# internal.webserver

> **In short.** A small web framework on [internal.net](internal-net.md): a `Router` sends each
> request to a handler by method and path (`/users/:id`), through middleware; a handler gets a
> `Request` and gives a `Response` (`text`, `html`, `jsonValue`, `file`, `redirect`,
> `notFound`). `router.staticFiles` serves a folder. `listen(host, port)` and
> `server.run(router)` answer requests with up to 256 worker tasks (a
> connection with no request waiting costs no task), with keep-alive and size limits, until
> `server.stop()`. Written in Aevium; works where `internal.net` works: the
> interpreter, x86 and native code. HTTPS: `listenTls(host, port, tls.server(chain, key))`, with
> [internal.tls](internal-tls.md). The same router answers HTTP/1.1 and HTTP/2 (`h2` by ALPN on
> HTTPS, `h2c` with prior knowledge on plain HTTP), and `router.webSocket` routes take WebSockets
> over both (RFC 6455 and RFC 8441).

**On this page**: [example](#example) · [`listen`](#webserverlistenhost-port) ·
[`serve`](#webserverserverouter-host-port) · [`Server`](#server) · [`Router`](#router) ·
[`Request`](#request) · [`Response`](#response) · [responses](#webservertextbody-status) ·
[JSON](#json) · [static files](#static-files) · [tasks](#tasks-and-handlers) ·
[HTTP/2](#http2) · [WebSockets](#websockets) · [limits](#limits)

[`http.serve`](internal-http.md#httpservelistener-handler-count) is built into `av` and hands the
handler only the method, path and body; this module is the larger server, written in Aevium on
raw sockets beside it.

## Example

```text
import * as webserver from internal.webserver
import * as json from internal.json
import { Request, Response, Router } from internal.webserver

class Point { declare { x: integer, y: integer } }

const router = new Router()
router.get("/", (req: Request) => webserver.html("<h1>Hello</h1>"))
router.get("/users/:id", (req: Request) => webserver.text(`user ${req.param("id")}`))
router.get("/search", (req: Request) => webserver.text(`you searched ${req.query.get("q") ?? ""}`))
router.post("/points", (req: Request) => {
    const p: Point = json.parse(req.text())
    return webserver.jsonValue(Point { x: p.x * 2, y: p.y * 2 }, 201)
})
router.staticFiles("/static", "public")
router.use((req: Request, next: (Request) => Response) => {
    print(req.method, req.path)                     // a log line per request
    return next(req)
})

const server = webserver.listen("127.0.0.1", 8080)
print(`listening on http://127.0.0.1:${server.port}/`)
server.run(router)                                  // answers until server.stop()
```

(Not run by the documentation tests, which do not open ports.)

### `webserver.listen(host, port)`

`listen(host: string, port: integer): Server`: starts listening at `host` (`"127.0.0.1"`: this
computer only; `""`: from everywhere) and `port` (0: the system picks a free one, read it from
`server.port`). Nothing is answered until `run`.

### `webserver.listenTls(host, port, transport)`

`listenTls(host: string, port: integer, transport: Transport): Server`: `listen` for HTTPS.
A worker first runs `transport.openStream(socket, first, limitMs)`, the TLS handshake (`first`: the
bytes of the client's hello that were read already; `limitMs`: how long it may take), and then reads and
writes HTTP through the encrypted stream it gives; a failed handshake closes that connection
only. The transport is what [`tls.server(chainPem, keyPem)`](internal-tls.md#serving) gives:

```text
import * as tls from internal.tls
import * as webserver from internal.webserver
import * as fs from internal.fs
const router = new webserver.Router()
router.route("GET", "/", (req: webserver.Request) => webserver.text("hello over https"))
webserver.listenTls("", 8443, tls.server(fs.readFile("chain.pem"), fs.readFile("key.pem"))).run(router)
```

`Transport` is an interface, `openStream(socket: integer, first: u8[], limitMs: integer): websocket.PollStream`
(a `Stream` of [internal.websocket](internal-websocket.md#websocketacceptoverstream) that also has
`streamProtocol()`, the protocol agreed with ALPN ("" for none), and `streamWire(data)` and `streamEnd()`,
which give the bytes to send on the socket instead of sending them; the stream must be a plain object that can be sent to another task), so this module does not
need internal.tls (and programs without HTTPS do not compile it); anything with that method can
stand in. 

### `webserver.serve(router, host, port)`

`serve(router: Router, host: string, port: integer)`: `listen` and `run` in one, for a program
that only serves: it answers requests until the program is ended (Ctrl+C). To be able to call
`stop()`, keep the `Server` from `listen` and call `run` on it.

## `Server`

What `listen` gives: `server.port`, `server.host`, and

- `server.run(router)`: answers requests with `router` until `stop()`; returns when the listener
  is closed and every connection has ended.
- `server.stop()`: no new connections; requests already read are answered, a kept-alive
  connection is closed after its next answer. An HTTP/2 connection gets a GOAWAY (NO_ERROR, with
  the last stream it took): its open streams are answered, then it is closed; an idle one is
  told and closed at once. A client that keeps a connection open without
  sending anything holds `run` until it closes it (`internal.net` has no time limits yet).

A `Server` holds numbers and channels only, so another task can have a copy and call `stop()`
on it, as the program's own client does in a test:

```text
const server = webserver.listen("127.0.0.1", 0)
const port = server.port
const client = spawn {
    // ... requests to 127.0.0.1:port ...
    server.stop()
}
server.run(router)
client.wait()
```

## Tasks and handlers

The task that calls `run` waits for the listener and for every connection that has no request
waiting, all together, with [`net.waitAny`](internal-net.md#netwaitanysockets-ms): ten thousand
open but silent connections cost no threads. A connection that has something to read is handed
to a worker task: workers are started when a connection waits for one, up to 256, each with its
own copy of the router, and a worker that has had no work for 5 seconds ends. The worker
reads the request, runs the middleware and the handler, and writes the answer; it waits
a millisecond for the connection's next request, and then the connection goes back to the
waiting set (keep-alive); requests of one connection are answered one after the other, in
order. So **the handlers of different connections run at the same time** (on native code, on
several processor cores) while a worker is free, and a slow handler holds up only its own
connection. When all 256 workers are busy, further ready connections wait in a queue (the
server goes on accepting and reading), and are answered as workers become free.

A request that is only partly there does not hold a worker, on plain HTTP and on HTTPS: a worker
that finds only part of a request (a head that is not whole, a body (`Content-Length`) that has
not all arrived, or part of an encrypted record) waits 20 milliseconds for the rest and then gives
the connection back, with the bytes that have arrived kept; the connection costs nothing until
more come, and a worker takes it up again then. A handler always gets the whole body in
`req.body` (there is no way to read a body as a stream), so a handler never waits for one. A
request that stays unfinished for longer than `router.readTimeout` (see [limits](#limits)) gets
`408 Request Timeout` and its connection is closed.

A client that does not read its answer does not hold a worker either: a worker sends as fast as the
client takes the answer, and when the client does not keep up the waiting task has the rest, which
it sends bit by bit to all such clients without waiting for any of them. A client that takes almost
nothing for `router.writeTimeout` is closed.

HTTPS (`listenTls`) works the same way: an open but silent HTTPS connection costs no task either.
A new connection is "a request" until its handshake has ended: the task that called `run` reads
the client's first bytes, and a worker runs the handshake (at most 10 seconds between two
messages of the client, so a client that stalls cannot hold a worker for ever). The encrypted
stream is an object (keys, sequence numbers, the part of a record that has arrived); it goes
back to the waiting task with its connection and to a worker again when bytes arrive.

Because the router is copied to each connection's task, its handlers, middleware and fallback
must be functions that can be sent to another task (see [concurrency](concurrency.md)): top-level
functions, or lambdas that use only their parameters. A handler that uses a variable of the code
around it (`let count = 0` counted by a lambda) or a top-level `let` stops `run` with "this
function cannot be sent to another task". Keep what handlers share in a channel (a top-level
`const hits = Channel<integer>()`), or in a database or file.

## `Router`

`new Router()`, then routes; every method gives the router back, so calls can be chained.

| Method | |
| --- | --- |
| `router.get(pattern, handler)` | GET (also answers HEAD, without the body) |
| `router.post`, `put`, `patch`, `delete` | the other methods |
| `router.any(pattern, handler)` | every method |
| `router.route(method, pattern, handler)` | any method by name |
| `router.fallback(handler)` | requests no route matches (default: `notFound()`) |
| `router.use(middleware)` | middleware, see below |
| `router.staticFiles(prefix, folder)` | a folder of files, see [static files](#static-files) |
| `router.webSocket(pattern, handler)` | a WebSocket route, see [WebSockets](#websockets) |
| `router.handle(req)` | answers one request (what `run` calls; useful in tests) |
| `router.maxBody`, `router.maxHeader`, `router.maxUnsent` | size limits, see [limits](#limits) |
| `router.readTimeout`, `router.writeTimeout`, `router.idleTimeout` | time limits, see [limits](#limits) |
| `router.maxConnections`, `router.longTasks` | how many connections at a time, see [limits](#limits) |
| `router.allowedOrigins` | the other sites whose pages may open a WebSocket here, see [WebSockets](#websockets) |
| `router.keepAliveWait` | how long a worker waits for the next request of a connection, see [limits](#limits) |
| `router.peerHandshakes` | the most TLS handshakes of one client address at a time (HTTPS), see [limits](#limits) |
| `router.h2cUpgrade` | take `Upgrade: h2c` on plain HTTP (default false; deprecated), see [HTTP/2](#http2) |

A handler is a `(Request) => Response`. A pattern is a path whose parts may be `:name` (one part,
read with `req.param("name")`) or, at the end, `*name` (the rest of the path): `/users/:id`,
`/files/*path`. Routes are tried in the order they were added. A path that matches a route of
another method gets `405 Method Not Allowed`. A handler that throws gives `500 Internal Server
Error`; the error goes to the error output (`webserver: GET /boom: ...`).

**Middleware** is a `(Request, (Request) => Response) => Response`: it gets the request and the
next handler, and may answer by itself, change the request, or change the response. The first
added runs first.

```text
function requireLogin(req: Request, next: (Request) => Response): Response {
    if (req.header("authorization") == null) {
        return webserver.text("log in first", 401)
    }
    return next(req).withHeader("Cache-Control", "no-store")
}
router.use(requireLogin)
```

## `Request`

| Field / method | |
| --- | --- |
| `req.method` | `"GET"`, `"POST"`, ... |
| `req.path` | the path without the query in its one normal form, the one routes are matched against: %-escapes decoded, a single `/` before each part, none at the end. `/users/7`, `//users//7/` and `/%75sers/7` all give `"/users/7"`, so `req.path.startsWith("/admin")` in middleware guards every way to write the path |
| `req.target` | the path as sent, with the query |
| `req.query` | `Map<string, string>` of the query, decoded (`+` is a space) |
| `req.headers`, `req.header(name)` | the headers, names in lowercase |
| `req.body`, `req.text()` | the body as `u8[]` and as text |
| `req.params`, `req.param(name)` | the `:name` parts of the route's pattern |

## `Response`

`new Response(status, body: u8[], contentType)` with `status`, `headers` (a map) and `body`;
`res.withHeader(name, value)` sets a header and gives the response back; `res.push(path, headers?)`
promises an HTTP/2 client another answer (see [HTTP/2](#http2)), kept in `res.pushes` as
`webserver.PushPromise` values (`path`, `headers`). `Content-Length` and
`Connection` are added when it is sent. A header whose name is not a token or whose value has a
line break or another control character is never sent: the answer is a `500` instead (a value
taken from the request could otherwise add headers of its own). The helpers make the usual ones:

### `webserver.text(body, status?)`

`text(body: string, status: integer = 200): Response`: `text/plain; charset=utf-8`.

### `webserver.html(body, status?)`

`html(body: string, status: integer = 200): Response`: `text/html; charset=utf-8`.

### `webserver.jsonText(body, status?)`

`jsonText(body: string, status: integer = 200): Response`: JSON text already written,
`application/json`.

### `webserver.jsonValue(value, status?)`

`jsonValue<T>(value: T, status: integer = 200): Response`: `value` as JSON, through
`json.stringify`.

### `webserver.redirect(location, status?)`

`redirect(location: string, status: integer = 302): Response`: a redirect (301 for a permanent
one, 303 after a POST).

### `webserver.notFound(message?)`

`notFound(message: string = "Not Found"): Response`: 404 with a short text.

### `webserver.file(filePath)`

`file(filePath: string): Response`: the file with the content type of its extension; 404 when
there is no such file.

### `webserver.contentType(filePath)`

`contentType(filePath: string): string`: the content type for a file name by its extension
(`.html`, `.css`, `.js`, `.json`, `.png`, `.jpg`, `.svg`, `.wasm`, `.pdf`, `.woff2`, ...);
`application/octet-stream` when unknown.

### `webserver.urlDecode(s, plus?)`

`urlDecode(s: string, plus: boolean = false): string`: decodes %-escapes (bytes read as
UTF-8), and `+` as a space when `plus` is true. A `%` without two hex digits stays as it is.

## JSON

Out: `webserver.jsonValue(value)` (through `json.stringify`). In: read the body into a type where
the type is written, `const p: Point = json.parse(req.text())` (or `json.parse<Point>(...)`):
`json.parse` needs the type at the place it is called, so a generic helper cannot do it.
Invalid JSON, or JSON of another shape, throws: the answer is 500 unless the handler catches it
and answers 400 itself.

## HTTP/2

Nothing to turn on: the routes, middleware, fallback and limits are the same for both versions.

- HTTPS: `tls.server(...)` offers `h2` and `http/1.1` by ALPN when its options name no
  protocols, so a client that can speaks HTTP/2 and others HTTP/1.1. A list of one's own in
  `tls.Options.alpn` is kept (`["http/1.1"]`: HTTP/1.1 only). A client that picked `h2` is
  spoken to in HTTP/2 only: if it sends anything but the preface, it gets GOAWAY
  PROTOCOL_ERROR (RFC 9113 3.4), not an HTTP/1.1 answer.
- Plain HTTP: a connection that starts with the HTTP/2 preface (`PRI * HTTP/2.0`, "prior
  knowledge", as `curl --http2-prior-knowledge` and `http2.connect("http://...")` send) speaks
  HTTP/2; others HTTP/1.1.
- `Upgrade: h2c` (RFC 7540 3.2) is **deprecated** (RFC 9113 dropped it) and off unless
  `router.h2cUpgrade = true`. Then a first request on a plain connection with `Upgrade: h2c`,
  `Connection: Upgrade, HTTP2-Settings` and the client's SETTINGS in `HTTP2-Settings` (base64url) is
  answered `101 Switching Protocols`; the connection goes on in HTTP/2 (the client sends the preface)
  and that request, its body too, is stream 1, answered over HTTP/2. An upgrade asked otherwise (no
  or a malformed `HTTP2-Settings`, a setting out of range, HTTP/1.0, CONNECT) is not taken: the
  request is answered over HTTP/1.1, as it is when `h2cUpgrade` is false. For old clients such as
  `curl --http2` on `http://`; prior knowledge and HTTPS need nothing.
- A handler sees the same `Request`: `req.method`, `req.target` (`:path`), the headers with
  `host` taken from `:authority`, the `cookie` headers joined with `; `, and
  `req.header(":version")` `"HTTP/2.0"` (`"HTTP/1.1"` on HTTP/1.1). The `Response` goes out as
  HEADERS and DATA with `content-length` (not for 204 and 304), without the connection headers of
  HTTP/1.1; a HEAD request gets no body; a status below 200 that is not a WebSocket's 101 becomes 500.
- Each request of a connection goes to a handler task of that connection (up to 16 at a time, and 256
  for all connections together; more wait in order, and a connection that gets no handler task
  answers its requests itself), so **the streams of one connection are answered at the same time**: a slow
  handler holds up only its stream. The connection's own task reads and writes the frames, keeps
  the flow-control windows and is woken by the handler tasks when an answer is ready. When no
  stream is open and nothing arrives within `router.keepAliveWait`, the connection goes back to
  the server's waiting set like an HTTP/1.1 one (with its HTTP/2 state) and costs no task.
- Refused as RFC 9113 says (each with its error code, tested by a hostile client and h2spec):
  malformed requests (uppercase names, pseudo-headers missing, twice, after a header or unknown,
  connection headers, `te` other than `trailers`, a value with a line break, NUL or space at an
  end, `host` against `:authority`, `content-length` against the body) get RST_STREAM
  PROTOCOL_ERROR; frame and connection errors get GOAWAY with the code, then the connection is
  closed (what the client still sends is read for up to a second first, so the GOAWAY is not lost).
  A classic CONNECT (a proxy tunnel) gets `405`.
- Limits of HTTP/2: frames of 16 KiB; a header block of at most 64 KiB compressed in at most 64
  frames, 64 KiB decoded (`router.maxHeader` too: more gets `431`); 100 streams open at once (more
  get REFUSED_STREAM); windows of 64 KiB per stream and 1 MiB per connection, and the bodies held
  for requests not yet given to a handler at most 4 × `router.maxBody`; `router.maxBody` per body
  (`413`); `router.readTimeout` for a request's body (`408`) and for a header block left unfinished
  (GOAWAY); `router.writeTimeout` for an answer the client gives no window for (RST_STREAM CANCEL) and
  for a client that does not read (closed). No new request of a connection is begun while 1 MiB of its
  answers waits to be taken. Floods end the connection with ENHANCE_YOUR_CALM: more than 1000 control frames
  (PING, SETTINGS, PRIORITY, empty DATA, unknown types) without a request between, or more than
  100 streams the client opened and reset before their answer (and more than it let finish:
  "rapid reset"), or a header block in more than 64 CONTINUATION frames.
- **Server push** (RFC 9113 8.4): `res.push(path, headers = [])` (`headers`: `(string, string)[]`)
  promises the client a `GET` of `path` (beginning with `/`) on this server, with the request's
  scheme and authority. A PUSH_PROMISE goes before the answer's HEADERS, and the promised request
  goes through the router like the client's own (middleware too), on a stream of its own; its
  answer is sent there. Nothing is pushed over HTTP/1.1, to a client that said
  SETTINGS_ENABLE_PUSH = 0 (browsers do now: push is of little use to them), from a pushed answer,
  after GOAWAY, or beyond 32 pushed streams open at once (fewer when the client's
  SETTINGS_MAX_CONCURRENT_STREAMS says so); a push whose path does not begin with `/` or whose
  headers cannot go in a request (connection headers, `host`, `content-length`, `te`, a bad name or
  value) is left out. A client that resets pushed streams is not counted as a rapid reset.

  ```text
  router.get("/", (req: Request) => webserver.html(page).push("/style.css").push("/app.js"))
  ```

- **Priorities** (RFC 9218): a request's `priority` header (`u=0` to `u=7`, default 3; `i` for an
  incremental answer) and PRIORITY_UPDATE frames, also one that comes before its stream (kept for
  up to 32 streams), decide the order in which answers waiting for flow-control window get their
  DATA: lower urgency first; within one urgency the answers that are not incremental one after the
  other by stream number, then the incremental ones a frame each in turn. This side says
  SETTINGS_NO_RFC7540_PRIORITIES = 1; RFC 7540's priority tree (PRIORITY frames, the priority in
  HEADERS) is checked and ignored. Refused: PRIORITY_UPDATE on a stream other than 0 or for stream 0,
  or for a pushed stream never promised (PROTOCOL_ERROR), shorter than 4 bytes (FRAME_SIZE_ERROR);
  SETTINGS_NO_RFC7540_PRIORITIES other than 0 or 1, or changed (PROTOCOL_ERROR). A value that is not
  a priority (`u=9`, `i=?2`) is ignored.

## WebSockets

```text
function chat(req: Request, ws: websocket.WebSocket) {
    ws.sendText(`hello ${req.param("room")}`)
    while (true) {
        switch (ws.receive()) {
            case websocket.Message.Text(t):
                ws.sendText(`echo: ${t}`)
                break
            case websocket.Message.Close(code, reason):
                return
            default:
                break
        }
    }
}
router.webSocket("/chat/:room", chat)
```

`router.webSocket(pattern, handler)`: a request for a WebSocket at a path that `pattern` matches is
agreed with, after the middleware (which may answer instead, such as `401`; the answer it adds
headers to becomes the handshake's), and `handler: (Request, websocket.WebSocket) => void` gets
the request and the open [WebSocket](internal-websocket.md); the WebSocket is closed when it
returns (1000; 1011 when it threw). It runs in the connection's worker (HTTP/1.1) or in a task of
its own (HTTP/2), for as long as it takes. Over HTTP/1.1 the request is a GET with `Upgrade:
websocket`, answered `101`; over HTTP/2 an extended CONNECT with `:protocol` `websocket` (RFC
8441: the server sends SETTINGS_ENABLE_CONNECT_PROTOCOL = 1), answered `200`, and the WebSocket
is one stream of the connection, beside its other streams. A `Sec-WebSocket-Version` other than 13
gets `426` with `Sec-WebSocket-Version: 13`; a path without a WebSocket route gets `404`; a
request for a WebSocket route without the WebSocket headers goes to the other routes. An
extended CONNECT for another protocol gets `404`.

A browser lets a page of any site open a WebSocket to this server, and sends this server's cookies
along. So a request whose `Origin` is not the server's own (the host and port of its `Host` header)
gets `403 Forbidden`, unless `router.allowedOrigins` names it: `router.allowedOrigins =
["https://app.example"]`, or `["*"]` for every site (then the handler must check who asks in another
way than by cookies). A request without `Origin` comes from a program, not a page, and is let through.

A WebSocket whose client is silent for `router.idleTimeout` while the handler waits in `receive` gets
a ping, and is lost (`Message.Close(1006, ...)`) when nothing comes for as long again.

## Static files

`router.staticFiles("/static", "public")` answers `GET /static/css/site.css` with
`public/css/site.css`, with its content type; a folder gives its `index.html`; a missing file
gives 404. A path with a `..` part (also written `%2e%2e`), a `:`, a 0 byte or an empty part
(an escaped `/` or `\` at its start: `%2Fetc%2Fpasswd`) gets `403 Forbidden`, so nothing outside
the folder is served. On Windows a path must spell the names as they are, as it must on Linux: other
capitals, a dot or space added at the end, a short name (`SECRET~1.ENV`) or a device (`nul`) give 404,
so a check of the name (`req.path.endsWith(".env")`) cannot be walked around.

## Limits

- `router.maxBody` (default 1 000 000 bytes): a larger body gets `413 Payload Too Large`
  with `Connection: close`. The body is not read: what has already arrived is dropped and the
  connection is closed at once, so a client that goes on sending holds no worker.
- `router.maxHeader` (default 16 384 bytes): a longer request line and headers get `431`.
- A head that another server in front could read in another way gets `400`: a CR or LF that is
  not part of a CR LF, another control character, a folded header line, a header name with a
  space or no `:`, two `Content-Length` or two `Host` headers, no `Host` in HTTP/1.1, or a length that
  is not plain digits.
- `router.readTimeout` (default 30 000 milliseconds): how long a request may take from its first
  byte to its last (head and body); a slower one gets `408 Request Timeout` and the connection is
  closed. A new connection that sends nothing for as long is closed without an answer.
- `router.writeTimeout` (default 60 000 milliseconds; 0: none): a client that takes less than a byte
  per millisecond of its answer over this time is closed (it may take up to twice this time to be seen).
  A slow client that does read gets the whole answer, however long it takes.
- `router.idleTimeout` (default 60 000 milliseconds; 0: none): a kept-alive connection that sends no
  other request for this long is closed (HTTP/2: GOAWAY); for a WebSocket see [above](#websockets).
- `router.maxConnections` (default 10 000): with as many open, the one that has been idle longest (a
  second at least) is closed for a new one; with none idle, new ones wait in the system's queue. The same
  happens when the system has no more descriptors.
- `router.longTasks` (default 256): how many WebSockets and busy HTTP/2 connections may keep a task of
  their own at a time, besides the 256 workers; a WebSocket beyond them gets `503`. A 64-bit program has
  room for thousands. A 32-bit one (`-t x86` without `--arch x86_64`) has 4 GiB of addresses for
  everything, about a thousand tasks in all, and ends when they run out: build a public server for x86_64.
- `router.maxUnsent` (default 134 217 728 bytes): how much of the answers is kept for clients slower than
  the server; beyond it the one that has taken nothing for longest is closed.
- `router.keepAliveWait` (default 1 millisecond, at most 100; 0 turns it off): after it has answered a request a worker waits this long for the next request of the same connection before it gives the connection back to the server's waiting set. A client that sends its next request at once (keep-alive) is answered without the way through the server's waiting set; with `router.keepAliveWait = 0` the connection goes back at once, which suits a server that gets many short connections or bursts of new ones (the worker is free at once instead of after the wait, which on Windows is one clock tick). Measured on Windows 11 (x86-64, 1 000 idle connections, medians of 12 runs each): 100 new connections answered in 10 ms with the wait and 11 ms without; a request on a kept-alive connection 77 us with and 76 us without; 100 requests on kept-alive connections 1 ms either way; about 100 worker threads for the burst either way. So the setting makes no measurable difference for that load; it is there for programs whose load looks different, and for the case that a worker waiting on an answered connection is a problem. Values above 100 count as 100, below 1 as 0.
- `router.peerHandshakes` (HTTPS, default 8; 0 turns it off): the most TLS handshakes of one client
  address (`net.peerAddress`) that run or wait for a slot at the same time. A new connection of an
  address that has that many is closed at once, so a client that sends a whole ClientHello and then
  goes silent holds at most 8 of the 64 handshake slots. Many clients behind one address (a NAT)
  share the 8: raise it for such a server. While 16 or more handshakes run or wait, a handshake that
  starts gets 3 s to finish instead of 10 s.
- Request bodies sent in chunks (`Transfer-Encoding: chunked`) get `501`; a connection answers
  at most 100 requests before it is closed.
- Not yet: compressed answers, cookies and forms helpers.
- JS and wasm (E0943) have no sockets.

See also: [internal.http](internal-http.md), [internal.http2](internal-http2.md),
[internal.websocket](internal-websocket.md), [internal.net](internal-net.md),
[internal.json](internal-json.md), [concurrency](concurrency.md).
