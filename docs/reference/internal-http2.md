# internal.http2

> **In short.** HTTP/2 (RFC 9113), the client side, written in Aevium over
> [internal.net](internal-net.md) and [internal.tls](internal-tls.md), with the header compression
> of [internal.hpack](internal-hpack.md). For plain requests use [internal.http](internal-http.md):
> `http.send` speaks HTTP/2 when a TLS server picks `h2` by ALPN, and HTTP/1.1 otherwise. This
> module is for a connection of one's own that carries many requests at once, and for WebSockets
> over HTTP/2 (RFC 8441). The server side is in [internal.webserver](internal-webserver.md).

```text
import * as http2 from internal.http2

const c = http2.connect("https://example.com")
const a = c.start("GET", "/a.css", [], [])
const b = c.start("GET", "/b.js", [], [])
print(c.wait(a).status, c.wait(b).data.length)   // both travel at the same time
c.close()
```

## How concurrency works

One task owns a `Connection` and makes every call on it; there are no tasks inside. `start` and
`wait` read and handle whatever frames arrive, for any stream, until what they need is there, so
the answers of streams that were started but not yet waited for are kept until their `wait`.
Start several streams, then wait for each. To use HTTP/2 from several tasks, give each its own
connection, or let one task own the connection and pass answers over channels.

## `http2.connect(url, options?, timeout?, upgrade?)`

`connect(url: string, options: tls.Options || null = null, timeout: integer = 60000, upgrade: boolean = false): Connection`:
connects to the server of `url` (its path is not used). `https://` asks for `h2` by ALPN (with
`options` for the TLS side; its `alpn` is replaced) and refuses a server that picks something else
with an `Http2Error` whose code is HTTP_1_1_REQUIRED. `http://` speaks HTTP/2 at once ("prior
knowledge", h2c), for servers known to speak it. `timeout` is the most milliseconds for the TCP
connection and for each wait after it (0: no limit).

`upgrade` (`http://` only) is **deprecated**: RFC 9113 3.1 dropped the `Upgrade: h2c` of RFC 7540
3.2, and prior knowledge or TLS with ALPN is the way now; it is there for old servers that only
speak HTTP/2 after it. The connection starts as HTTP/1.1 with a `GET` of the address's path (and
query) carrying `Upgrade: h2c` and this side's SETTINGS in `HTTP2-Settings`; when the server
answers `101 Switching Protocols` with `Upgrade: h2c`, the connection goes on in HTTP/2 and the
answer to that `GET` comes on stream 1 (`wait(1)` gives it). Any other answer, or a 101 to
something else, is an `Http2Error` with HTTP_1_1_REQUIRED that names it (the connection is closed).

```text
const c = http2.connect("http://old.example/index.html", null, 60000, true)
print(c.wait(1).status)              // the GET that asked for the upgrade
print(c.request("GET", "/b").status) // then HTTP/2 as usual
```

## `http2.open(socket, secure, authority, scheme)`

`open(socket: integer, secure: tls.Connection || null, authority: string, scheme: string): Connection`:
HTTP/2 on a connection that is already open (`secure` null: cleartext). `authority` is the
`:authority` of every request, `scheme` `"https"` or `"http"`. Sends the preface and this side's
SETTINGS. An `authority` that is not a host, or a host and a port, is refused.

### `http2.validHost(host, ip6)`

`validHost(host: string, ip6: boolean): boolean`: whether `host` can be the host of an address: letters,
digits, `-`, `.`, `_` and `~`, or with `ip6` (what stands between brackets) hex digits, `:` and `.`. A
line break in a host would end its header line, and what follows would be a header or a request of its
own; `connect`, `open` and internal.http refuse such a host before they connect.

```aevium
import * as http2 from internal.http2

print(http2.validHost("example.com", false), http2.validHost("a\r\nX: y", false))
```

```text
true false
```

## The `Connection`

Fields: `socket`, `secure`, `authority`, `scheme`, `readTimeout` (ms the server may go without sending
any of an answer or taking any of a request, 0: none; PING and interim `1xx` answers do not count),
`deadline` (a `time.clock()` reading after which waits fail, 0: none), `maxBody` (the most bytes
of one answer's body, 64 MiB), `settingsTimeout` (ms, default 10000, 0: none: how long the server
may take to acknowledge this side's SETTINGS, counted from the preface; past it a wait that finds
nothing throws SETTINGS_TIMEOUT).

