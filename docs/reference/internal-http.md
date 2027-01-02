# internal.http

> **In short.** Web requests and a small web server, written in Aevium (no other program is
> needed): `http.get(url)` and the other short forms, or `http.send(url, options)` for any
> method, gives the whole answer (status, headers, body), or an `Error` when no answer came.
> HTTP/1.1 with `https://`, redirects, chunked bodies and a time limit, and HTTP/2 when a TLS
> server picks `h2` by ALPN ([internal.http2](internal-http2.md)). `http.serve(listener,
> handler)` answers requests.

**On this page**: [`send`](#httpsendurl-options) · [the answer: `Response`](#the-answer-response) ·
[`Options`](#options) · [`get`](#httpgeturl-headers) · [`head`](#httpheadurl-headers) ·
[`post`](#httpposturl-body-headers) · [`put`](#httpputurl-body-headers) ·
[`patch`](#httppatchurl-body-headers) · [`delete`](#httpdeleteurl-headers) · [`Connections`](#httpconnections) ·
[`begin`](#httpbeginurl-options) ·
[`serve`](#httpservelistener-handler-count) · [targets](#targets) · [limits](#limits) ·
[language 0.6](#projects-written-for-language-06)

```aevium
import * as http from internal.http
import * as net from internal.net

function answer(method: string, path: string, body: string): string {
    if (path == "/missing") {
        return "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"
    }
    `${method} ${path} ${body}`
}

function main() {
    const listener = net.listen("127.0.0.1", 0)
    const base = `http://127.0.0.1:${net.localPort(listener)}`
    const asker = spawn {
        const lines: string[] = []
        for (const r of [http.get(`${base}/hello`), http.post(`${base}/echo`, "hi"), http.get(`${base}/missing`)]) {
            switch (r) {
                case a: http.Response:
                    lines.push(`${a.status} ${a.ok()} ${a.header("Content-Type") ?? "-"} [${a.text()}]`)
                    break
                case e: Error:
                    lines.push(e.message)
            }
        }
        lines
    }
    http.serve(listener, answer, 3)
    for (const l of asker.wait()) {
        print(l)
    }
}
```

```text
200 true text/plain; charset=utf-8 [GET /hello ]
200 true text/plain; charset=utf-8 [POST /echo hi]
404 false - []
```

### `http.send(url, options?)`

`send(url: string, options?: Options): Response || Error`: makes a request. Without options it
is a GET that follows redirects and waits at most 60 seconds.

- `url` is an `http://` or `https://` address; another scheme is an `Error`.
- The answer to every request is a `Response`, also when the status is 404 or 500 (look at
  `ok()` or `status`). An `Error` means that no answer came: no connection, a TLS handshake
  that failed, an answer that is not HTTP or is cut short, the time limit. Its message starts
  with ``request to `<url>` failed: ``.
- The request is HTTP/1.1 with `Host`, `User-Agent: aevium` and `Accept: */*` (unless given),
  `Content-Length` when there is a body (always for POST, PUT and PATCH) and
  `Connection: close`: one connection per request. When an `https://` server picks `h2` by ALPN
  (the client offers `h2` and `http/1.1`), the request goes as HTTP/2 instead, through
  [internal.http2](internal-http2.md), still one connection per request; `h2c: true` speaks HTTP/2
  at once on `http://` (prior knowledge).
- The answer's body is read by its `Content-Length`, chunked (`Transfer-Encoding: chunked`), or
  up to the end of the connection. Interim answers (`100 Continue`) are skipped.
- `https://` is TLS 1.3 from [internal.tls](internal-tls.md): the server's certificate is
  checked against the trusted roots of `tls.defaultRoots()` (those of `tls.useRoots`, the PEM
  bundle named by `SSL_CERT_FILE`, or the system's) and the host name.

```aevium
import * as http from internal.http

switch (http.get("http://127.0.0.1:9/")) {
    case r: http.Response:
        print("status", r.status)
        break
    case e: Error:
        print(e.message.startsWith("request to `http://127.0.0.1:9/` failed"))
}
```

```text
true
```

### The answer: `Response`

| Field / method | What it is |
|---|---|
| `status` | the status code: 200, 404, ... |
| `reason` | the words after it: `OK`, `Not Found`, ... |
| `headers` | `Map<string, string>` of the final answer (after redirects), names in lowercase; a name sent twice has its values joined with `, ` |
| `body` | the body as text |
| `data` | the body as the bytes that came (`u8[]`), for an answer that is not text |
| `trailers` | `Map<string, string>` of the headers sent after the body (HTTP/2 only; empty when none), names in lowercase |
| `setCookies` | every `Set-Cookie` line of the answer, one string each (`headers` joins repeated names with `, `, which cuts a cookie date in two) |
| `ok()` | whether the status is 200 to 299 |
| `header(name)` | one header (any upper / lower case), or `null` |
| `text()` | the body |

### `Options`

Every field is optional: `http.send(url, { method: "PUT", body: "x", timeout: 5000 })`.

| Field | Default | What it does |
|---|---|---|
| `method` | `"GET"` | any word, written in capitals when sent (`"options"` sends `OPTIONS`) |
| `headers` | none | `Map<string, string>`, sent as given (`{ "Authorization": "Bearer t" }`) |
| `body` | none | sent as it is; as `text/plain;charset=UTF-8` unless a `Content-Type` header says otherwise |
| `data` | none | a body of bytes (`u8[]`) instead of `body` (not both: an `Error`); as `application/octet-stream` unless a `Content-Type` header says otherwise; not on the JS-hosted targets (an `Error`) |
| `followRedirects` | `true` | follows 301, 302, 303, 307 and 308 (at most 20); `false` gives the redirect itself |
| `timeout` | `60000` | the most milliseconds to wait for the answer (0: no limit; negative: an `Error`); longer is an `Error` (``... failed: no answer within 300 ms``). The TCP connect counts against it (`net.connectWithin`: ``no connection to host:port within 300 ms``), also after a redirect; the limit is for the whole request (all redirects) |
| `maxBody` | 64 MiB | the most bytes of the answer's body (0 to 64 MiB); a larger `Content-Length` or chunk is an `Error` before its bytes are read (sockets only) |
| `h2c` | `false` | `http://` only: speak HTTP/2 at once, without asking (h2c with prior knowledge) |
| `jar` | none | an [internal.cookies](internal-cookies.md) `CookieJar`: every hop sends its cookies (unless a `Cookie` header was given) and every `Set-Cookie` of every answer, redirects included, goes into it; not on the JS-hosted targets (an `Error`) |
| `cache` | none | an [internal.httpCache](internal-httpCache.md) `Cache`: per hop, a fresh stored answer is returned without the network, a stale one is revalidated (`If-None-Match` / `If-Modified-Since`, a `304` gives the stored answer; one within its `stale-while-revalidate` is given at once, see [`http.revalidate`](#httprevalidatecache-timeout)), answers are stored, a successful unsafe request invalidates; `Cache-Control: only-if-cached` in `headers` gives a 504 Response when nothing is stored; not on the JS-hosted targets |
| `site` | the request's own site | the page the request belongs to, as an address or a host name: the "site for cookies" for `SameSite` (a request whose site differs is cross-site; without `site` the request counts as a top-level navigation) |
| `allowPeer` | none | a function asked with the address the connection was made to (`net.peerAddress`), before anything is sent; `false` ends the request with an `Error`. It sees the real address, whatever name or redirect led there; the browser keeps public pages away from private addresses with it; not used on the JS-hosted targets |
| `connections` | none | an `http.Connections`: connections that stay open for the next request to the same server ([below](#httpconnections)); not used on the JS-hosted targets |
| `partition` | `""` | requests with another `partition` never share a kept connection, as a browser keeps sites apart |

Messages name the address without a user name or password (`https://***@host/...`); an address
with one is refused (send an `Authorization` header instead).

Redirects go as browsers send them: a 303, and a 301 or 302 after a POST, go on as a GET without
the body; 307 and 308 keep the method and the body. `Authorization`, `Cookie`,
`Proxy-Authorization` and `Host` headers are not sent to another site (other secret headers are
the caller's to watch). A redirect from `https://` to `http://` is an `Error`.

### `http.get(url, headers?)`

`get(url: string, headers?: Map<string, string>): Response || Error`: a GET request.

### `http.head(url, headers?)`

`head(url: string, headers?: Map<string, string>): Response || Error`: a HEAD request; the
answer has the status and the headers, and an empty body.

### `http.post(url, body, headers?)`

`post(url: string, body: string, headers?: Map<string, string>): Response || Error`: a POST
request with `body`.

### `http.put(url, body, headers?)`

`put(url: string, body: string, headers?: Map<string, string>): Response || Error`.

### `http.patch(url, body, headers?)`

`patch(url: string, body: string, headers?: Map<string, string>): Response || Error`.

### `http.delete(url, headers?)`

`delete(url: string, headers?: Map<string, string>): Response || Error`.

### `http.Connections`

A new connection costs several ways to the server and back before the first byte of an answer. A program that asks the same servers again and again
keeps them open: make one `new http.Connections()`, give it to each request, and close it at the end.

```av
import * as http from internal.http

const open = new http.Connections()
for (const name of ["a", "b", "c"]) {
    switch (http.send(`https://example.com/${name}`, { connections: open })) {
        case r: http.Response: print(r.status); break
        case e: Error: print(e.message)
    }
}
open.close()
```

- It keeps HTTP/1.1 connections that the server leaves open, and HTTP/2 ones; at most 6 to one place and 48 in all, each for 20 seconds without use.
- A request that only asks (`GET`, `HEAD`) is asked once more on a new connection when the server had closed the kept one; others never go out twice.
- `open.size` says how many are open. It belongs to one task.

### `http.begin(url, options)`

Sends a `GET` or `HEAD` and does not wait. A later `http.send` with the same address, headers and `partition` takes the answer, which may be there
already. It needs `connections` in the options. With HTTP/2 all of them go out at once; with HTTP/1.1 each connection takes one, the others wait in
line, and when many wait, more connections are made. An error is told by the later `send`, and an answer nobody asks for is dropped with the connection.

```av
for (const url of urls) { http.begin(url, { connections: open }) }
const answers = urls.map((url) => http.send(url, { connections: open }))
```

### `http.revalidate(cache, timeout?)`

`revalidate(cache: httpCache.Cache, timeout: integer = 60000): integer`: sends the revalidations the cache owes
for answers it gave stale under `stale-while-revalidate` (RFC 5861; the list is
[`cache.takeDue()`](internal-httpCache.md#stale-while-revalidate)). Each goes as a `GET` with its request's
headers (without `Cache-Control` and `Pragma`) and `Cache-Control: max-age=0`, with the `cache` option set, so the
cache asks with `If-None-Match` / `If-Modified-Since` and keeps what comes back. Gives how many were sent. A
program calls it when it has time, for instance after the page it was loading is shown; one that fails is left for
the next stale use. `timeout` is the one of `send`.

### `http.serve(listener, handler, count?)`

`serve(listener: integer, handler: (string, string, string) => string, count?: integer)`: a small
web server. It answers the requests that arrive at a listener from
[`net.listen`](internal-net.md#netlistenhost-port), one after the other: for each it calls
`handler(method, path, body)` and sends what the handler gives back as the answer's body (status
200, `text/plain; charset=utf-8`). A handler that needs another status or its own headers gives
back a whole answer, starting with `HTTP/1.1`. With `count`, `serve` returns after that many
requests; without, it never returns (see the example at the top).

The request's headers are read but not handed to the handler (only `Content-Length` is used);
each connection answers one request and is closed. A HEAD request gets the head without the
body. The handler's own answer must have CR LF line breaks only and end its head with an empty
line, else it is a 500. The path reaches the handler as sent (query, `%2e%2e`): keeping it
inside a folder is the handler's job.

A request is read within limits, and a request that breaks one gets an answer and its connection
closed; the server goes on with the next:

| Request | Answer |
|---|---|
| not read within 15 seconds (a client that is silent or slow) | 408 |
| a line or the header block over 64 KiB, more than 200 headers | 431 |
| `Content-Length` over 64 MiB | 413 |
| request line not `METHOD target HTTP/1.1` (or 1.0), bad header, bare LF, `Content-Length` that is not one number or repeated differently, body that ends early | 400 (505 for another HTTP version) |
| `Transfer-Encoding` (chunked bodies are not read) | 501 |
| the handler throws | 500 |

An Error on one connection (the handler's, or a client that went away) never stops `serve`;
the answer is a 500 only when nothing was sent yet. `Expect: 100-continue` is answered with
`100 Continue`. It is meant for tools, tests and small
services (one connection at a time: a slow client holds the others up for at most 15 seconds, and one
that does not read its answer for 15 more); [internal.webserver](internal-webserver.md) has routes, headers, keep-alive and
HTTPS.

## Targets

- The interpreter, native code, the x86 target (32 and 64 bits) and arm64: everything above,
  over the sockets of [internal.net](internal-net.md).
- JS and wasm (under Node.js): a program there has no sockets, so `send` asks the host's own
  `fetch` and waits for it; the answers are the same. A root for `https://` that the system does
  not trust is given to Node with `NODE_EXTRA_CA_CERTS`. `serve` is error E0943. In a web page
  the module is error E0640: a page asks with [`fetch`](web.md#fetch).
- A stand-alone WebAssembly program (`--os wasi`) and firmware have no network: `send` gives an
  `Error`, and `serve` does not compile there.

## Limits

One request per connection (no keep-alive; for several requests on one HTTP/2 connection use
[internal.http2](internal-http2.md)), text bodies (a body that is not UTF-8
is read as text anyway), and no streaming: the whole answer is read before `send` returns
(stream with [internal.net](internal-net.md) or [`tls.connect`](internal-tls.md)). The time
limit covers the waits for the answer, not the connection itself (a host that does not answer at
all takes as long as the system allows) nor the writes.

An answer is read within limits, and one that breaks them is an `Error`: a line or the head over
64 KiB, more than 200 headers or trailer lines, a body over 64 MiB, a `Content-Length` that is
not one number (equal values repeated are fine), a malformed header line, a chunk size that is
not 1 to 8 hex digits, a chunk without its line break, an answer that is not `HTTP/1.x`. An
address with a user name or password, an unbracketed IPv6 address, or a host with characters
other than letters, digits and `-._~` is an `Error` too. Without a length or chunks, the body
is what comes up to the end of the connection (a cut connection is then not noticed on plain
`http://`). A program that makes requests compiles the TLS code of
[internal.tls](internal-tls.md) too, so its first build takes longer.

## Projects written for language 0.6

A project whose `language` is `0.6` or older reads `from internal.http` as it was, in a file
that uses only what the module had then (`get`, `post`, `serve`): `get(url)`
and `post(url, body, contentType?)` give the body as text and throw when no answer came or the
status is 400 or more; `serve` is the same. `internal.httpClient` (the module of these requests
before 0.7) is this module under its old name: read silently below 0.7, error E0138 from 0.7 on.
`av fix` renames `internal.httpClient`, and lists each `from internal.http` to look at
by hand, since `get` and `post` give a `Response || Error` from 0.7 on. A file that names a member
the 0.6 module did not have (`http.Response`, `http.send`, ...) reads today's module at once, so
code rewritten with `switch (http.get(url)) { case r: http.Response: ... }` works before the
project is at 0.7.

See also: [internal.net](internal-net.md), [internal.tls](internal-tls.md),
[internal.webserver](internal-webserver.md), [internal.json](internal-json.md).
