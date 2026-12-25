# internal.net

> **In short.** TCP connections between programs: a server `listen`s and `accept`s, a client
> `connect`s, and both `read` and `write`. UDP datagrams: `udpBind`, `sendTo`, `receiveFrom`.
> Unix domain sockets (local ones with a file name, as D-Bus and X11 use): `connectUnix`, `listenUnix`.
> IPv4 and IPv6 (`"::1"`, `"[::1]"`). Sockets are handles (`integer`s) that are closed with
> `close`. Works on the interpreter and as native code (Winsock on Windows, the C library's
> sockets elsewhere), and on the x86 target (Winsock on Windows, the socket system calls on
> Linux, where a host must be an IP address or `localhost`); not on JS or wasm (E0943). A web
> server built on it is [`http.serve`](internal-http.md#httpservelistener-handler-count), a
> database client [`internal.postgres`](internal-postgres.md).

**On this page**: [`listen`](#netlistenhost-port) · [`localPort`](#netlocalportsocket) · [`peerAddress`](#netpeeraddresssocket) ·
[`accept`](#netacceptlistener) · [`connect`](#netconnecthost-port) · [`write`](#netwriteconnection-text) ·
[`connectUnix`](#netconnectunixpath) · [`listenUnix`](#netlistenunixpath) · [`read`](#netreadconnection-max) · [`readWithin`](#netreadwithinconnection-max-ms) · [`acceptWithin`](#netacceptwithinlistener-ms) · [`connectWithin`](#netconnectwithinhost-port-ms) · [`writeWithin`](#netwritewithinconnection-data-ms) · [`waitAny`](#netwaitanysockets-ms) · [`readLine`](#netreadlineconnection-max) · [`close`](#netclosesocket) ·
[`setBroadcast`](#netsetbroadcastsocket-on) · [`joinGroup`](#netjoingroupsocket-group) · [`leaveGroup`](#netleavegroupsocket-group) · [`joinGroupOn`](#netjoingrouponsocket-group-iface) · [`leaveGroupOn`](#netleavegrouponsocket-group-iface) · [`setMulticastTtl`](#netsetmulticastttlsocket-hops) · [`setMulticastLoop`](#netsetmulticastloopsocket-on) · [`setMulticastInterface`](#netsetmulticastinterfacesocket-iface) ·
[UDP](#udp) · [IPv6](#ipv6) · [waiting and tasks](#waiting-and-tasks) · [limits](#limits)

```aevium
import * as net from internal.net

function main() {
    const server = net.listen("127.0.0.1", 0)     // 0: the system picks a free port
    const port = net.localPort(server)
    const client = spawn {
        const c = net.connect("127.0.0.1", port)
        net.write(c, "ping\n")
        const answer = net.readLine(c) ?? "(nothing)"
        net.close(c)
        answer
    }
    const c = net.accept(server)
    print("server got", net.readLine(c))
    net.write(c, "pong\n")
    net.close(c)
    print("client got", client.wait())
    net.close(server)
}
```

```text
server got ping
client got pong
```

### `net.listen(host, port)`

`listen(host: string, port: integer): integer`: starts listening for connections at an address of
this computer and a port, and gives the listener's handle. `"127.0.0.1"` accepts connections
from this computer only, `""` from everywhere. Port 0 lets the system pick a free port (read it
with `localPort`). Error if the address or port is taken or not this computer's.

### `net.localPort(socket)`

`localPort(socket: integer): integer`: the port a listener (or a connection) uses on this side.

### `net.peerAddress(socket)`

`peerAddress(socket: integer): string`: the address (no port) the other end of an open connection
uses, as text (`"127.0.0.1"`, `"::1"`, IPv6 in the short form); an error for a socket that is not
an open connection. The web server counts TLS handshakes by it.

### `net.accept(listener)`

`accept(listener: integer): integer`: waits for the next connection and gives its handle.

When the program (or the system) has no file descriptor left, the calls that need one fail with an error that
says so: ``net.accept: too many open files`` (and `acceptWithin`'s), and `listen`, `connect`, `connectWithin`
and `udpBind` with their usual message and ``: too many open files`` after the address. The connection that
`accept` could not take stays in the system's queue: accept again when a descriptor is free.
[internal.webserver](internal-webserver.md)'s server does that by itself (it pauses accepting, 50 ms up to 1 s,
and goes on serving the connections it has).
A client that is gone again before it was accepted is no error: `accept` goes on to the next one, and
`acceptWithin` gives `null` when there is none within its time.

### `net.connect(host, port)`

`connect(host: string, port: integer): integer`: opens a connection to a host (a name such as
`"localhost"`, or an IPv4 address) and port. Error if nobody listens there. A host with a space or a control
character (a 0 byte, say) is an error in every call that takes a host: the system would stop reading the name there,
so a program that checked how the name ends would let another host through.

### `net.connectUnix(path)`

`connectUnix(path: string): integer`: opens a connection to a Unix domain socket: a local socket
with a file name, the way D-Bus (`/run/user/1000/bus`), X11, Wayland and Docker are reached. The
handle is a connection like a TCP one: `read`, `write`, `readWithin`, `waitAny` and `close` take it.
On Linux a path that starts with `@` names an abstract socket (`"@/tmp/.X11-unix/X0"`), which has
no file. A path is at most 107 bytes (103 on macOS). Windows 10 (1803) and later has these sockets
too, without abstract names. Error if nobody listens there:
``net.connectUnix: could not connect to `/run/user/1000/bus` ``.

### `net.listenUnix(path)`

`listenUnix(path: string): integer`: starts listening for connections at a Unix domain socket path
(`@name`: an abstract one on Linux) and gives the listener's handle, for `accept` and
`acceptWithin`. The socket file is made by this call and must not exist yet (``net.listenUnix:
could not listen on `path` `` otherwise); it stays after `close`, so remove it with `fs.remove`
when it is no longer needed. `localPort` gives 0 for a Unix domain socket and `peerAddress` `""`.

```aevium
import * as net from internal.net
import * as fs from internal.fs

const path = `${fs.tempDir()}/echo.sock`
const server = net.listenUnix(path)
const client = net.connectUnix(path)
const conn = net.accept(server)
net.write(client, "ping")
print(net.read(conn, 100))   // ping
net.close(conn)
net.close(client)
net.close(server)
fs.remove(path)
```

### `net.write(connection, text)`

`write(connection: integer, text: string)`: sends the text as UTF-8; it waits until all of it is
handed to the system. `net.writeBytes(connection, data)` sends a `u8[]`.

### `net.writeBytes(connection, data)`

`writeBytes(connection: integer, data: u8[])`: sends bytes.

### `net.read(connection, max)`

`read(connection: integer, max: integer): string`: waits until data arrives and gives up to
`max` bytes of it as text (what arrives together, not always `max` bytes). `""` means the other
side has closed the connection: read in a loop until then.

### `net.readBytes(connection, max)`

`readBytes(connection: integer, max: integer): u8[]`: the same as bytes; an empty array at the
end.

### `net.readWithin(connection, max, ms)`

`readWithin(connection: integer, max: integer, ms: integer): u8[] || null`: like `readBytes`, but
waits at most `ms` milliseconds: `null` when no data came in that time (an empty array still
means the end of the connection). The connection can be read again after a `null`.
[internal.http](internal-http.md) uses it for its `timeout`.

### `net.acceptWithin(listener, ms)`

`acceptWithin(listener: integer, ms: integer): integer || null`: like `accept`, but waits at most
`ms` milliseconds: `null` when no connection came in that time (the listener stays open).

### `net.connectWithin(host, port, ms)`

`connectWithin(host: string, port: integer, ms: integer): integer || null`: like `connect`, but
gives up after `ms` milliseconds in all (a name with several addresses is tried address by
address inside that time): `null` when no connection was made in that time. When every address
refuses at once it is still the error of `connect`.

### `net.writeWithin(connection, data, ms)`

`writeWithin(connection: integer, data: u8[], ms: integer): integer`: like `writeBytes`, but waits
at most `ms` milliseconds in all for the system to take the data, and gives the number of bytes
it took. That is `data.length` when all of it went; when time ran out it is less, and the rest was
not sent (send it again, or give up on the connection). A peer that does not read makes the
system's buffers fill up, which is when it stops taking data.

### `net.waitAny(sockets, ms)`

`waitAny(sockets: integer[], ms: integer): integer[]`: waits at most `ms` milliseconds and gives
the sockets of the list (connections, listeners, UDP sockets) on which a `read`, `accept` or
`receiveFrom` would not wait: data has arrived, a connection is waiting, or the other side has
closed. `[]` when the time ran out. The result keeps the order of `sockets`. An empty list just
waits `ms`. A handle that is not an open socket is an error (``net.waitAny: not an open socket``).
It does not read or accept anything itself, and it can watch thousands of sockets in one call
(it is one `poll` / `WSAPoll`, with no limit of 64 or 1024 sockets), so one task can wait for
every connection that has nothing to say, as [internal.webserver](internal-webserver.md) does
(`write` is covered by `writeWithin`).

```aevium
import * as net from internal.net

function main() {
    const server = net.listen("127.0.0.1", 0)
    const port = net.localPort(server)
    const a = net.connect("127.0.0.1", port)
    const b = net.connect("127.0.0.1", port)
    const sa = net.accept(server)
    const sb = net.accept(server)
    print("nothing yet:", net.waitAny([sa, sb], 50).length)
    net.write(b, "hi\n")
    const ready = net.waitAny([sa, sb], 5000)
    print("ready:", ready.length, ready[0] == sb)
    print(net.readLine(sb))
    net.close(a)
    net.close(b)
    net.close(sa)
    net.close(sb)
    net.close(server)
}
```

```text
nothing yet: 0
ready: 1 true
hi
```

### `net.readLine(connection, max?)`

`readLine(connection: integer, max?: integer): string || null`: waits for a whole line and gives
it without its `\n` (or `\r\n`); `null` when the connection has ended. A line longer than `max`
bytes (default 1 MiB, 1 048 576) is an error, so a peer that never sends a line break cannot fill
the memory; the bytes read of that line are gone. Lines are read a byte at a time, which is fine
for headers and text commands but slow for large data (use `read`).

### `net.close(socket)`

`close(socket: integer)`: closes a connection, a listener or a UDP socket. The other side of a
connection then reads the end.

## UDP

UDP sends single messages (datagrams) without a connection: each one arrives whole or not at
all, and nothing says which. Datagrams can be lost or come in another order on a real network
(on one computer they do not).

```aevium
import * as net from internal.net
import * as text from internal.text

function main() {
    const server = net.udpBind("127.0.0.1", 0)   // 0: the system picks a free port
    const port = net.localPort(server)
    const client = net.udpBind("127.0.0.1", 0)
    net.sendTo(client, "127.0.0.1", port, text.toBytes("ping"))
    const got = net.receiveFrom(server, 1500)
    print("server got", text.fromBytes(got), "from", net.sender(server))
    net.sendTo(server, net.sender(server), net.senderPort(server), text.toBytes("pong"))
    print("client got", text.fromBytes(net.receiveFrom(client, 1500)))
    print(net.receiveWithin(client, 1500, 20))   // nothing more comes
    net.close(client)
    net.close(server)
}
```

```text
server got ping from 127.0.0.1
client got pong
null
```

### `net.udpBind(host, port)`

`udpBind(host: string, port: integer): integer`: opens a UDP socket at an address of this
computer and a port, and gives its handle. As for `listen`: `"127.0.0.1"` for this computer
only, `""` for every IPv4 address, `"::1"` for IPv6; port 0 lets the system pick one
(`localPort`). Error if the port is taken (``net.udpBind: could not bind `127.0.0.1:5000` ``).

### `net.sendTo(socket, host, port, data)`

`sendTo(socket: integer, host: string, port: integer, data: u8[])`: sends `data` as one
datagram (at most 65507 bytes over IPv4) to a host and port. An empty array is a datagram too.
A socket bound to an IPv4 address sends to IPv4 addresses, one bound to `"::1"` to IPv6 ones.

### `net.receiveFrom(socket, max)`

`receiveFrom(socket: integer, max: integer): u8[]`: waits for the next datagram and gives up to
`max` bytes of it; the rest of a longer one is lost. `sender` and `senderPort` then say who sent
it. `read`, `readBytes` and `readWithin` on a UDP socket also take the next datagram (cut to
`max`) but keep no sender: `sender` still names the one of the last `receiveFrom`.

### `net.receiveWithin(socket, max, ms)`

`receiveWithin(socket: integer, max: integer, ms: integer): u8[] || null`: the same, but waits at
most `ms` milliseconds; `null` when nothing came in that time.

### `net.sender(socket)`

`sender(socket: integer): string`: the address that sent the datagram this socket received last:
`"127.0.0.1"`, or for IPv6 the short form (`"::1"`, `"fe80::1"`). Error if none has arrived yet.

### `net.senderPort(socket)`

`senderPort(socket: integer): integer`: the port of that sender. To answer, send to
`sender(s)` and `senderPort(s)`.

### `net.setBroadcast(socket, on)`

`setBroadcast(socket: integer, on: boolean)`: allows a UDP socket to send to a broadcast address
(`"255.255.255.255"`, or the last address of a network such as `"192.168.1.255"`); without it
`sendTo` to one is an error. Datagrams sent to a broadcast address reach every computer of the
network that has a socket bound to that port (bind with `""`).

### `net.joinGroup(socket, group)`

`joinGroup(socket: integer, group: string)`: makes a bound UDP socket a member of a multicast
group, so that it receives what is sent to the group address and its port: an IPv4 address from
`"224.0.0.0"` to `"239.255.255.255"`, or an IPv6 one starting `ff` (`"ff02::1234"`). It uses the
system's default interface. Error if the address is not a group or the computer has no interface
that can do multicast. Sending to a group needs no call: `sendTo(socket, "239.1.2.3", port, data)`
(the default time to live of 1 keeps it on the local network; multicast loopback, and so the
sender receiving its own datagrams when it is a member, is the system's default: on).

### `net.leaveGroup(socket, group)`

`leaveGroup(socket: integer, group: string)`: leaves a group that `joinGroup` joined.

### `net.joinGroupOn(socket, group, iface)`

`joinGroupOn(socket: integer, group: string, iface: string)`:
like `joinGroup` on a chosen interface. An IPv4 interface is written as its address
on this computer (`"127.0.0.1"` is the loopback interface, `"192.168.1.5"` a network card), an IPv6
one as its number in text (`"1"`; on Linux `lo` is usually 1); `""` is the system's default, as
`joinGroup` uses. Leave on the interface you joined on. Error if the text is not an interface of the
group's kind, or the system refuses.

### `net.leaveGroupOn(socket, group, iface)`

`leaveGroupOn(socket: integer, group: string, iface: string)`: leaves a group that `joinGroupOn` joined,
on the same interface.

### `net.setMulticastTtl(socket, hops)`

`setMulticastTtl(socket: integer, hops: integer)`: how many routers a multicast packet sent from this
UDP socket may cross, 0 to 255. The system's default is 1: the local network only.

### `net.setMulticastLoop(socket, on)`

`setMulticastLoop(socket: integer, on: boolean)`: whether multicast packets this socket sends are also
delivered to sockets of the same computer that joined the group (the sender's own included). The
system's default is yes. A program that must not hear itself
sets it to `false` before the first `sendTo`.

### `net.setMulticastInterface(socket, iface)`

`setMulticastInterface(socket: integer, iface: string)`: the interface this socket sends multicast
packets from (written as for `joinGroupOn`); without it the system picks by its routes.

## IPv6

Every function that takes a host also takes an IPv6 address, written plainly or in brackets as in
URLs: `net.listen("::1", 0)`, `net.connect("[::1]", port)`, `net.udpBind("::1", 0)`. A name such
as `"localhost"` gives its IPv4 address when it has one, else its IPv6 one; `""` is every IPv4
address. An error writes an IPv6 address in brackets: ``net.connect: could not connect to
`[::1]:1` ``. In x86 Linux programs an IPv6 address must be written as hex groups (`"::1"`,
`"fe80::1:2"`, not `"::ffff:1.2.3.4"`).

## Waiting and tasks

`accept`, `read`, `readLine`, `connect`, `write` and `receiveFrom` wait (the `...Within` ones for
at most the time they are given). As native code a waiting call
blocks only its own task's thread; on the interpreter, where tasks take turns, a task that waits
for the network lets the others run. So a server and its client can live in one program, as
above. Every task is a thread on native code, so a connection that is open but silent should not
hold a task: `waitAny` lets one task wait for all of them and start a task only for a connection
that has something to read.

## Limits

Aevium has no ... yet: sockets on the
JS and wasm targets (TLS over these sockets is [internal.tls](internal-tls.md)),
a socket for IPv4 and IPv6 at
once, and (on the own x86 and arm64 backends) EDNS and a default search domain taken from the host name. Kernels
and firmware have no `internal.net`. Host names work everywhere: native code and Windows ask the system's `getaddrinfo`, macOS programs from the own backends libSystem's, and Linux programs from the own backends (no C library) look names up themselves: `/etc/hosts`, then the `nameserver`s of `/etc/resolv.conf` over UDP (and over TCP when the answer has the TC bit; every A, then every AAAA record; CNAMEs followed; `search` and `ndots`; `connect` tries the addresses in that order, IPv4 before IPv6, until one connects, as it does everywhere else; the
environment variables `AEVIUM_HOSTS`, `AEVIUM_RESOLV_CONF` and `AEVIUM_DNS_PORT` name other files and another port
when the program sets them itself with `process.setEnv`, as tests do; what a program was started with does not count). An error names what failed and the address, without the system's reason
(``net.connect: could not connect to `127.0.0.1:9` ``).

See also: [internal.http](internal-http.md), [concurrency](concurrency.md).