### `connection.start(method, path, headers, body)`

`start(method: string, path: string, headers: (string, string)[], body: u8[]): integer`: sends a
request and gives its stream number. Header names are sent in lowercase; `Connection`,
`Keep-Alive`, `Proxy-Connection`, `Transfer-Encoding`, `Upgrade` and `Host` are left out
(`:authority` takes the place of `Host`). The body is sent with flow control. Waits while as many
streams are open as the server allows. At most 256 streams may be started and not yet waited for
(open, or answered and held): one more throws REFUSED_STREAM (waiting could not free a place held
by an answer nobody waits for). When the server answers in full before the body is all sent, the
rest is not sent and the stream is reset with NO_ERROR (RFC 9113 8.1); the answer is kept.

### `connection.wait(id)`

`wait(id: integer): Answer`: the whole answer of a stream. Throws an `Http2Error` when the server
reset the stream, went away without handling it (GOAWAY: the request may be sent again; `remote`
is true), the connection failed, or the answer broke a rule or limit.

### `connection.request(method, path, headers?, body?)`

`request(method: string, path: string, headers: (string, string)[] = [], body: u8[] = []): Answer`:
`start` and `wait` in one.

### `connection.cancel(id)` and `connection.pending()`

`cancel(id: integer)`: gives up a stream from `start`: one still open is reset with
RST_STREAM(CANCEL), and its answer, also one already here, is dropped; frames the server still
sends for it are ignored. An unknown stream (never started, waited for or cancelled already) is
nothing to do. `pending(): integer`: streams started and not yet waited for or cancelled.

### Server push: `connection.allowPush(on)`, `connection.takePushes()`

