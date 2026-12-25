# internal.websocket

> **In short.** WebSockets (RFC 6455) on top of [internal.net](internal-net.md): `connect(host,
> port, path)` opens one as a client, `accept(connection)` turns a connection from `net.accept`
> into one on the server side. Both sides then `sendText`, `sendBytes`, `receive` a `Message`
> (`Text`, `Bytes` or `Close`) and `close`. Pings are answered on their own. Written in Aevium;
> works where `internal.net` works: the interpreter, x86 and native code. `wss://` (over TLS):
> `connectOver` and `acceptOver` with a connection of [internal.tls](internal-tls.md). Over
> HTTP/2 (RFC 8441): [`http2.websocketOver`](internal-http2.md#websockets-and-other-tunnels-rfc-8441)
> as a client, and [`router.webSocket`](internal-webserver.md#websockets) routes on a server, which
> take WebSockets over HTTP/1.1 and HTTP/2 alike.

**On this page**: [`connect`](#websocketconnecthost-port-path) ·
[`accept`](#websocketacceptconnection) · [`WebSocket`](#websocket) · [`Message`](#message) ·
[`acceptKey`](#websocketacceptkeykey) · [limits](#limits)

A WebSocket is a connection that stays open after an HTTP request, so that both sides can send
messages whenever they like: chat, games, live updates in a web page.

```aevium
import * as net from internal.net
import * as websocket from internal.websocket
import { Message } from internal.websocket

function main() {
    const server = net.listen("127.0.0.1", 0)
    const port = net.localPort(server)
    const echo = spawn {
        const ws = websocket.accept(net.accept(server))
        let open = true
        while (open) {
            switch (ws.receive()) {
                case Message.Text(t):
                    ws.sendText(`you said: ${t}`)
                    break
                case Message.Bytes(d):
                    ws.sendBytes(d)
                    break
                case Message.Close(code, reason):
                    open = false
            }
        }
    }
    const ws = websocket.connect("127.0.0.1", port, "/chat")
    ws.sendText("hello")
    switch (ws.receive()) {
        case Message.Text(t):
            print(t)
            break
        default:
            print("something else")
    }
    ws.close()
    echo.wait()
    net.close(server)
}
```

```text
you said: hello
```

### `websocket.connect(host, port, path)`

`connect(host: string, port: integer, path: string = "/"): WebSocket`: connects to `host` and
`port`, asks for a WebSocket at `path`, and checks the server's answer. Error if nobody listens
there or the server does not agree (the message names what it answered).

### `websocket.accept(connection)`

`accept(connection: integer, allowedOrigins: string[] = []): WebSocket`: the server side. Reads the
handshake request from a connection that `net.accept` gave and agrees to a WebSocket. A request that
is not a WebSocket handshake gets `400 Bad Request`, the connection is closed, and `accept` throws, so a
server loop can catch the error and go on with the next connection. The request's path and headers
are kept in the `WebSocket` (`ws.path`, `ws.headers`), to decide what the client asked for.

A request from a page of another site (see `originAllowed` below) gets `403 Forbidden` the same way;
`allowedOrigins` names the sites that may connect besides the server's own.

### `websocket.originAllowed(headers, allowed)`

`originAllowed(headers: Map<string, string>, allowed: string[]): boolean`: whether a WebSocket asked for
with these handshake headers (names in lowercase) may be opened. A browser lets a page of any site open a
WebSocket to any server and sends that server's cookies along; only `Origin` tells which site it was.
True when there is no `Origin` (a program, not a page), when it is the server's own (its host and port
are those of `Host`), or when `allowed` has it (`"https://app.example"`; `"*"`: every site). `accept`,
`acceptOver` and internal.webserver ask it; it is exported for servers that answer the handshake themselves.

```aevium
import * as websocket from internal.websocket

const asked: Map<string, string> = new Map()
asked.set("host", "chat.example")
asked.set("origin", "https://evil.example")
print(websocket.originAllowed(asked, []), websocket.originAllowed(asked, ["https://evil.example"]))
```

```text
false true
```

### `websocket.connectOver(stream, host, path?)`

`connectOver(stream: Stream, host: string, path: string = "/"): WebSocket`: the client's
handshake over a connection that is already open, `host` being what the Host header says. This
is how `wss://` works: `websocket.connectOver(tls.connect("example.com", 443), "example.com",
"/chat")`; this is the one way to open a `wss://` WebSocket.

### `websocket.acceptOver(stream)`

`acceptOver(stream: Stream, allowedOrigins: string[] = []): WebSocket`: the server's side over an open
connection, such as one from [`tls.accept`](internal-tls.md#serving): a `wss://` server.

A `Stream` is an interface: anything with `streamReadBytes(max)`, `streamReadLine()`,
`streamWriteBytes(data)`, `streamClose()` and `streamReadWithin(max, ms)` (`streamReadBytes(max)`, but
`null` when nothing whole has arrived within `ms` milliseconds; the part that has is kept), such as an internal.tls `Connection`. (The
prefix keeps the names apart from a program's own `close` and `readBytes` methods: for the
checks of [tasks](concurrency.md), a call through an interface may reach every method of its
name, and one that uses a top-level variable would then be refused in a task, E0483.) `SocketStream` (`new
websocket.SocketStream(socket)`) is an internal.net socket as a `Stream` (its `writeTimeout`, default
60 000 milliseconds, 0: none, is how long the other side may take nothing of what is sent); `connect` and
`accept` use it. internal.webserver reads and writes its connections through the same
interface.

A `PollStream` is a `Stream` on a socket of its own whose owner does the sending: besides the methods
above it has `streamWire(data)`, which gives the bytes that carry `data` on the socket (encrypted
records) instead of sending them, `streamEnd()`, the bytes that end the stream (a close_notify; nothing
can be sent after them), and `streamProtocol()`, the application protocol agreed with ALPN ("" when
none, or not TLS). An internal.tls `Connection` is one. internal.webserver uses it to leave silent
connections, and clients that do not read, without a task of their own ([its page](internal-webserver.md)).

### `websocket.writeFully(socket, data, ms)`

`writeFully(socket: integer, data: u8[], ms: integer)`: sends all of `data` on an internal.net socket,
like `net.writeBytes`, but throws when the other side stops reading: when a wait of `ms` milliseconds
takes less than a byte per millisecond (0: no limit). Part of `data` may have gone then, so the
connection is of no more use. The modules that send on sockets use it.

A WebSocket over HTTP/2 is one stream of the connection: its `Stream` is an `http2.Tunnel` on
the client and a stream end of the server's connection task on the server. Both are made by
those modules (there is no handshake of RFC 6455 on them: the extended CONNECT is it), so the
`WebSocket` is the same to use.

### `websocket.acceptKey(key)`

`acceptKey(key: string): string`: the `Sec-WebSocket-Accept` answer to a client's
`Sec-WebSocket-Key` (the [SHA-1](internal-hash.md#hashsha1data-hashsha1texts-hashsha1hexs) of
the key and a fixed text, in Base64). `accept` and `connect` use it; it is exported for servers
that read the request themselves.

```aevium
import * as websocket from internal.websocket

print(websocket.acceptKey("dGhlIHNhbXBsZSBub25jZQ=="))
```

```text
s3pPLMBiTxaQ9kYGzzhZRbK+xOo=
```

## `WebSocket`

What `connect` and `accept` give.

| Member | What it does |
|---|---|
| `ws.sendText(message)` | sends a text message |
| `ws.sendBytes(data)` | sends a binary message (`u8[]`) |
| `ws.receive()` | waits for the next `Message` (see below) |
| `ws.ping(data?)` | sends a ping; the answer (a pong) is skipped by `receive` |
| `ws.close(code?, reason?)` | sends a close message (`code` 1000, a normal close, by default), waits for the other side's answer (5 seconds at most) and closes the connection |
| `ws.idleTimeout` | how many milliseconds the other side may be silent while `receive` waits (default 0: for ever): then it gets a ping, and the connection is lost (1006) when nothing comes for as long again |
| `ws.isClosed()` | whether the conversation is over |
| `ws.path` | the path of the handshake (`"/chat"`) |
| `ws.headers` | the handshake's headers (the request's on the server, the response's on the client), names in lowercase |
| `ws.socket` | the `internal.net` handle underneath (-1 over another stream) |
| `ws.stream` | the `Stream` it talks over (the socket, or a TLS connection) |

`receive` does the protocol's housekeeping on the way: it answers pings, skips pongs, and puts a
message that was sent in pieces back together. When the other side closes, `receive` answers
the close, closes the connection and gives `Message.Close`, and does so again on every later
call. Sending after `close` is an error.

## `Message`

```aevium
export enum Message {
    Text(text: string),
    Bytes(data: u8[]),
    Close(code: integer, reason: string),
}
```

One message received. `Close` carries the other side's code (1000 a normal close, 1001 going
away, 1005 when it sent none) and reason; 1006 means the connection ended without a close
message.

## Tasks

`receive`, `accept` and `connect` wait. As with [internal.net](internal-net.md#waiting-and-tasks),
a waiting call blocks only its own task, so a server handles each client in its own task
(`spawn`), and one program can hold both ends, as above.

## Limits

Aevium has no ... yet: `connect("wss://...")` with an address (use `connectOver(tls.connect(...), ...)`),
extensions such as compression, subprotocols
(`Sec-WebSocket-Protocol` is not sent or checked), and WebSockets on JS
and wasm (they would use the browser's `WebSocket`). A server does not insist that a client masks
its messages (the protocol says it should), and a message is held in memory whole: a message or
frame over `ws.maxMessage` bytes (default 64 MiB; set it lower for small messages:
`ws.maxMessage = 65536`) ends the conversation with close code 1009 (`Message.Close(1009, "a
message is too large")`) before its bytes are kept. The handshake's head may be 64 KiB with 200 headers (larger: `accept` answers 431
and throws) and must come within 30 seconds, and a path or host with a space or control character is refused by `connect`.

See also: [internal.net](internal-net.md), [internal.http](internal-http.md),
[internal.hash](internal-hash.md), [concurrency](concurrency.md).
