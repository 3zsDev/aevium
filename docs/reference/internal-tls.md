# internal.tls

> **In short.** TLS 1.3 (RFC 8446), written in Aevium on [internal.crypto](internal-crypto.md)
> and [internal.x509](internal-x509.md): `tls.connect(host, port)` opens an encrypted connection
> to a server and checks its certificate; `tls.accept(socket, chain, key)` is the server's side.
> Both give a `Connection` that reads and writes like an [internal.net](internal-net.md) socket.
> A client also speaks TLS 1.2 (RFC 5246) to a server that has no TLS 1.3, and a server with
> `acceptTls12` answers TLS 1.2 clients, in its strong form only ([TLS 1.2](#tls-12-client-side),
> [server side](#tls-12-server-side)).
> A client also checks whether the server's certificates were revoked (stapled OCSP, OCSP over
> HTTP, CRLs: [certificate status](#certificate-status)).
> On top: `https://` requests (`tls.get`, `tls.post`, `tls.request`), HTTPS for
> [internal.webserver](internal-webserver.md) (`listenTls`), and `wss://` for
> [internal.websocket](internal-websocket.md). Works where internal.net works: the interpreter,
> native code and x86.

> **Read this first.** Like internal.crypto, this module was written from the specifications
> and checked against published test vectors (RFC 8448, byte for byte) and against other TLS
> implementations (Node's, OpenSSL 3.5, Windows' SChannel), but it has **not been reviewed by
> cryptographers**, and it makes **no promise of constant time** (see [internal.crypto](internal-crypto.md)): the interpreter, the garbage collector and
> the JS engine all take longer on some values than on others. **A TLS implementation that no
> one has reviewed should not protect passwords, payments or other secrets yet**: use it to
> talk to existing services, for tools, tests and learning.

**On this page**: [connecting](#connecting-as-a-client) · [the connection](#the-connection) ·
[certificate status](#certificate-status) · [options](#options) · [TLS 1.2](#tls-12-client-side) · [TLS 1.2 server](#tls-12-server-side) · [trusted roots](#trusted-roots) · [serving](#serving) ·
[HTTPS requests](#https-requests) · [what is checked](#what-is-checked) ·
[errors](#errors) · [the parts](#the-parts) · [limits](#limits) · [speed](#speed)

```aevium target=native
import * as tls from internal.tls
import * as net from internal.net
import * as crypto from internal.crypto
import * as x509 from internal.x509
import * as asn1 from internal.asn1
import * as bi from internal.bigint

// a certificate for app.test that signs itself (a real server gets one from a CA)
const key = crypto.ecGenerate("P-256")
const der = x509.createCertificate(x509.CertificateSpec { serial: bi.big(1), subject: "CN=app.test", issuer: "CN=app.test", notBefore: 0, notAfter: 4102444800000, publicKey: key.pub.toSpkiDer(), isCa: true, dnsNames: ["app.test"] }, "ecdsa-with-SHA256", (tbs: u8[]) => crypto.ecdsaSign(key, tbs))
const cert = x509.parse(der) else panic("cert")
const chain = asn1.pemEncode("CERTIFICATE", der)
const keyPem = key.toPem()
const listener = net.listen("127.0.0.1", 0)
const port = net.localPort(listener)
const server = spawn {
    const c = tls.accept(net.accept(listener), chain, keyPem)
    const line = c.readLine() ?? ""
    c.write(`you said: ${line}\n`)
    c.close()
    c.cipherSuite
}
const c = tls.connect("127.0.0.1", port, tls.Options { roots: [cert], serverName: "app.test" })
c.write("hello\n")
print(c.readLine(), "|", c.group, c.signatureScheme)
c.close()
print(server.wait())
```

```text
you said: hello | X25519MLKEM768 ecdsa_secp256r1_sha256
TLS_AES_128_GCM_SHA256
```

## Connecting as a client

### `tls.connect(host, port, options?)`

`connect(host: string, port: integer, options: Options || null = null): Connection`: connects to
`host` and `port` with [internal.net](internal-net.md), runs the handshake, and gives the
connection. The server's certificate chain must lead to a trusted root (see
[trusted roots](#trusted-roots)) and be for the host name (or `options.serverName`). A failed
handshake sends the alert that says why, closes the socket and throws a `TlsError`.

```text
import * as tls from internal.tls
const c = tls.connect("example.com", 443, tls.Options { alpn: ["http/1.1"] })
c.write("GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
print(c.readLine())                          // HTTP/1.1 200 OK
c.close()
```

(It needs the internet.)

### `tls.clientOn(socket, host, options?)`

`clientOn(socket: integer, host: string, options: Options || null = null): Connection`: the
same handshake on a socket that is already connected (after a STARTTLS command, or through a
proxy's tunnel).

## The connection

A `Connection` has the methods of an internal.net socket, and fits the `Stream` interface of
[internal.websocket](internal-websocket.md) (`streamReadBytes`, ... call the methods below):

- `read(max?)`: waits for data and gives up to `max` bytes (default 65536) as text; `""` when
  the other side has closed the connection with close_notify. `readBytes(max?)` gives bytes
  (`[]` at the end), `readLine(max?)` a line without its `\n` or `\r\n` (`null` at the end; a line
  longer than `max` bytes, default 1 MiB, is an error).
- `readBytesWithin(max, ms)`: like `readBytes`, but `null` when no whole record has arrived within
  `ms` milliseconds (0: only what is there). The part of a record that did arrive is kept, so
  the connection stays usable and a later call goes on; `net.waitAny([c.socket], ms)` waits
  for more at no cost in between (what `internal.webserver` does with a silent connection;
  a `Connection` is a plain object, so it can be sent to another task).
- `write(text)`, `writeBytes(data)`: send, in records of at most 16 KiB. One key seals at most
  `keyRecords` records (2^24, below what RFC 8446 5.5 allows AES-GCM): then TLS 1.3 takes a new key by
  itself (KeyUpdate), and a TLS 1.2 connection, which cannot, ends with an error.
- `close()`: sends close_notify and closes the socket. (When the other side's own close_notify
  or data is still unread, Windows answers it with a reset, which the other side may report as
  an error: read to the end (`""`) first for a quiet close.)
- `isClosed()`, `updateKeys(requestPeer?)` (a KeyUpdate: new keys for what this side sends,
  and with `requestPeer` (the default) for the other side's too),
  `exportKeyingMaterial(label, context, length)` (RFC 8446, 7.5).

And what the handshake agreed: `cipherSuite` (`"TLS_AES_128_GCM_SHA256"`, ...), `group`
(`"X25519MLKEM768"`, `"x25519"`, `"P-256"`, `"P-384"`, `"SecP256r1MLKEM768"`,
`"SecP384r1MLKEM1024"`), `signatureScheme` (of the other side's CertificateVerify:
`"ecdsa_secp256r1_sha256"`, `"rsa_pss_rsae_sha256"`, `"ed25519"`, `"mldsa65"`, ...; in TLS 1.2 the signature
of its ServerKeyExchange), `alpn` (`""` when none),
`version` (`"TLSv1.3"`, or `"TLSv1.2"`), `retried` (whether a HelloRetryRequest was needed), `serverName`,
`peerCertificates` (as sent, the leaf first) and `verifiedChain` (from the leaf to the trusted
root; empty when not checked), `ocspStatus` and `statusReport` (what was found out about the
certificates' status: [below](#certificate-status)). `socket` is the internal.net socket underneath.

A connection ended without close_notify makes `read` throw (`the connection ended without
close_notify`): someone in the middle may have cut it short. The connection has then failed:
a later read throws too (`the connection has failed`), it never looks like a normal end. A KeyUpdate from the other side
and a NewSessionTicket are handled by `read` on its own (the ticket is kept when the options
have a `tickets` cache, see "Resuming a session").

## Resuming a session

```av
import * as tls from internal.tls
import * as x509 from internal.x509

const keys = tls.ticketKeys()                    // server: once; tls.ticketKeys(key32) to share one
const srv = tls.Options { ticketKeys: keys }     // a ticket after each handshake, tickets accepted

function twice(ca: x509.Certificate) {
    const cache = tls.ticketCache()              // client: once per set of trusted roots
    const o = tls.Options { roots: [ca], tickets: cache }
    const a = tls.connect("app.test", 443, o)    // full handshake; the ticket comes with the first read
    const b = tls.connect("app.test", 443, o)    // b.resumed: no certificate was sent
}
```

TLS 1.3 tickets (RFC 8446 2.2, 4.6.1), PSK with (EC)DHE only (`psk_dhe_ke`): a resumed handshake
still makes a new key exchange, so it keeps forward secrecy. The server keeps no store: a ticket
is the PSK, the cipher suite, the SNI and its times sealed with AES-256-GCM under the server's
ticket key. `keys.rotate()` seals with a new key and still opens tickets of the one before;
`keys.replace()` forgets every old key. `keys.lifetime` is in seconds (default 7200, at most 7 days).
The server takes a ticket only for the same cipher suite and SNI, within its lifetime (and 7 days
of the full handshake it came from), with the client's age of the ticket within 10 s of its own,
and only with a right binder: a ticket that opens with a wrong binder fails the handshake
(`decrypt_error`); any other ticket gives a full handshake. A server that asks for a client
certificate gives and takes no tickets. The server's clock is `timeMs` (0: now).

A client takes a ticket out of its cache when it offers it (each ticket is used once, RFC 8446
C.4), and falls back to a full handshake when the server does not take it. A resumed client
connection has `resumed` true and the `peerCertificates` and `verifiedChain` of the connection
that got the ticket. A ticket got with `verify: false` is offered only by connections with
`verify: false`, and one that was checked only by connections that trust the same `roots`. The cache keeps at most 4 tickets per server name and 64 in all
(`tls.ticketCache(max, perServer)`). No 0-RTT early data (see Limits).

### `tls.ticketKeys(key?)`

`ticketKeys(key: u8[] = []): TicketKeys`: the keys that seal a server's tickets (`key`: 32 bytes,
random when empty). A `TicketKeys` has `lifetime` (seconds), `rotate(key?)` and `replace(key?)`.

### `tls.ticketCache(max?, perServer?)`

`ticketCache(max: integer = 64, perServer: integer = 4): TicketCache`: a client's tickets. A
`TicketCache` has `count(serverName)`, `forServer(serverName)` (the `Ticket`s, oldest first),
`take(serverName, nowMs, verify, suites, trust?)` (takes one out) and `add(ticket)`. A `Ticket` holds the
server name, suite code, the opaque ticket, its PSK, age_add, lifetime, the time it came, whether
the certificate was checked and against which roots (`trust`), and the certificates of that connection.

## Certificate status

```av
import * as tls from internal.tls
import * as fs from internal.fs

const c = tls.connect("app.test", 443)                                     // "check" (default)
const d = tls.connect("app.test", 443, tls.Options { ocsp: "hard" })       // d.statusReport says how each was checked
const srv = tls.Options { ocspResponse: fs.readBytes("leaf-ocsp.der") }    // the application refreshes it
```

A client checks whether the certificates of the server's chain were revoked. `Options.ocsp`
picks how:

| `ocsp` | |
|---|---|
| `"soft"` | asks for stapled OCSP responses (status_request, RFC 6066, RFC 8446 4.4.2.1). For a certificate below the root without a stapled response, it asks the certificate's OCSP responder over HTTP, and if that gives nothing, fetches its CRL (and delta CRL). A certificate found revoked fails the handshake (certificate_revoked). When no status can be had (no address, server down, time out, "unknown", an answer that does not hold) the connection goes on, as browsers do; `statusReport` says why. |
| `"hard"` | the same, but every certificate below the root must be found "good", else the handshake fails (bad_certificate_status_response). No ticket is offered, because a resumed handshake carries no certificate. |
| `"check"` (default) | only stapled responses, checked when they come; nothing is fetched. Fetching would tell the certificate's CA which hosts the program visits and can slow a handshake by seconds, and most clients and browsers do not fetch either; a program that wants the check online picks `"soft"` or `"hard"`. |
| `"require"` | a stapled response saying "good" must come for the leaf; nothing is fetched. No ticket is offered. |
| `"off"` | nothing asked, nothing checked (a must-staple certificate cannot be enforced). |

Any other value throws. In every mode but "off":

- a stapled response is checked with `x509.checkOcsp` against the issuer of the checked chain
  (signature by the issuer or a delegated responder with OCSPSigning, the CertID,
  thisUpdate/nextUpdate with 5 minutes of skew, the status). One that does not hold, or does
  not say "good", fails the handshake ("revoked": certificate_revoked; the rest:
  bad_certificate_status_response);
- a certificate with the TLS Feature `status_request` (RFC 7633, "must-staple") fails the
  handshake when the server staples nothing for it;
- in TLS 1.3 the server may also staple responses on the intermediates (a response on any
  certificate entry); each is checked against the next certificate's key. TLS 1.2 servers'
  CertificateStatus message (the leaf only) is read the same way;
- when there is no checked issuer (`verify` off, or a leaf that is a root), nothing can be checked:
  that fails under "hard", under "require" with a stapled response, and for a must-staple leaf;
- the statuses are looked at after the server's CertificateVerify, so nothing is fetched for a
  server that does not hold the key;
- a resumed session (a ticket) is not checked again.

What a connection learned: `ocspStatus` is "good" when the leaf's stapled response was
checked, "" otherwise. `statusReport` has one line per certificate of the verified chain
that was looked at (`ocsp` "soft" or "hard"): its subject, then `good (stapled OCSP)`,
`good (OCSP)`, `good (CRL)`, `good (CRL + delta)` or `unknown (why)`; a status taken from the
cache has `, kept` added. It is empty when nothing was checked.

**Fetching.** Only `http://` addresses are used (a status fetched over TLS would need a status
itself). A certificate's OCSP responder is the first `http://` address of its authority
information access: the request is a POST with a random 16-byte nonce, the answer at most 1 MiB;
a response with another nonce is refused, one without a nonce is accepted. The CRL is the one of
the certificate's first complete, direct `http://` distribution point (at most 16 MiB; its signature is checked before its entries are read), with the
delta CRL of its freshest-CRL point when there is one and it holds. A CRL is used as
`x509.checkCrl` allows (see [internal.x509](internal-x509.md#crls)). An answer that does not hold
counts as none, and is never kept. `statusTimeout` (default 5000) bounds all the fetches of one
handshake together, and the handshake's own deadline bounds them too. Only a fetch that could not
connect or did not answer in time marks an address as down.

### `tls.statusCache(max?)`

`statusCache(max: integer = 1024): StatusCache`: a cache for `Options.statusCache`. It keeps
checked statuses ("good" or "revoked", by issuer key and serial) until their nextUpdate, and
CRLs that held (at most 16) until theirs; the oldest go first when it is full. An address that
could not be reached is left alone for 5 minutes (except under "hard"), so a responder that is
down does not slow every handshake. With `statusCache: null` the main task uses one of its own;
other tasks keep none. A `StatusCache` has `clear()`, `max` and `fetches` (how many OCSP requests
and CRL downloads were made, for tests and measuring).

### `tls.fetchOcsp(cert, issuer, timeoutMs?)`

`fetchOcsp(cert: x509.Certificate, issuer: x509.Certificate, timeoutMs: integer = 5000): u8[] ||
Error`: for a server. Asks the first `http://` OCSP responder of `cert` and gives the DER response
(checked against `issuer`, with the nonce, saying "good") to give as `ocspResponse`. An Error when
there is no such address or no such response within `timeoutMs`. The application calls it again
before the response's nextUpdate (`x509.ocspTimes` reads the times).

### On the server

A server with `ocspResponse` (DER) staples it when the client asks; `chainOcsp` has responses
about the intermediates, in the chain's order (`chainOcsp[0]` is about the certificate after the
leaf; TLS 1.3 only). Only a **fresh** response about that certificate is stapled (the serial
matches and thisUpdate <= now <= nextUpdate; who signed it is not checked), as a stale or wrong
one would make clients fail; else nothing is stapled for it. Nothing is stapled on a resumed
handshake. The library does not refresh the responses by itself.

## Options

`Options` (a `class` type: every field has a default, so `tls.Options {}` is the default):

| Field | Default | |
|---|---|---|
| `roots` | `null` | the certificates trusted as roots; `null`: `defaultRoots()` |
| `verify` | `true` | whether the server's chain and host name are checked |
| `serverName` | `""` | the name sent as SNI and checked against the certificate (`""`: the host given to `connect`; no SNI for an IP address) |
| `alpn` | `[]` | application protocols, in order of preference (`["h2", "http/1.1"]`); `tls.server` sets `["h2", "http/1.1"]` when empty |
| `cipherSuites` | AES-128-GCM, ChaCha20-Poly1305, AES-256-GCM | `CIPHER_SUITES` names, in order of preference (a client offers, after them, the TLS 1.2 suites with the same AEADs) |
| `groups` | `["X25519MLKEM768", "x25519", "P-256", "P-384"]` | key exchange groups (`GROUPS`), in order of preference; also `"SecP256r1MLKEM768"`, `"SecP384r1MLKEM1024"` ([post-quantum](#post-quantum-key-exchange-and-signatures)) |
| `tls12` | `true` | (client) whether TLS 1.2 is spoken to a server without TLS 1.3; `false`: TLS 1.3 only ([below](#tls-12-client-side)) |
| `timeMs` | `0` | when the certificates must be valid (ms since 1970; 0: now) |
| `certificate` | `null` | a client's own `Credentials`, shown when the server asks for one |
| `requestClientCertificate`, `requireClientCertificate` | `false` | (server) ask for a client certificate, or refuse a client without one |
| `clientRoots` | `[]` | (server) the roots a client's certificate must lead to |
| `ocsp` | `"check"` | (client) how revocation is checked: `"soft"`, `"hard"`, `"check"`, `"require"`, `"off"` ([certificate status](#certificate-status)) |
| `statusTimeout` | `5000` | (client, "soft" and "hard") the most milliseconds all the status fetches of one handshake may take together |
| `statusCache` | `null` | (client) a `tls.statusCache()` for fetched statuses and CRLs; `null`: the main task's own |
| `ocspResponse` | `[]` | (server) a DER OCSP response about the leaf to staple |
| `chainOcsp` | `[]` | (server, TLS 1.3) OCSP responses about the intermediates, in chain order |
| `readTimeout` | `0` | the most milliseconds one wait for data may take, in the handshake and after it (the connection's `readTimeout`, which may be changed); longer throws a `TlsError` (`no data within N ms`). 0: no limit |
| `writeTimeout` | `60000` | the most milliseconds the other side may take (almost) nothing of what is sent (the connection's `writeTimeout`, which may be changed); then the write throws a `TlsError` and the connection has failed. 0: no limit |
| `connectTimeout` | `30000` | (client: `connect`, `exchange`) the most milliseconds the TCP connection itself may take, all addresses of the name together (`net.connectWithin`); longer throws a `TlsError` (`no connection to host:port within N ms`). 0: no limit (the system's own) |

> **`verify: false` turns the protection off.** The connection is still encrypted, and the
> server must still prove it holds the key of the certificate it sent, but *any* certificate is
> accepted: anyone between you and the server can show their own and read and change
> everything. Use it only for tests against a server of your own. To trust a server with a
> certificate of its own, give that certificate (or its CA) as `roots` instead.

The client sends a key share for the first group only (and an X25519 one beside an
X25519MLKEM768 share: see below); a server that wants another group asks for it with a
HelloRetryRequest (one more round trip, `retried` is then true).

## Post-quantum key exchange and signatures

Key exchange: the hybrid groups of draft-ietf-tls-ecdhe-mlkem join ML-KEM
([internal.crypto](internal-crypto.md#post-quantum-ml-kem-and-ml-dsa)) to an elliptic curve, so
a connection stays secret while either holds (against someone who records it today and has a
quantum computer later):

| group | code | client share | server share | secret |
|---|---|---|---|---|
| `"X25519MLKEM768"` (default, first) | 0x11EC | ML-KEM-768 encapsulation key (1184) + X25519 (32) | ciphertext (1088) + X25519 (32) | ML-KEM's 32 + X25519's 32 |
| `"SecP256r1MLKEM768"` | 0x11EB | P-256 point (65) + encapsulation key (1184) | point (65) + ciphertext (1088) | P-256's 32 + ML-KEM's 32 |
| `"SecP384r1MLKEM1024"` | 0x11ED | P-384 point (97) + ML-KEM-1024 key (1568) | point (97) + ciphertext (1568) | P-384's 48 + ML-KEM's 32 |

- **The client's first ClientHello** offers `groups` in order (X25519MLKEM768, x25519, P-256, P-384
  by default) with two key shares: X25519MLKEM768 and X25519 (separate keys), as Chrome, Firefox
  and OpenSSL 3.5 do, so a server without the hybrid group answers at once. With another first
  group, only that one gets a share.
- **The server** looks at the hybrid groups of its `groups` first: when the client lists one of
  them, a share for one is taken, else it asks for the first of them with a HelloRetryRequest
  (OpenSSL 3.5's default does the same), so a client that sent an X25519 share alone does not
  get a connection a quantum computer could open later. Only when the client lists none are the
  others looked at (a share, else a HelloRetryRequest).
- **TLS 1.3 only**: a TLS 1.2 client lists them but never takes them (a ServerKeyExchange naming one
  is refused, `illegal_parameter`); a TLS 1.2 server never chooses them.
- **Refused** (alert `illegal_parameter`): a share of the wrong length either way, an encapsulation
  key with a number not below q (the FIPS 203 7.2 check), an X25519 part that gives an all-zero
  secret, a curve point that is not on the curve, two shares for one group, a server share for a
  group without a share of ours. A changed ciphertext is no error in ML-KEM (it gives another
  key): the handshake then fails at the first record (`bad_record_mac`).
- Cost: about 2 ms more per handshake as native code (an ML-KEM keygen and decapsulation on the
  client, an encapsulation on the server) and about 1.2 KB more each way. A whole handshake between
  two tasks of one program, P-256 certificate, on a Linux server (medians of 7): 45 ms
  instead of 43 ms as x86-64 code, 32 ms instead of 30 ms through C; on the interpreter 18 s instead
  of 16 s.

Signatures: ML-DSA certificates (FIPS 204; [internal.x509](internal-x509.md) reads, checks and makes
them) sign the TLS 1.3 CertificateVerify with `mldsa44` (0x0904), `mldsa65` (0x0905) or `mldsa87`
(0x0906) of draft-ietf-tls-mldsa: pure ML-DSA, empty context, over the usual TLS 1.3 content.
Both sides offer the three; a server or client whose `credentials` hold an ML-DSA key
(`PRIVATE KEY` in any of the three PKCS #8 forms, as OpenSSL writes them) signs with its set.
TLS 1.2 has none of them: our TLS 1.2 server refuses a client without TLS 1.3 when its key is
ML-DSA (`handshake_failure`), the TLS 1.2 client never signs with one and refuses a
ServerKeyExchange signed with one.

Tested by `tls_hybrid.av` (our client and server through a proxy that changes the hellos: every
refusal above) and against OpenSSL 3.5 both ways (`s_server`/`s_client -groups` with each hybrid
group, HelloRetryRequests to X25519MLKEM768 both ways, session resumption with them; an
OpenSSL-made ML-DSA-44 certificate on both sides).

## TLS 1.2 (client side)

Every client (`connect`, `clientOn`, `request`, [internal.http](internal-http.md), `av install`)
offers TLS 1.3 and TLS 1.2 in one ClientHello; a server that speaks TLS 1.3 gets TLS 1.3 as
before, a server that has only TLS 1.2 gets TLS 1.2, with nothing to turn on. Only the strong
form of TLS 1.2 is spoken. To refuse TLS 1.2, set `tls12: false` in the `Options`: the hello then
offers TLS 1.3 only, and a server that answers with an older version fails the handshake with
alert 70 (protocol_version) and ``tls: the server does not speak TLS 1.3, and `tls12` is false
(TLS 1.3 only): refused before any data was sent``; nothing but the hello has been sent by then.

```text
import * as tls from internal.tls
const c = tls.connect("example.com", 443, tls.Options { tls12: false })   // TLS 1.3 or an error
```

- **Cipher suites**: for each TLS 1.3 suite of `cipherSuites`, its two ECDHE ones with the same
  AEAD: `TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256`, `TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256`,
  `..._CHACHA20_POLY1305_SHA256` (ECDSA and RSA), `..._AES_256_GCM_SHA384` (ECDSA and RSA).
  No CBC, no RSA key exchange, no static Diffie-Hellman, no compression. Key exchange on the
  `groups` (X25519, P-256, P-384; never the hybrid groups, which are TLS 1.3 only).
- **Required of the server**: the extended master secret (RFC 7627) and secure renegotiation
  (RFC 5746); a server without either is refused (`handshake_failure`).
- **Refused**: a ServerHello whose random ends in RFC 8446's downgrade sentinel (a TLS 1.3 server
  that someone in the middle pushed down to 1.2: `illegal_parameter`), TLS 1.2 after a
  HelloRetryRequest, TLS 1.1 and older (`protocol_version`), a resumed session, an extension
  that was not offered, a ChangeCipherSpec out of its place or a Finished before it, and a
  renegotiation (a HelloRequest after the handshake: `unexpected_message`). No session
  resumption, no session tickets.
- **The same checks as TLS 1.3**: the certificate chain and host name (`x509.verifyChain`), the
  key share (X25519 not all-zero, P-256/P-384 a point of the curve), and the server's signature
  over the key exchange (with `verify: false` too), by the same code. The signature schemes are
  those of TLS 1.3 (ECDSA, RSA-PSS, Ed25519), plus RSA PKCS #1 v1.5 with SHA-256/384/512, which
  TLS 1.2 servers use; the scheme must fit the suite (ECDSA or RSA). In TLS 1.2 an ECDSA scheme
  names only its hash (RFC 8422): a P-384 key may sign with `ecdsa_secp256r1_sha256` (OpenSSL
  does), which TLS 1.3 refuses. The key's curve must be one of `groups` (a P-521 certificate is
  refused with the default groups). A certificate whose key usage leaves out digitalSignature
  may not sign (in TLS 1.3 too).
- **Both Finished messages** (12 bytes, compared with `crypto.equal`), every record's AEAD tag and
  length, every handshake length; a failure sends its alert and closes: no second try without TLS.
- A client certificate (`certificate`) is shown when the server asks for one. Unlike TLS 1.3,
  TLS 1.2 sends it **unencrypted** (before ChangeCipherSpec): anyone on the way sees who the
  client is (not its key). It is sent only after the server's chain and signature were checked.
- A HelloRequest during the handshake is ignored (RFC 5246, 7.4.1.1); after it, refused.
  `updateKeys` throws on a TLS 1.2 connection; `exportKeyingMaterial` follows RFC 5705 (an
  empty context is no context, as OpenSSL's `-keymatexport` and DTLS-SRTP use it; the labels of
  TLS 1.2's own key schedule are refused). Checked against `openssl s_client -keymatexport` in
  TLS 1.3 and TLS 1.2.

Checked against OpenSSL 3.5's `s_server -tls1_2` (every suite above, RSA PKCS #1 v1.5 and PSS,
P-256 and P-384, ALPN, a client certificate, `-no_ems`, a CBC-only server, a renegotiation),
through `socat` in front of a git server (`av install`), and against scripted servers
(every refusal above, records sealed by hand, and key block, Finished and exporter bytes of one
handshake computed outside the library).

## Trusted roots

### `tls.defaultRoots()`

`defaultRoots(): x509.Certificate[] || Error`: the roots a connection trusts when its options
name none: those given to `useRoots` (in the main task), else the PEM bundle named by the
environment variable `SSL_CERT_FILE`, else, on Linux and macOS, the first of
`certstore.BUNDLE_FILES` that exists (the system's bundle, `/etc/ssl/certs/ca-certificates.crt` on
Debian), else, in native code, the system's own store (`certstore.systemRoots()`: on Windows, the
"ROOT" store, and no file: `/etc/ssl/cert.pem` there would be a file on the current drive, which
any user of the computer may be able to make). The main task reads them once. When there are none (a web build has no system store),
the handshake fails (`unknown_ca`): give `roots` in the options or call `useRoots`.

### `tls.defaultRefused()`

`defaultRefused(): string[]`: the certificates that a connection with the default roots takes at no place of a chain:
what Windows refuses (`certstore.refusedCertificates()`), nothing on other systems.

### `tls.useRoots(roots)`

`useRoots(roots: x509.Certificate[])`: the roots for every later connection of the main task
that names none, including the requests made for you (`tls.get`, an app's `fetch`). In native
code the default already is what the operating system trusts
([internal.certstore](internal-certstore.md)); `useRoots` replaces it. Other tasks cannot share these roots: give them `roots`
in their options. Called in another task, it throws.

## TLS 1.2 (server side)

```av
import * as tls from internal.tls

const srv = tls.Options { acceptTls12: true }      // TLS 1.3 when the client has it, else TLS 1.2
```

A server answers with TLS 1.3 whenever the client offers it. With `acceptTls12` (default false:
TLS 1.3 only, as before) a client without TLS 1.3 gets TLS 1.2 (RFC 5246), in the same strong
form the client speaks:

- **Suites**: ECDHE with AES-128-GCM, AES-256-GCM or ChaCha20-Poly1305 (RFC 5289, 7905), the
  same AEADs as the server's `cipherSuites`, in its order: ECDHE-ECDSA for P-256/P-384/Ed25519
  keys, ECDHE-RSA for RSA keys (signed with RSA-PSS; a client offering only PKCS #1 v1.5 is
  refused). No RSA key exchange, no CBC, no static DH.
- **Groups**: the server's `groups` order (x25519, P-256, P-384; the hybrid groups are TLS 1.3
  only) among the client's supported_groups. An ML-DSA certificate cannot sign in TLS 1.2: a
  client without TLS 1.3 is refused (`handshake_failure`). An ECDSA certificate must be on a curve the client lists (RFC 8422 5.1),
  else handshake_failure.
- **Required**: the extended master secret (RFC 7627), secure renegotiation (RFC 5746: an empty
  renegotiation_info or the SCSV), signature_algorithms (no SHA-1 defaults), null compression.
- **Also**: ALPN, SNI (as `serverName`), OCSP stapling (CertificateStatus, when the client asks and
  `ocspResponse` is set and fresh), the downgrade sentinel (`DOWNGRD` in the server random, RFC 8446
  4.1.3), `exportKeyingMaterial` (RFC 5705).
- **Refused**: renegotiation (a ClientHello after the handshake: unexpected_message), and
  `requireClientCertificate` over TLS 1.2. `requestClientCertificate` asks for nothing over TLS 1.2.
- **No session resumption in TLS 1.2**, on purpose: no session ids, no RFC 5077 tickets (the
  ServerHello's session id is empty). Tickets are TLS 1.3 only.

## Serving

### `tls.accept(socket, certificateChain, privateKey, options?)`

`accept(socket: integer, certificateChain: string, privateKey: string, options: Options |
null = null): Connection`: the server's handshake on a connection from `net.accept`.
`certificateChain` is PEM, the server's certificate first, then the intermediates;
`privateKey` is the PEM of its key: ECDSA (P-256, P-384, P-521), RSA (signing with RSA-PSS),
Ed25519 or ML-DSA-44/65/87 (TLS 1.3 only), as PKCS #8 (`PRIVATE KEY`), `EC PRIVATE KEY` or `RSA PRIVATE KEY`. The server picks the
cipher suite and group by its own order (`options`), the signature scheme its key can make, and
the first of its `alpn` names the client offered (none in common: `no_application_protocol`).
The client's SNI is in `serverName`.

### `tls.acceptWith(socket, credentials, options?)`

`acceptWith(socket: integer, credentials: Credentials, options: Options | null = null):
Connection`: the same with credentials read once.

### `tls.credentials(chainPem, keyPem)`

`credentials(chainPem: string, keyPem: string): Credentials || Error`: reads a chain and its
key, and checks that the key belongs to the first certificate. A `Credentials` has `chain`
(certificates) and `kind` (`"P-256"`, `"P-384"`, `"P-521"`, `"rsa"`, `"ed25519"`, `"ML-DSA-44"`,
`"ML-DSA-65"`, `"ML-DSA-87"`).

### `tls.server(certificateChain, privateKey, options?)`

`server(certificateChain: string, privateKey: string, options: Options | null = null):
ServerConfig`: credentials and options for a server that accepts many connections, as
[`webserver.listenTls`](internal-webserver.md#webserverlistentlshost-port-transport) takes
them (throws when they cannot be used). `ServerConfig` has `credentials`, `options` and
`openStream(socket, first, limitMs)`, which runs the handshake on one socket (`first`: bytes of the
client's hello that were read already; the whole handshake may take at most `limitMs`
(the web server passes 10 s, or 3 s while 16 or more handshakes run or wait; 0 or less: 10 s),
whatever `options.readTimeout` says).

`server` offers ALPN `h2` and `http/1.1` when the options name no protocols: an empty `alpn` is
set to `["h2", "http/1.1"]` (the web server speaks both); a list you give is kept as it is. (The
`options` object you pass is changed.)

```text
import * as tls from internal.tls
import * as webserver from internal.webserver
import * as fs from internal.fs
const router = new webserver.Router()
router.route("GET", "/", (req: webserver.Request) => webserver.text("hello over https"))
webserver.listenTls("", 8443, tls.server(fs.readFile("chain.pem"), fs.readFile("key.pem"))).run(router)
```

A `wss://` server: `websocket.acceptOver(tls.accept(socket, chain, key))`.

## HTTPS requests

### `tls.get(url, options?)`, `tls.post(url, body, contentType?, options?)`

`get(url: string, options: Options || null = null): string` and `post(url: string, body: string,
contentType: string = "application/json", options: Options | null = null): string`: the body of
the answer as text (`https://`; `http://` goes over a plain socket). An answer with a status of
400 or more throws. For requests in general (any method, the whole answer, redirects, a time
limit) use [internal.http](internal-http.md), which makes its `https://` connections with this
module; these take the TLS `Options` directly (`roots`, `serverName`, ...).

### `tls.request(method, url, body?, headers?, options?)`

`request(method: string, url: string, body: u8[] = [], headers: (string, string)[] = [], options:
Options | null = null): Answer`: one HTTP/1.1 request (`Connection: close`). An `Answer` has
`status`, `headers` (names in lowercase), `body` (bytes) and `text()`. The body is read by
`Content-Length`, in chunks, or to the end. A server that closes without close_notify is
accepted only after an answer whose `Content-Length` is all there or whose last chunk came (an
answer that runs to the end would be cut short unnoticed, so that one throws). ALPN offers
`http/1.1` unless the options say otherwise. A method, path or header with a line break or
another control character (or a space in the method or path) throws before anything is sent, and
so does an address with a user name or password.

### `tls.exchange(secure, host, port, data, options?)`

`exchange(secure: boolean, host: string, port: integer, data: u8[], options: Options | null =
null): u8[]`: sends `data` (over TLS when `secure`) and gives everything that came back until
the server closed the connection, at most 64 MiB (more throws: `the answer is larger than 64 MiB`).
An app's `fetch` uses it for `https://`.

### `tls.splitUrl(url)`

`splitUrl(url: string): (boolean, string, integer, string)`: `"https://a.test:8443/x?y"` is
`(true, "a.test", 8443, "/x?y")`; the port defaults to 443 or 80.

## What is checked

- **The server's certificate** (with `verify` on): `x509.verifyChain` from the leaf, through the
  intermediates it sent, to a trusted root: every signature (RSA PKCS #1 v1.5 and PSS, ECDSA,
  Ed25519; SHA-1 and MD5 refused), every validity period, CA flags, path lengths, key usage, the
  extended key usage `serverAuth`, unknown critical extensions refused, and the host name (or IP
  address) against the subject alternative names, wildcards for one label.
- **The status of the certificates** (client, `ocsp` not "off"): stapled OCSP responses, OCSP
  over HTTP and CRLs, and the must-staple extension, as [above](#certificate-status).
- **That the server holds the key** (always, also with `verify: false`): its CertificateVerify
  signature over the transcript, with a scheme the client offered (RSA PKCS #1 v1.5 is refused
  there, as RFC 8446 asks) that fits the key, by a certificate whose key usage (when it has one)
  allows digitalSignature; then its Finished.
- **The handshake**: every message in its order, the lengths of every field, the version (TLS
  1.3, or as a client TLS 1.2 as [above](#tls-12-client-side); a server refuses a client without
  TLS 1.3 with `protocol_version`), the echoed session id, a
  cipher suite and a group that were offered, extensions that were offered and belong where they
  are, one HelloRetryRequest at most, an X25519 share that does not give an all-zero secret, a
  P-256 or P-384 share that is a point of the curve, a hybrid share of the right length with a
  valid ML-KEM encapsulation key ([post-quantum](#post-quantum-key-exchange-and-signatures)), handshake messages that do not run across a
  change of keys.
- **Every record**: its AEAD tag (with the sequence number in the nonce), its length (2^14 bytes
  of plain text), its content type, the padding inside.
- **A client's certificate** (server, when asked for): its chain to `clientRoots` with
  `clientAuth`, and its CertificateVerify.

The tests are `tls_vectors.av` (RFC 8448's handshakes of sections 3, 5 and 7, replayed byte for
byte: the client's Finished, application data and close_notify records must be the RFC's; the
interpreter and native code), `tls_loopback.av` and `tls_https.av` (an Aevium server and client
on 127.0.0.1, native code), `tls12_refusals.av` (TLS 1.2: the PRF's published vectors, the
offer, every refused ServerHello, a scripted TLS 1.2 server) and `tls12_openssl.av` (the TLS 1.2
client against `openssl s_server`, where there is an `openssl` program) . It was also tried against
Node's `tls` module (both sides), OpenSSL 3.5's `s_server` and `s_client` (both sides, also an
OpenSSL client that sends an X25519MLKEM768 share first) and Windows' SChannel as a client
(`SslStream`), with every cipher suite and with P-256, P-384, RSA-2048 and Ed25519 certificates
(SChannel offers no Ed25519).

## Errors

A failed handshake or a broken record throws a `TlsError` (a subclass of `Error`) whose `alert`
is the alert number that was sent or received, and whose message says what failed: ``tls: the
certificate is not trusted: x509: the certificate is not for `other.test` (it is for app.test)``,
`tls: the server sent the alert handshake_failure`. Common alerts: 40 handshake_failure (nothing
in common), 42 bad_certificate, 45 certificate_expired, 48 unknown_ca, 20 bad_record_mac (a
record was changed), 70 protocol_version (neither TLS 1.3 nor 1.2), 116 certificate_required, 120
no_application_protocol. TLS 1.2 refusals: `tls: the server speaks TLS 1.2 without the extended
master secret (RFC 7627): refused` (40), `... without secure renegotiation (RFC 5746): refused`
(40), `tls: the server chose TLS 1.2 but its random says it speaks TLS 1.3: someone in the middle
may have removed TLS 1.3 from the hello (downgrade refused)` (47), `tls: the server chose a cipher
suite that was not offered (c023); TLS 1.2 is spoken only with ECDHE and AES-GCM or
ChaCha20-Poly1305` (47), `tls: the server asked to renegotiate (a HelloRequest); this client does
not renegotiate` (10). A server with nothing in common (a CBC-only one) answers the alert
handshake_failure itself.

### `tls.alertName(code)`

`alertName(code: integer): string`: `alertName(48)` is `"unknown_ca"`.

## The parts

What the handshake is made of, for tests and for protocols built on TLS 1.3's key schedule
(QUIC, DTLS 1.3). `CIPHER_SUITES` and `GROUPS` list the names.

### `tls.suite(codeOrName)`

`suite(codeOrName: string): Suite || null`: a `Suite` (`code`, `name`, `hash`, `hashLen`,
`keyLen`) by name or by number (`"4865"` is TLS_AES_128_GCM_SHA256).

### `tls.schemeName(code)`

`schemeName(code: integer): string`: `schemeName(0x0804)` is `"rsa_pss_rsae_sha256"`.

### `tls.hkdfExpandLabel(hash, secret, label, context, length)`, `tls.deriveSecret(hash, secret, label, transcriptHash)`

The two functions of RFC 8446, 7.1 (the label is written with `"tls13 "` before it).
`deriveSecret` takes the transcript's hash, not the messages.

### `tls.finishedData(hash, baseSecret, transcriptHash)`

The verify_data of a Finished message.

### `tls.earlySecret(hash, psk)`, `tls.binderFor(hash, psk, truncatedHash)`, `tls.ticketPsk(hash, resumptionSecret, nonce)`

Resumption's key schedule (RFC 8446 4.2.11.2, 4.6.1, 7.1): the early secret of a PSK (zeros
without one), the binder over the hash of the transcript up to the truncated ClientHello, and the
PSK of a ticket from the resumption master secret and the ticket's nonce.

### `tls.prf(hash, secret, label, seed, length)`

`prf(hash: string, secret: u8[], label: string, seed: u8[], length: integer): u8[]`: TLS 1.2's
PRF (RFC 5246, 5) with HMAC-`hash` (`"sha256"` or `"sha384"`): `length` bytes for `label` and
`seed`. A `TrafficKeys` with `v12` set (and `key`, `iv`, `suiteCode` of a TLS 1.2 suite) seals
and opens TLS 1.2 records (the type in the header, the explicit nonce of AES-GCM).

`Secrets` (`new tls.Secrets(hash, shared, helloHash)`) holds the key schedule of a handshake
without a pre-shared key: `early`, `handshake`, `clientHandshake`, `serverHandshake`, `master`,
and after `application(finishedHash)` also `clientApplication`, `serverApplication` and
`exporter`. `TrafficKeys` (`new tls.TrafficKeys(suite, secret)`) is one direction of the record
layer: `key`, `iv`, `seq`, `seal(type, content, padding?)` (a whole record), `open(header,
body)` (its type and content), `next()` (the keys after a KeyUpdate).

### `tls.replayClient(clientHello, x25519Private, serverBytes, host, options)`

`replayClient(clientHello: u8[], x25519Private: u8[], serverBytes: u8[], host: string,
options: Options): Connection`: the client's side of a recorded handshake, for tests: it uses
the recorded ClientHello and its key, reads `serverBytes` instead of a socket (`give(data)`
adds more), and keeps what it writes for `takeSent()`. This is how the RFC 8448 traces are
checked. For tests only: here `host` may be `""` with `verify` on, which checks the chain but no
host name (the RFC's certificate has no name); `connect` and `clientOn` refuse that.

## Limits

Not there (yet): TLS 1.1 and older, TLS 1.2 without the extended master secret or with CBC
suites (refused on purpose), TLS 1.2 session resumption (not wanted: session ids and RFC 5077
tickets; resumption is TLS 1.3's), client certificates on the TLS 1.2 server, renegotiation
(refused on both sides), external pre-shared keys, `psk_ke` (PSK without a key exchange: no forward
secrecy, refused on purpose), 0-RTT early data (left out on purpose: early data can be replayed
by anyone who recorded it, and is protected only by the ticket's PSK; it needs a replay store on
the server and an application that knows which requests are safe to run twice), ML-DSA in TLS 1.2
(not defined), composite or hybrid signatures, certificate transparency, OCSP and CRLs over `https://` addresses and indirect or partial CRLs (not used),
refreshing a server's stapled responses by itself, the
`record_size_limit` and `max_fragment_length` extensions, compressed certificates, DTLS and QUIC,
and timeouts while waiting (as in internal.net). Not on JS and wasm (no sockets there). The
default roots of the main task are not seen by other tasks (`useRoots`).

## Speed

A handshake with an ECDSA P-256 certificate (two signature checks, one X25519) takes 60 to 160
ms as native code on a busy desktop PC (RSA-2048: about 60 ms, a HelloRetryRequest for P-256 or
P-384 adds 100 to 150 ms), and 15 to 20 seconds on the interpreter, which is about 100 to 500
times slower at this kind of arithmetic. Encrypting runs at the speed of
[internal.crypto](internal-crypto.md#speed)'s AES-GCM and ChaCha20-Poly1305 (10 to 30 MB/s
native).

See also: [internal.crypto](internal-crypto.md), [internal.x509](internal-x509.md),
[internal.net](internal-net.md), [internal.websocket](internal-websocket.md),
[internal.webserver](internal-webserver.md).