Server push (RFC 9113 8.4) is off on a new connection (SETTINGS_ENABLE_PUSH = 0, as browsers do
now): a server that pushes anyway is a PROTOCOL_ERROR. `allowPush(on: boolean)` sends
SETTINGS_ENABLE_PUSH = 1 (or 0 again). Then each PUSH_PROMISE the server sends on a request of this
side becomes an `http2.Push` (fields `id`, the promised even stream; `parent`, the request it came
with; `method`, `path` and `headers` of the promised request). `takePushes(): Push[]` hands over
those that came since the last call (promises are read with the frames of `start`, `wait`, ...: a
push promised on a request is there once that request's `wait` returns). Each is the caller's to
`wait(push.id)` for (its answer as an `Answer`) or `cancel(push.id)` (RST_STREAM CANCEL); until
then it is held and counts against the 256 streams kept. After `allowPush(false)`, promises the
server sent before it read the change are still taken.

```text
const c = http2.connect("https://example.com")
c.allowPush(true)
const page = c.request("GET", "/")
for (const p of c.takePushes()) {
    print(p.path, c.wait(p.id).data.length)
}
```

What is refused: a promise while push is off, on stream 0, on a stream this side did not open
(or has closed), of a stream number that is odd or not higher than the last, or without its
stream number (the connection, PROTOCOL_ERROR); a promise that is not a `GET` or `HEAD` of the same
scheme and authority with no body, lacks or repeats a pseudo-header, or has a malformed or
connection-specific header (that stream: RST_STREAM PROTOCOL_ERROR); a promise on a request the
server has already ended (the connection); more than the 256 streams kept or 100 pushed streams
open (RST_STREAM REFUSED_STREAM). A promise on a stream this side cancelled is reset with
CANCEL.

### Priorities: `connection.prioritize(id, urgency, incremental?)`

RFC 9218: a request's first priority is its `priority` header (`start("GET", "/a", [("priority",
"u=1, i")], [])`); `prioritize(id: integer, urgency: integer, incremental: boolean = false)` changes
it later with a PRIORITY_UPDATE frame (`urgency` 0, first, to 7, last; default 3; `incremental`: an
answer that is of use in parts, shared with others of its urgency). The server may follow it or
not. This side says SETTINGS_NO_RFC7540_PRIORITIES = 1; the old priority tree of RFC 7540 (PRIORITY
frames, the priority in HEADERS) is checked (a PRIORITY frame that is not 5 bytes, or a stream that
depends on itself, is a stream error) and otherwise ignored. A PRIORITY_UPDATE from a server is a
PROTOCOL_ERROR (RFC 9218 7.1).

### `connection.close()`

`close()`: a GOAWAY that says nothing went wrong, then the socket is closed.
`isGoingAway(): boolean` says whether the server sent a GOAWAY (no new stream can start).
`greet()` sends the preface; `open` calls it.

## WebSockets and other tunnels (RFC 8441)

```text
const c = http2.connect("https://example.com")
const ws = http2.websocketOver(c, "/chat")
ws.sendText("hello")
print(c.request("GET", "/status").status)   // other streams go on meanwhile
```

### `http2.websocketOver(conn, path?, headers?)`

`http2.websocketOver(conn, path = "/", headers = []): websocket.WebSocket`: an extended CONNECT
with `:protocol` `websocket` to `path` (`headers` go with it: `origin`,
`sec-websocket-protocol`, ...), then a client [WebSocket](internal-websocket.md) on that stream
(no `Sec-WebSocket-Key`: the server answers 200, not 101).

`connection.allowsTunnels(): boolean`: whether the server takes extended CONNECT (its SETTINGS
said SETTINGS_ENABLE_CONNECT_PROTOCOL = 1); waits for the server's SETTINGS.

`connection.openTunnel(path, protocol, headers = []): Tunnel`: the extended CONNECT itself. It
waits for the server's SETTINGS and refuses with CONNECT_ERROR, sending nothing, when the server
does not take extended CONNECT; an answer other than 2xx is an `Http2Error` with CONNECT_ERROR
that gives the status. `http2.Tunnel` (fields `conn`, `id`, `status`, `headers`) is a
`websocket.Stream` of the stream's data both ways; closing it ends this side of the stream (an
empty DATA with END_STREAM). A tunnel's data is credited back at once (no `maxBody`). Like the
connection, a tunnel or WebSocket over it belongs to the task that owns the connection.

## `http2.Answer`

`status`, `headers` (`Map<string, string>`, names in lowercase, repeated names joined with `, `),
`trailers` (the headers after the body; empty when none), `data` (`u8[]`), and `header(name)`.

## `http2.Http2Error`

What fails: an `Error` with `code` (the HTTP/2 error code), `codeName` (`"PROTOCOL_ERROR"`, ...),
`stream` (0: the whole connection) and `remote` (whether the server sent it). The codes are the
constants `http2.NO_ERROR`, `http2.PROTOCOL_ERROR`, `http2.INTERNAL_ERROR`,
`http2.FLOW_CONTROL_ERROR`, `http2.SETTINGS_TIMEOUT`, `http2.STREAM_CLOSED`,
`http2.FRAME_SIZE_ERROR`, `http2.REFUSED_STREAM`, `http2.CANCEL`, `http2.COMPRESSION_ERROR`,
`http2.CONNECT_ERROR`, `http2.ENHANCE_YOUR_CALM`, `http2.INADEQUATE_SECURITY` and
`http2.HTTP_1_1_REQUIRED`.

## `http2.errorName(code)`

`errorName(code: integer): string`: the name of an error code (`"UNKNOWN_0x..."` for others).

## Limits

What a server can make this side hold or do: frames of at most 16 KiB; a header block of at most
64 KiB compressed in at most 64 frames, and 64 KiB decoded; a body of at most `maxBody`; at most
100 open streams (fewer when the server says so); windows of 256 KiB per stream and 1 MiB for the
connection; at most 1000 control frames (PING, SETTINGS, PRIORITY, RST_STREAM, empty DATA, unknown
types) in a row without an answer's headers or data; at most 256 streams started and not waited
for. Server push only after `allowPush(true)`. No classic CONNECT (a proxy tunnel; extended
CONNECT is there). A wait that runs out of time throws CANCEL and leaves the stream open (`cancel` drops it).

See also: [internal.http](internal-http.md), [internal.webserver](internal-webserver.md) (the
server side), [internal.websocket](internal-websocket.md), [internal.hpack](internal-hpack.md),
[internal.tls](internal-tls.md).
