# internal.asn1

> **In short.** ASN.1 in DER, the encoding that keys, certificates and signatures are written
> in: `decode` reads bytes into a tree of `Node`s, the encoders (`sequence`, `integerValue`,
> `oid`, `explicit`, ...) write DER bytes, `pemEncode` and `pemDecode` add and remove the
> `-----BEGIN ...-----` armour, and `oidName` / `oidOf` know the object identifiers of the
> algorithms of [internal.crypto](internal-crypto.md) and of X.509. Every target.

**On this page**: [decoding](#decoding) · [reading a node](#reading-a-node) ·
[encoding](#encoding) · [PEM](#pem) · [object identifiers](#object-identifiers) · [tags](#tags)

```aevium
import * as asn1 from internal.asn1
import * as bi from internal.bigint

const der = asn1.sequence([asn1.intValue(2), asn1.oid("CN"), asn1.utf8String("example.com")])
print(asn1.dump(asn1.parse(der)))
```

```text
SEQUENCE
  INTEGER 2
  OBJECT IDENTIFIER 2.5.4.3 (CN)
  UTF8String "example.com"

```

## Decoding

Decoding is strict, as DER asks: lengths must be definite and in their shortest form, a value
must not run past its end, and nothing may be left over. Every value keeps the bytes it came
from (`der`), which is what a signature over part of a certificate covers.

### `asn1.decode(der)`

`decode(der: u8[]): Node || Error`: the one value encoded in `der`, or an `Asn1Error` when the
bytes are not valid DER.

```aevium
import * as asn1 from internal.asn1
switch (asn1.decode([0x30, 0x80, 0, 0])) {
    case n: asn1.Node:
        print("decoded")
        break
    case e: Error:
        print(e.message)
}
```

```text
asn1: an indefinite length (BER, not DER)
```

### `asn1.parse(der)`

`parse(der: u8[]): Node`: the same, but throws the `Asn1Error` (for code that reads many nested
values and catches once).

```aevium
import * as asn1 from internal.asn1
print(asn1.parse([0x02, 0x01, 0x05]).asInt())
```

```text
5
```

### `asn1.decodeAll(der)`

`decodeAll(der: u8[]): Node[] || Error`: every value encoded one after the other.

```aevium
import * as asn1 from internal.asn1
print((asn1.decodeAll([2, 1, 1, 2, 1, 2]) else []).length)
```

```text
2
```

### `asn1.eachItem(der, f)`

`eachItem(der: u8[], f: (item: u8[]) => void)`: calls `f` with the DER bytes of each value directly inside the
SEQUENCE or SET `der`, in order, none of them decoded. For large or not yet trusted data: `decode` makes a node for
every value at every depth, each many times the size of a small value. Throws an `Asn1Error` when `der` is not one such
value.

```aevium
import * as asn1 from internal.asn1

asn1.eachItem(asn1.sequence([asn1.intValue(1), asn1.nullValue()]), (item: u8[]) => { print(item) })   // [2, 1, 1] then [5, 0]
```

## Reading a node

A `Node` has `tag` (the identifier byte: class, constructed bit and number; -1 for tag numbers of
31 and more, then `number` has it), `cls` (0 universal, 1 application, 2 context-specific, 3
private), `constructed`, `number`, `content` (the bytes inside), `children` (the values inside a
SEQUENCE, SET or explicit tag) and `der` (the whole encoding).

The readers below throw an `Asn1Error` when the node is not of the type they read.

### `node.get(i)`, `node.length`, `node.context(n)`, `node.isContext(n)`, `node.expect(tag)`

`get(i: integer): Node` is the `i`-th value inside (an error when there are fewer), `length:
integer` (a property) how many there are, `context(n: integer): Node || null` the value inside tagged `[n]`
(for the optional parts of a SEQUENCE), `isContext(n: integer): boolean` whether the node itself
is `[n]`, `expect(tag: integer): Node` gives the node back if its tag is `tag` and throws
otherwise.

```aevium
import * as asn1 from internal.asn1
const n = asn1.parse(asn1.sequence([asn1.explicit(0, asn1.intValue(2)), asn1.intValue(7)]))
print(n.length, n.get(1).asInt(), n.context(0) != null, n.context(3) == null, n.get(0).isContext(0), n.expect(asn1.SEQUENCE).length)
```

```text
2 7 true true true 2
```

### `node.asBig()`, `node.asInt()`, `node.asBool()`

An INTEGER as a [`Big`](internal-bigint.md) or an `integer` (an INTEGER not in its shortest
form is refused), a BOOLEAN (one byte, 0x00 or 0xff).

```aevium
import * as asn1 from internal.asn1
print(asn1.parse([0x02, 0x02, 0xff, 0x7f]).asBig(), asn1.parse([0x01, 0x01, 0xff]).asBool())
```

```text
-129 true
```

### `node.asOid()`

An OBJECT IDENTIFIER as dotted text.

```aevium
import * as asn1 from internal.asn1
print(asn1.parse([0x06, 0x03, 0x55, 0x04, 0x03]).asOid())
```

```text
2.5.4.3
```

### `node.asText()`

The text of a UTF8String, PrintableString, IA5String, VisibleString, T61String (read as
Latin-1), BMPString or UniversalString.

```aevium
import * as asn1 from internal.asn1
print(asn1.parse(asn1.utf8String("名前")).asText(), asn1.parse([0x1e, 0x04, 0x00, 0x68, 0x00, 0x69]).asText())
```

```text
名前 hi
```

### `node.asBits()`, `node.asFlags()`, `node.asBytes()`

`asBits(): u8[]`: the bytes of a BIT STRING of whole bytes (keys, signatures). `asFlags():
boolean[]`: the bits of a BIT STRING one by one, the first (most significant) first, as key
usage is written. `asBytes(): u8[]`: the bytes of an OCTET STRING.

```aevium
import * as asn1 from internal.asn1
print(asn1.parse(asn1.bitString([0x86], 1)).asFlags(), asn1.parse(asn1.octetString([1, 2])).asBytes())
```

```text
[true, false, false, false, false, true, true] [1, 2]
```

### `node.asTime()`

A UTCTime or GeneralizedTime as milliseconds since 1970-01-01 UTC. UTCTime years 50 to 99 are
1950 to 1999, as X.509 says.

```aevium
import * as asn1 from internal.asn1
import * as text from internal.text
print(asn1.parse(asn1.tlv(asn1.UTC_TIME, text.toBytes("491231235959Z"))).asTime())
```

```text
2524607999000
```

### `asn1.dump(node)`

`dump(node: Node, indent: integer = 0): string`: the tree as indented text, one value per line,
for looking into keys and certificates (as `openssl asn1parse` does).

### `asn1.typeName(tag)`

`typeName(tag: integer): string`: the name of an identifier byte.

```aevium
import * as asn1 from internal.asn1
print(asn1.typeName(0x30), asn1.typeName(0xa3), asn1.typeName(asn1.GENERALIZED_TIME))
```

```text
SEQUENCE [3] GeneralizedTime
```

## Encoding

Every encoder gives the DER bytes of one value; constructed values take the encodings of what
goes inside.

### `asn1.tlv(tag, content)`

`tlv(tag: integer, content: u8[]): u8[]`: a value with the identifier byte `tag`, the length and
the content: for types this module has no function for.

### `asn1.integerValue(x)`, `asn1.intValue(n)`, `asn1.booleanValue(b)`, `asn1.nullValue()`

An INTEGER of a `Big` or an `integer`, a BOOLEAN, NULL.

```aevium
import * as asn1 from internal.asn1
import * as bi from internal.bigint
import * as text from internal.text
print(text.toHex(asn1.intValue(128)), text.toHex(asn1.integerValue(bi.big(-129))), text.toHex(asn1.booleanValue(true)), text.toHex(asn1.nullValue()))
```

```text
02020080 0202ff7f 0101ff 0500
```

### `asn1.oid(dottedOrName)`

`oid(dottedOrName: string): u8[]`: an OBJECT IDENTIFIER from dotted text or a name of `OIDS`.

```aevium
import * as asn1 from internal.asn1
import * as text from internal.text
print(text.toHex(asn1.oid("1.2.840.113549.1.1.1")), text.toHex(asn1.oid("P-256")))
```

```text
06092a864886f70d010101 06082a8648ce3d030107
```

### `asn1.bitString(data, unused?)`, `asn1.octetString(data)`

A BIT STRING (`unused`: the bits of the last byte that do not count) and an OCTET STRING.

### `asn1.sequence(items)`, `asn1.set(items)`

A SEQUENCE of encoded values, and a SET OF them sorted by their encodings as DER asks.

```aevium
import * as asn1 from internal.asn1
import * as text from internal.text
print(text.toHex(asn1.sequence([asn1.intValue(1), asn1.nullValue()])), text.toHex(asn1.set([asn1.intValue(3), asn1.intValue(1)])))
```

```text
30050201010500 3106020101020103
```

### `asn1.utf8String(s)`, `asn1.printableString(s)`, `asn1.ia5String(s)`

The three string types of X.509 names and alternative names. A PrintableString takes letters,
digits, space and `'()+,-./:=?`, an IA5String ASCII; anything else is an error.

### `asn1.utcTime(ms)`, `asn1.generalizedTime(ms)`

A UTCTime (years 1950 to 2049, seconds) and a GeneralizedTime (with a fraction when the
milliseconds are not 0) of milliseconds since 1970.

```aevium
import * as asn1 from internal.asn1
import * as text from internal.text
print(text.fromBytes(asn1.utcTime(946684800000).slice(2)), text.fromBytes(asn1.generalizedTime(946684800250).slice(2)))
```

```text
000101000000Z 20000101000000.25Z
```

### `asn1.explicit(n, inner)`, `asn1.implicit(n, der)`

`explicit` puts the constructed context tag `[n]` around an encoded value; `implicit` replaces
the value's own tag with `[n]` (keeping the constructed bit), as the alternative names of a
certificate are written.

```aevium
import * as asn1 from internal.asn1
import * as text from internal.text
print(text.toHex(asn1.explicit(0, asn1.intValue(2))), text.toHex(asn1.implicit(2, asn1.ia5String("a.com"))))
```

```text
a003020102 8205612e636f6d
```

## PEM

### `asn1.pemEncode(label, der)`

`pemEncode(label: string, der: u8[]): string`: `-----BEGIN label-----`, the Base64 in lines of
64 characters and `-----END label-----`, each line ending with a line end.

```aevium
import * as asn1 from internal.asn1
print(asn1.pemEncode("TEST", [1, 2, 3]))
```

```text
-----BEGIN TEST-----
AQID
-----END TEST-----

```

### `asn1.pemDecode(s)`

`pemDecode(s: string): PemBlock[] || Error`: every block in the text, in order, as `PemBlock`s
(`label` and `der`). Text around the blocks is skipped; a broken block, and an encrypted one
(with `Proc-Type:` headers), is an error.

### `asn1.pemDer(s, label?)`

`pemDer(s: string, label: string = ""): u8[] || Error`: the bytes of the first block with this
label (any label when it is "").

```aevium
import * as asn1 from internal.asn1
const text = "junk\n" + asn1.pemEncode("A", [1]) + asn1.pemEncode("B", [2, 3])
print(asn1.pemDer(text, "B") else [], (asn1.pemDecode(text) else []).length)
```

```text
[2, 3] 2
```

## Object identifiers

### `asn1.oidName(dotted)`, `asn1.oidOf(name)`

`oidName(dotted: string): string`: the name of an object identifier in `OIDS`, or the dotted
text itself. `oidOf(name: string): string`: the dotted text of a name (an error for an unknown
one).

```aevium
import * as asn1 from internal.asn1
print(asn1.oidName("2.5.29.17"), asn1.oidOf("serverAuth"), asn1.oidName("1.2.3"))
```

```text
subjectAltName 1.3.6.1.5.5.7.3.1 1.2.3
```

`asn1.OIDS` is the table, as (name, dotted) pairs: the RSA algorithms of PKCS #1
(`rsaEncryption`, `sha256WithRSAEncryption`, `rsassaPss`, `rsaesOaep`, `mgf1`, ...), the hashes
(`sha1`, `sha256`, `sha3-256`, ...), the curves (`ecPublicKey`, `P-256`, `P-384`, `P-521`,
`secp256k1`) and ECDSA (`ecdsa-with-SHA256`, ...), `X25519`, `X448`, `Ed25519`, `Ed448`, the
parts of a name (`CN`, `C`, `O`, `OU`, `L`, `ST`, `emailAddress`, `DC`, ...), the X.509
extensions (`subjectAltName`, `basicConstraints`, `keyUsage`, `extKeyUsage`,
`authorityKeyIdentifier`, ...) and the extended key usages (`serverAuth`, `clientAuth`, ...).

## Tags

The identifier bytes of the universal types, as `node.tag` gives them: `BOOLEAN`, `INTEGER`,
`BIT_STRING`, `OCTET_STRING`, `NULL`, `OBJECT_IDENTIFIER`, `ENUMERATED`, `UTF8_STRING`,
`PRINTABLE_STRING`, `T61_STRING`, `IA5_STRING`, `UTC_TIME`, `GENERALIZED_TIME`,
`VISIBLE_STRING`, `UNIVERSAL_STRING`, `BMP_STRING`, `SEQUENCE` (0x30, with the constructed bit)
and `SET` (0x31). `Asn1Error` is the class of the errors, `PemBlock` that of a PEM block.

It is tested with encodings worked out by hand from X.690, what DER forbids and must be refused, PEM, times. The keys that
[internal.crypto](internal-crypto.md) writes with this module were compared byte for byte with
Node's.
