# internal.dbus

> **In short.** D-Bus written in Aevium (no libdbus): the wire format of the D-Bus
> specification (little-endian), the address of the session bus, the EXTERNAL sign-in, a
> `Connection` that makes method calls and receives signals, and a [`Server`](#server) that puts
> objects on the bus (methods, properties, introspection, signals). On top of it, desktop
> notifications (`org.freedesktop.Notifications`). Import it as `internal.dbus`. The session bus is
> a Unix domain socket ([`UnixTransport`](#unixtransport), over
> [`net.connectUnix`](internal-net.md#netconnectunixpath)): native code on Linux and macOS (`-t native`
> and the own backends) and the interpreter reach it; JS and WebAssembly cannot (a `DbusError` says
> so) and can still use everything else over a `Transport` of their own.

**On this page**: [`Value`](#value) · [`DbusError`](#dbuserror) · [message kinds](#message-kinds-and-flags) ·
[`signatureOf`](#dbussignatureofv) · [`signatureOfAll`](#dbussignatureofallitems) ·
[`splitSignature`](#dbussplitsignaturesig) · [`validPath`](#dbusvalidpaths) ·
[`marshal`](#dbusmarshalvalues) · [`unmarshal`](#dbusunmarshalsignature-data) ·
[`Message`](#message) · [`encode`](#dbusencodem) · [`messageLength`](#dbusmessagelengthhead) · [`decode`](#dbusdecodedata) ·
[`Address`](#address) · [`parseAddress`](#dbusparseaddressaddress) · [`sessionBusAddress`](#dbussessionbusaddressenvaddress-runtimedir) ·
[`uidFromStatus`](#dbusuidfromstatusstatus) · [`currentUid`](#dbuscurrentuid) · [`Transport`](#transport) ·
[`UnixTransport`](#unixtransport) · [`connectUnix`](#dbusconnectunixa) · [`TcpTransport`](#tcptransport) · [`openTransport`](#dbusopentransporta) ·
[`Connection`](#connection) · [`connectOver`](#dbusconnectovertransport-uid) · [`sessionAddresses`](#dbussessionaddresses) ·
[`connectSession`](#dbusconnectsession) · [`Server`](#server) · [`introspectionXml`](#dbusintrospectionxmlifaces-children) ·
[notifications](#notifications) · [limits](#limits)

```text
import * as dbus from internal.dbus

const c = dbus.connectSession()                // a Unix socket: native code (`-t native`)
const id = dbus.notify(c, "Build finished", "42 tests passed")
dbus.watchNotifications(c)
const ev = dbus.nextNotificationEvent(c, 5000)
if (ev != null) { print(ev.kind, ev.id, ev.detail) }
c.close()
```

(The examples on this page need a session bus. The module is tested with
byte-exact messages, hostile input, a bus and a loopback transport written in Aevium, and on a real bus with a
notification and a tray icon, checked against `gdbus` and `busctl` as well.)

## `Value`

`export enum Value`: one D-Bus value of any type: `Byte(v)`, `Bool(v)`, `Int16(v)`, `Uint16(v)`,
`Int32(v)`, `Uint32(v)`, `Int64(v)`, `Uint64(v)`, `Double(v)`, `Str(v)`, `ObjectPath(v)`,
`Signature(v)`, `List(elem, items)`, `Struct(items)`, `Entry(key, value)`, `Variant(inner)`.
`List` names the signature of its elements (`List("y", ...)` is `ay`) so an empty array still has
a type; a dictionary is `List("{sv}", [Entry(...)])`. `Uint64` is held as the same 64 bits in an
`integer`.

## `DbusError`

`export class DbusError extends Error`, with the field `errorName`: the D-Bus name of an error
reply (`org.freedesktop.DBus.Error.UnknownMethod`), `""` for local errors. The message of a local
error starts with `dbus: `. Damaged input of any kind gives a `DbusError`, never a crash.

## Message kinds and flags

`export const METHOD_CALL = 1`, `METHOD_RETURN = 2`, `ERROR = 3`, `SIGNAL = 4`: the values of
`Message.kind`. `NO_REPLY_EXPECTED = 1`: a bit of `Message.flags`.

### `dbus.signatureOf(v)`

`signatureOf(v: Value): string`: the signature of one value (`Value.Int32(1)` gives `"i"`,
a `List("s", ...)` gives `"as"`).

### `dbus.signatureOfAll(items)`

`signatureOfAll(items: Value[]): string`: the signatures of the values one after the other.

### `dbus.splitSignature(sig)`

`splitSignature(sig: string): string[]`: cuts a signature into its complete types
(`"a{sv}s"` into `["a{sv}", "s"]`). Throws a `DbusError` for a signature that is wrong or deeper
than 32 arrays / 32 structs (64 in all).

### `dbus.validPath(s)`

`validPath(s: string): boolean`: whether `s` is an object path (`/`, `/org/freedesktop`; no empty
parts, no trailing `/`, only letters, digits and `_`).

### `dbus.marshal(values)`

`marshal(values: Value[]): u8[]`: the bytes of the values one after the other as a message body
holds them (little-endian, aligned by the specification).

### `dbus.unmarshal(signature, data)`

`unmarshal(signature: string, data: u8[]): Value[]`: the reverse. `data` must hold exactly the
values. Everything is checked: arrays up to 64 MiB, zero padding, booleans 0 or 1, strings
NUL-terminated valid UTF-8, object paths, trailing bytes, variant nesting up to 64.

## `Message`

`new Message()` with the fields `kind` (`METHOD_CALL` ...), `flags`, `serial`, `path`,
`interface_` (with the underscore: `interface` is a keyword), `member`, `errorName`,
`replySerial`, `destination`, `sender`, `signature` and `body: Value[]`.

### `dbus.encode(m)`

`encode(m: Message): u8[]`: the bytes of a message: the 16 fixed bytes, the header fields in the
order PATH, INTERFACE, MEMBER, ERROR_NAME, REPLY_SERIAL, DESTINATION, SENDER, SIGNATURE, padding
to 8, and the body. The serial must be 1 or more.

### `dbus.messageLength(head)`

`messageLength(head: u8[]): integer`: the size of the whole message whose first 16 bytes are
`head`, checked against the limits (fields 64 MiB, message 128 MiB). Throws for big-endian
messages and for a wrong version.

### `dbus.decode(data)`

`decode(data: u8[]): Message`: reads one whole message (exactly its bytes). Unknown header fields
are skipped; the fields each kind needs are checked.

## `Address`

The fields `transport` (`"unix"` or `"tcp"`), `path`, `abstract` (for `unix`), `host`, `port` (for
`tcp`) and `guid`.

### `dbus.parseAddress(address)`

`parseAddress(address: string): Address[]`: reads a list of addresses separated by `;`
(`unix:path=/run/user/1000/bus;tcp:host=localhost,port=4000`), with `%xx` escapes.

### `dbus.sessionBusAddress(envAddress, runtimeDir)`

`sessionBusAddress(envAddress: string, runtimeDir: string): string`: the value of
`DBUS_SESSION_BUS_ADDRESS` when it is not `""`, else `unix:path=<runtimeDir>/bus`. A plain function:
give the two environment variables as text.

### `dbus.uidFromStatus(status)`

`uidFromStatus(status: string): string`: the real user number out of the text of
`/proc/self/status` (its `Uid:` line).

### `dbus.currentUid()`

`currentUid(): string`: the user number of this process as text, for the EXTERNAL sign-in:
[`process.uid()`](internal-process.md#processuid). A `DbusError` on Windows, which has none.

## `Transport`

`export interface Transport`: what a `Connection` talks over: `busWrite(data)`,
`busRead(max, ms)` (at most `max` bytes; `null` when none came within `ms`; an empty array when
the other side closed) and `busClose()`. Implement it to put a `Connection` on anything that moves bytes.

## `UnixTransport`

`export class UnixTransport`: a connected Unix domain socket as a `Transport`; `fd` is the socket (for a program that
waits on it together with other files, as the X11 window does with `poll`): its `internal.net` handle, which in native code
is the system's socket number. A bus that went away is a `DbusError` ("the connection was closed"), not a SIGPIPE.
Made by `connectUnix`.

### `dbus.connectUnix(a)`

`connectUnix(a: Address): Transport`: connects to a `unix:path=...` or `unix:abstract=...` address and gives a
`UnixTransport` (typed `Transport`, so that targets without it never reach the class; narrow it with
`if (t is dbus.UnixTransport)` for `fd`), over `net.connectUnix` (abstract names: Linux only). On JS and WebAssembly it
throws a `DbusError` that says they have no sockets.

## `TcpTransport`

`new TcpTransport(socket: integer)`: a `Transport` over an [`internal.net`](internal-net.md) TCP socket.
Not run against a real socket.

### `dbus.openTransport(a)`

`openTransport(a: Address): Transport`: opens `a`: `unix:` with `connectUnix`, `tcp:` with `TcpTransport`; any
other transport throws a `DbusError`.

## `Connection`

A connection to a bus, signed in, with its unique name in `uniqueName`. `timeout` (ms, 25000) is how
long `call` waits. Messages that come while `call` waits for its reply are queued in `pending`; method calls go to
the connection's `server` instead when it has one (a [`Server`](#server) sets itself there), so a program that serves
objects answers calls made to it while it waits for a reply of its own.

| Member | |
| --- | --- |
| `c.call(destination, path, interfaceName, member, signature, args)` | calls a method and gives the values of the reply; `signature` must be the signature of `args`. An error reply is thrown as a `DbusError` with `errorName`. Replies are matched by serial; signals that come first are queued |
| `c.addMatch(rule)` | asks the bus for the signals a match rule describes |
| `c.nextSignal(ms)` | the next signal, waiting at most `ms`; `null` when none came (method calls that come meanwhile stay queued for a `Server`, or go to the connection's `server`) |
| `c.send(m)` / `c.nextSerial()` | sends a message as it is / the next serial number for one |
| `c.receive(ms)` | the next message of any kind, or `null` |
| `c.close()` | closes the transport |

### `dbus.connectOver(transport, uid)`

`connectOver(transport: Transport, uid: string): Connection`: signs in (`\0`, `AUTH EXTERNAL
<hex of uid>`, `BEGIN`; no file descriptor passing) and says `Hello`.

### `dbus.connectSession()`

`connectSession(): Connection`: the session bus of this user ([`sessionAddresses`](#dbussessionaddresses)),
the first address that works.

### `dbus.sessionAddresses()`

`sessionAddresses(): Address[]`: the addresses of this user's session bus, from `DBUS_SESSION_BUS_ADDRESS`, else
`unix:path=$XDG_RUNTIME_DIR/bus`; a `DbusError` when neither is set.

## `Server`

`new Server(conn: Connection)`: puts objects on the bus through `conn` (and becomes `conn.server`). Each object path
has its interfaces, each a `BusInterface` of `BusMethod`s, `BusProperty`s and `BusSignal`s; the server answers the calls
made to them, `org.freedesktop.DBus.Properties` (`Get`, `GetAll`, `Set`), `org.freedesktop.DBus.Introspectable` (XML
made from the interfaces, with the objects below a path as child nodes) and `org.freedesktop.DBus.Peer` (`Ping`,
`GetMachineId`) for every object. A call to an unknown object, interface, method or property, or with arguments of
another signature, gets the error the D-Bus specification names (`org.freedesktop.DBus.Error.UnknownObject`,
`UnknownInterface`, `UnknownMethod`, `UnknownProperty`, `InvalidArgs`, `PropertyReadOnly`); a call with the flag
`NO_REPLY_EXPECTED` is run and not answered.

```text
import * as dbus from internal.dbus
import { Value, Server, BusInterface, BusMethod, BusProperty, BusSignal } from internal.dbus

const c = dbus.connectSession()
const s = new Server(c)
let count = 0
s.add("/org/example/Counter", [BusInterface {
    name: "org.example.Counter",
    methods: [BusMethod { name: "Add", inSig: "i", outSig: "i", run: m => {
        switch (m.body[0]) {
            case Value.Int32(n):
                count += n
                break
            default:
                break
        }
        s.emit("/org/example/Counter", "org.example.Counter", "Changed", [Value.Int32(count)])
        return [Value.Int32(count)]
    } }],
    properties: [BusProperty { name: "Count", sig: "i", get: () => Value.Int32(count) }],
    signals: [BusSignal { name: "Changed", sig: "i" }],
}])
s.requestName("org.example.Counter")
while (true) { s.pump(1000) }
```

| Member | |
| --- | --- |
| `s.add(path, interfaces)` / `s.remove(path)` | puts an object at `path` (replacing one there) / takes it away |
| `s.addTree(prefix, find, children)` | objects below `prefix` found when they are called: `find(path)` gives the interfaces of the object at `path` (empty: none), `children(path)` the names one level below it (for many objects that come and go) |
| `s.interfacesAt(path)` | the interfaces of the object at `path` (empty: none) |
| `s.requestName(name)` / `s.releaseName(name)` | asks the bus for a well-known name (not queued; gives whether this connection owns it) / gives it back |
| `s.emit(path, interfaceName, member, body, destination = "")` | sends a signal |
| `s.propertiesChanged(path, interfaceName, names)` | sends `PropertiesChanged` with the new values of these properties |
| `s.pump(ms)` | answers the calls that are queued and those that come within `ms` (0: only what is there); gives how many. Signals stay queued for `nextSignal`. Throws a `DbusError` when the connection is closed |
| `s.dispatch(m)` | answers one method call (what `pump` does with each) |

`BusMethod { name, inSig, outSig, run }`: `run(m)` gets the call (`m.body` the arguments, `m.sender` the caller) and
gives the answer's values, which must have the signature `outSig` (else the caller gets `Failed`). A `DbusError` thrown
with an `errorName` goes back as that error (its text without `dbus: `); any other error as
`org.freedesktop.DBus.Error.Failed` with its message.
`BusProperty { name, sig, get, writable = false, set }`: `get()` gives the value now; `set(v)` takes a written one
(`Set` checks the signature first). `BusSignal { name, sig }` names a signal in the introspection data. `BusTree { prefix, find, children }` is what `addTree`
keeps for the objects below `prefix`: `find(path)` gives the interfaces of the object at `path` (empty: no such object),
`children(path)` the names one level below it.

### `dbus.introspectionXml(ifaces, children)`

`introspectionXml(ifaces: BusInterface[], children: string[]): string`: the introspection XML of an object with these
interfaces (and the three standard ones) and child nodes; what `Introspect` answers.

## Notifications

`org.freedesktop.Notifications`, the desktop's notification service.

### `dbus.hint(key, v)`

`hint(key: string, v: Value): Value`: one entry of a hints dictionary (`a{sv}`):
`hint("urgency", Value.Byte(2))`.

### `dbus.notifyFull(c, appName, replaces, icon, summary, body, actions, hints, expireMs)`

`notifyFull(c: Connection, appName: string, replaces: integer, icon: string, summary: string, body: string, actions: string[], hints: Value[], expireMs: integer): integer`:
shows a notification and gives its id. `replaces`: the id of the one to replace (0: none);
`icon`: a name or path (`""`: none); `actions`: pairs of an identifier and a label; `hints`: made
with `hint`; `expireMs`: -1 the server decides, 0 never.

### `dbus.notify(c, title, body)`

`notify(c: Connection, title: string, body: string): integer`: the same two texts as
`app.notify(title, text)`; gives the id.

### `dbus.closeNotification(c, id)`

`closeNotification(c: Connection, id: integer)`: takes a notification away.

### `dbus.watchNotifications(c)`

`watchNotifications(c: Connection)`: asks the bus for the signals `ActionInvoked` and `NotificationClosed`.

### `NotificationEvent`

`export class NotificationEvent`: the fields `id`, `kind` (`"action"`: `detail` is the action's
identifier; `"closed"`: `detail` is the reason, 1 expired, 2 dismissed, 3 closed by a call, 4 undefined) and `detail`.

### `dbus.nextNotificationEvent(c, ms)`

`nextNotificationEvent(c: Connection, ms: integer): NotificationEvent || null`: the next event, waiting at most `ms`; `null` when none came.

The X11 app window uses this module for `app.notify`, its tray icon and the icon's menu (`lib/ui/desktop/deskBus.av`:
notifications, a StatusNotifierItem and a `com.canonical.dbusmenu` menu served on the session bus).

## Limits

- The Unix socket is `net.connectUnix`: not on JS or WebAssembly. `TcpTransport` has never run against a real socket.
- No file descriptor passing, no big-endian messages (refused), no `DBUS_COOKIE_SHA1`, no `unix:dir=` or `unix:runtime=` addresses (not read). The `Server` answers one call at a time, in the order they come, in the thread that pumps it.
- `currentUid` has no answer on Windows.
- Messages up to 128 MiB, arrays up to 64 MiB; signatures nested up to 32 arrays and 32 structs.
- Blocking calls with timeouts. Tested on the interpreter (fake buses) and, against a real bus, in native code and with the x86 backend.
