# internal.httpCache

> **In short.** A private HTTP cache after RFC 9111, in memory with a size cap, in pure Aevium with no
> input or output of its own: it decides what to store, whether a stored answer is fresh, which
> conditional headers to send, and what a `304` changes.

```aevium
import * as hc from internal.httpCache

const cache = new hc.Cache()
const url = "http://example.com/a"
const none: Map<string, string> = new Map()
print(cache.prepare("GET", url, none).action)

// The answer the server gave
const headers: Map<string, string> = new Map()
headers.set("cache-control", "max-age=60")
cache.handle("GET", url, none, hc.Stored { status: 200, reason: "OK", headers: headers, body: "hello", data: [] })

const d = cache.prepare("GET", url, none)
print(d.action, d.response!.body, cache.size)
```

```text
miss
use hello 1
```

`action` says what to do: `"use"` gives `d.response`, `"miss"` means send the request, `"validate"` send it
with the headers of `d.conditional` added, `"unsatisfiable"` answer 504. Programs that use
[internal.http](internal-http.md) do not write this themselves: give the cache to a request as its `cache` option.

## `Cache(maxBytes?)`

- `prepare(method, url, requestHeaders, now?)`: a `Decision` with `action` (`use`, `validate`, `miss`, `unsatisfiable`), `response`
  (the answer to give, or the stale one on `validate`), `conditional` (`If-None-Match` from `ETag`, `If-Modified-Since` from
  `Last-Modified`; none when the request brings its own conditions), `age`, `stale`, `revalidate`. `GET` / `HEAD` are served, and a `GET` with one byte `Range`
  ([below](#byte-ranges)); request `no-cache`, `Pragma: no-cache`, `max-age`, `min-fresh`, `max-stale`, `only-if-cached` are honoured; a served answer has an
  `age` header. The key is the address without its fragment.
- `handle(method, url, requestHeaders, response, sentAt?, now?)`: gives the answer for the caller. Stores a storable `GET` answer
  (status codes, `no-store`, `private`, `Vary: *`, `Content-Range`, something to reuse); turns a `304` into the stored answer with the
  new headers (a different `ETag` drops the stored one and passes the `304` on); a successful unsafe request removes the entries
  for its URL and its same-host `Location` / `Content-Location`; an unstorable newer answer removes the old entry.
- `takeDue()`: the revalidations owed for answers served under `stale-while-revalidate`
  ([below](#stale-while-revalidate)).
- `staleOnError(method, url, requestHeaders, now?)`: `stale-if-error` (RFC 5861), an answer or `null`.
- `invalidate(url)`, `clear()`, `size`, `usedBytes`, `storable(...)`.
- Settings: `maxBytes` (32 MiB), `maxEntryBytes` (a quarter of it), `heuristicPercent` (10), `heuristicMaxMs` (one day), `shared` (false), `oneUser` (false).
- **Several users, one cache.** An answer is kept for the `Authorization` and `Cookie` of its request (as a digest) and
  given only to a request with the same ones, so a server that asks for its visitors through one cache does not give one
  visitor another's answer. `oneUser = true` turns that off for a program with one user (a browser's profile), where a
  cookie that changes would only cost answers. With `shared = true` the rules of RFC 9111 for shared caches decide.
- Freshness: `s-maxage` (shared only), `max-age`, `Expires` less `Date` (an invalid date is 0), then the heuristic from `Last-Modified`
  for the statuses 200, 203, 204, 300, 301, 308, 404, 405, 410, 414, 501; age = `Age`, apparent age from `Date`, response delay, time since.
- `Vary`: one entry per variant (request header values compared after trimming and collapsing spaces).

### `Stored`

An answer as the cache keeps and gives it: `status`, `reason`, `headers` (names in lower case), `body` (text)
and `data` (bytes).

### `httpCache.parseCacheControl(value)`

The directives of a `Cache-Control` value as a map: names in lower case, each with its argument (`""` when it
has none).

## Stale while revalidate

A stale answer whose `Cache-Control` has `stale-while-revalidate=N` (RFC 5861) is served at once while it is
no more than N seconds past its freshness: `prepare` gives `action` `use` with `stale` and `revalidate` both
true, and `conditional` holding the headers for the check. It does not apply when the answer has
`must-revalidate`, when the request forces a check (`no-cache`, `max-age`, ...) or has `min-fresh`.

The revalidation itself is listed, once per address, with the request's headers (without `Range` and
`If-Range`). `takeDue()` gives the list as `Due` objects (`url`, `headers`) and empties it. Send each as a
`GET` with those headers and `Cache-Control: max-age=0`, and give the answer to `handle`, or call
[`http.revalidate(cache)`](internal-http.md#httprevalidatecache-timeout), which does that. The cache does no
input or output of its own, so nothing is sent until the program asks.

## Byte ranges

- **From a stored answer.** A `GET` with one `Range: bytes=...` (`first-last`, `first-`, or `-n` for the last n
  bytes) is answered from a stored whole `200` answer as a `206` with `Content-Range` and the right
  `Content-Length`; a range past the end of the answer is cut to it, and one that starts past the end is not
  answered from the cache. Several ranges, other units and a `HEAD` with `Range` are not served from the cache.
  An `If-Range` that does not name the stored answer (its strong `ETag`, or its `Last-Modified` as written) asks
  for all of it.
- **206 answers kept.** A `206` for a `GET` is kept when it has one `Content-Range` with a total length and a strong
  `ETag` (not `W/`), would be storable as a whole answer, and the total fits the entry limit. Parts with the same
  `ETag` and total are joined (the newest headers win; ranges that touch are merged); once every byte has come
  the entry becomes the whole answer. A request is answered from such an entry only when it asks for a range
  that is held; asking for all of it is a miss until the whole answer is there. Anything else about a `206` is
  not kept.

## What it does not do yet

No byte ranges of other units or several ranges at once, qualified `no-cache="field"` / `private="field"` count as the whole
directive, no disk storage, no `Cache-Control: immutable` or `Clear-Site-Data`.
