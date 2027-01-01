# internal.x509

> **In short.** X.509 certificates (RFC 5280), what TLS and code signing use to say whose key
> is whose: `parse` and `parsePem` read a certificate (names, validity, public key,
> extensions), `cert.verifySignature(issuer)` checks a signature, `verifyChain` checks a whole
> chain up to the roots you trust, `cert.matchesHost(host)` matches a host name, and
> `createCertificate` writes and signs a new one. Every target; the roots the operating system
> trusts come from [internal.certstore](internal-certstore.md) (native code).

> **Not reviewed.** Checked against Node's `X509Certificate` (all 146 roots of Node's bundle:
> names, serials, dates, fingerprints, keys and their own signatures) and against the Windows
> root store, but not reviewed, and not complete: nothing is fetched here (`checkOcsp` and
> `checkCrl` check an answer the caller has; [internal.tls](internal-tls.md#certificate-status)
> fetches and caches them), CRLs are only used when they come from the certificate's own issuer
> (no indirect CRLs), and there are no certificate policies (`verifyChain` refuses a certificate whose critical extensions it does not know, so
> these fail closed). Name constraints are checked for DNS names, e-mail addresses, URIs, IP
> addresses and directory names; a critical constraint of another kind fails the chain.

**On this page**: [reading](#reading-a-certificate) · [names and host names](#names-and-host-names) ·
[signatures and chains](#signatures-and-chains) · [OCSP](#ocsp) · [CRLs](#crls) ·
[making certificates](#making-certificates)

## Reading a certificate

### `x509.parse(der)`, `x509.parsePem(s, skipBroken?)`

`parse(der: u8[]): Certificate || Error`: one certificate from DER. `parsePem(s: string,
skipBroken: boolean = false): Certificate[] or Error`: every `CERTIFICATE` block of PEM text (a
chain, or a bundle of roots such as `ca-certificates.crt`); with `skipBroken`, blocks that do
not parse are left out instead of being an error. `CertError` is the class of the errors.

A `Certificate` has:

- `version` (1 to 3), `serial` (a [`Big`](internal-bigint.md)), `issuer` and `subject` (`Name`s),
  `notBefore` and `notAfter` (milliseconds since 1970, as [internal.time](internal-time.md)
  counts), `validAt(ms)`;
- `signatureAlgorithm` (`"sha256WithRSAEncryption"`, `"ecdsa-with-SHA384"`, `"rsassaPss"`,
  `"Ed25519"`, `"ML-DSA-65"`, ...), `signature`, `tbs` (the bytes the signature covers) and `der`;
- `publicKeyAlgorithm` (`"rsaEncryption"`, `"ecPublicKey"`, `"Ed25519"`, `"ML-DSA-44"`,
  `"ML-DSA-65"`, `"ML-DSA-87"`, `"ML-KEM-768"`, ...; a post-quantum key is read with
  [`crypto.pqPublicKeyDer(cert.publicKeyDer)`](internal-crypto.md#post-quantum-keys-in-files-cryptopqgeneratename-seed-cryptopqprivatekeypem-cryptopqprivatekeyderder-cryptopqpublickeypem-cryptopqpublickeyderder)), `publicKeyCurve`
  (`"P-256"`, ...), `publicKeyDer` (SubjectPublicKeyInfo), `rsaPublicKey()` and
  `ecPublicKey()` (as keys of [internal.crypto](internal-crypto.md#public-keys-rsa-ecdsa-ecdh));
- the extensions, read: `hasBasicConstraints`, `isCa`, `pathLength` (-1: none), `keyUsage`
  (names from `KEY_USAGES`: `"digitalSignature"`, `"keyCertSign"`, ...), `extendedKeyUsage`
  (`"serverAuth"`, `"clientAuth"`, ...), `dnsNames`, `ipAddresses`, `emails`, `uris`,
  `dirNames` (the subject alternative names), `permitted` and `excluded` (the name constraints
  of a CA, each a `Subtree`: `kind` is the name's tag, 1 e-mail, 2 DNS, 4 directory, 6 URI,
  7 IP; the base is `value` for text, `bytes` for an IP address and its mask, `name` for a
  directory name), `subjectKeyId`, `authorityKeyId`; and all of them as
  `extensions` (`Extension`: `oid`, `name`, `critical`, `value`);
- where to learn the certificate's status: `ocspUrls` and `caIssuerUrls` (authority
  information access), `crlPoints` and `freshestCrl` (lists of `CrlPoint`: `uris`, `dirNames`
  as DER, `partial`, `indirect`; a point named relative to the CRL issuer counts as indirect),
  and `tlsFeatures` (the TLS Feature extension, RFC 7633: a list of numbers); `cert.mustStaple()`
  says whether it holds 5 (`status_request`, "OCSP must-staple"). These four extensions are
  read when they are well formed; a broken one is skipped unless it is critical;
- `fingerprint(hash?)` (SHA-256 of the whole certificate by default), `toPem()`,
  `isSelfIssued()`.

```aevium
import * as x509 from internal.x509
const pem = `-----BEGIN CERTIFICATE-----
MIICKjCCAdCgAwIBAgICEJIwCgYIKoZIzj0EAwIwRjELMAkGA1UEBhMCVVMxFDAS
BgNVBAoMC0Fldml1bSBUZXN0MSEwHwYDVQQDDBhBZXZpdW0gVGVzdCBJbnRlcm1l
ZGlhdGUwHhcNMjUxMDE4MDAwMDAwWhcNMjYwMjE1MDAwMDAwWjAbMRkwFwYDVQQD
DBB3d3cuZXhhbXBsZS50ZXN0MHYwEAYHKoZIzj0CAQYFK4EEACIDYgAEim1NW4g9
J7u661uiPqVW5oGYalaAJKYHTk3DfinkZIzLM6QeKEU6rKvTd9FQ2oRHb781OHlx
Q7z7mV/SwCttuK1yTzc7PqyFqLfXMWvfI6vnTRCv9uA1afqNIJ1jFuO3o4G7MIG4
MA4GA1UdDwEB/wQEAwIHgDAdBgNVHSUEFjAUBggrBgEFBQcDAQYIKwYBBQUHAwIw
RwYDVR0RBEAwPoIQd3d3LmV4YW1wbGUudGVzdIISKi5hcGkuZXhhbXBsZS50ZXN0
hwTAAAIHhxAgAQ24AAAAAAAAAAAAAAABMB0GA1UdDgQWBBTYQc9q2hIFsZ/ak4ay
Aaiod1whBjAfBgNVHSMEGDAWgBRVgP6VO0rash4nCJp1Ovl3bxPuRjAKBggqhkjO
PQQDAgNIADBFAiEAsx9FafS9EeX/golHmVVzbFLRx3LPRvaakApV++xu7ocCIAts
cbqQUav+HecTWN7vpzAlBrS+/U2wP9EhfDUTWQT8
-----END CERTIFICATE-----
`
const cert = (x509.parsePem(pem) else [])[0]
print(cert.subject, "|", cert.issuer.get("CN"), "|", cert.serial)
print(cert.dnsNames, cert.ipAddresses, cert.keyUsage, cert.extendedKeyUsage)
print(cert.publicKeyAlgorithm, cert.publicKeyCurve, cert.signatureAlgorithm, cert.isCa)
```

```text
CN=www.example.test | Aevium Test Intermediate | 4242
["www.example.test", "*.api.example.test"] ["192.0.2.7", "2001:db8:0:0:0:0:0:1"] ["digitalSignature"] ["serverAuth", "clientAuth"]
ecPublicKey P-384 ecdsa-with-SHA256 false
```

## Names and host names

A `Name` has `attributes`, (type, value) pairs in the certificate's order with the short type
names of [`asn1.OIDS`](internal-asn1.md#object-identifiers) (`"CN"`, `"O"`, `"C"`, ...),
`get(type)` (the first value, or ""), `toString()` (`"C=US, O=Example, CN=example.com"`, with
`\,` for a comma in a value) and `der`.

`cert.matchesHost(host)` says whether a certificate is for a host name or an IP address
(`"www.example.com"`, `"192.0.2.7"`, `"2001:db8::1"`): one of its subject alternative names,
compared without regard to case and a trailing dot. A `*.` name stands for exactly one leftmost
label: `*.example.com` matches `a.example.com` but not `example.com` or `a.b.example.com`, and
`*.com` matches nothing. IP addresses match only IP address names. As browsers do, the
subject's CN is not used.

## Signatures and chains

### `cert.verifySignature(issuer)`

Whether the certificate's signature was made with the key of `issuer`: RSA PKCS #1 v1.5 (SHA-1
to SHA-512), RSA-PSS (with an MGF1 over the same hash), ECDSA on the four curves of
internal.crypto, Ed25519, ML-DSA-44/65/87 (FIPS 204, pure ML-DSA with an empty context, as the IETF
LAMPS document for ML-DSA in X.509 says: no parameters, not even NULL, and the issuer's key must
be of the set named). MD5 and MD2 signatures are refused. `verifyChain` takes chains with ML-DSA
roots, intermediates and leaves, alone or mixed with the others.

`cert.signatureHash()` is the hash of that signature's algorithm (`"sha256"`, `"sha384"`, ...), or `""` for
one without a hash of its own (Ed25519, ML-DSA) or one not known here: TLS channel binding
(`tls-server-end-point`, RFC 5929) hashes the certificate with it.

### `x509.verifyChain(leaf, intermediates, roots, host?, timeMs?, purpose?, refused?)`

`verifyChain(leaf: Certificate, intermediates: Certificate[], roots: Certificate[], host: string
= "", timeMs: integer = 0, purpose: string = "serverAuth", refused:
string[] = []): Certificate[] or Error`: whether
`leaf` leads, through some of `intermediates` (in any order; extras are fine), to one of the
trusted `roots`. Checked on the way: every signature; every validity period at `timeMs` (0:
now); that every issuer is a CA (basic constraints; a version 1 root is taken as one) allowed to
sign certificates (key usage `keyCertSign` when it has a key usage) whose path length constraint
the chain keeps; that the names of every certificate below a CA keep that CA's name
constraints (RFC 5280 4.2.1.10; a self-issued CA in the middle of the path is exempt, the leaf
is not); that no certificate has a critical extension this module does not know; SHA-1,
MD5 and MD2 signatures in the chain are refused (a root's own signature is not checked). The
leaf must allow `purpose` when it lists extended key usages (`""`: any), and match `host` when
it is given. The result is the chain from the leaf to its root, or a `CertError` that says what
failed. The search checks at most 100 signatures (as Go's): intermediates chosen by a peer (many
CAs of one name) cannot make it try every order of them.

Two kinds of certificates are refused wherever they stand in the chain: those that `refused` names, by their SHA-256
(lowercase hex of `cert.fingerprint()`) or by the MD5 of the bits of their public key (`x509.isRefused(cert, refused)`;
`certstore.refusedCertificates()` gives what Windows refuses), and those with a
key on the module's own list of keys whose private half everybody has: eight CAs of eMudhra, found in October 2026.

```aevium target=native
import * as x509 from internal.x509
import * as crypto from internal.crypto
import * as bi from internal.bigint
const now = 1763337600000
const day = 86400000
const caKey = crypto.ecGenerate()
const ca = x509.parse(x509.createCertificate(x509.CertificateSpec { serial: bi.big(1), subject: "CN=My CA", issuer: "CN=My CA", notBefore: now - day, notAfter: now + 365 * day, publicKey: caKey.pub.toSpkiDer(), isCa: true, keyUsage: ["keyCertSign"] }, "ecdsa-with-SHA256", (tbs: u8[]) => crypto.ecdsaSign(caKey, tbs))) else panic("ca")
const siteKey = crypto.ecGenerate()
const site = x509.parse(x509.createCertificate(x509.CertificateSpec { serial: bi.big(2), subject: "CN=app.test", issuer: "CN=My CA", notBefore: now - day, notAfter: now + 30 * day, publicKey: siteKey.pub.toSpkiDer(), dnsNames: ["app.test"] }, "ecdsa-with-SHA256", (tbs: u8[]) => crypto.ecdsaSign(caKey, tbs))) else panic("site")
print((x509.verifyChain(site, [], [ca], "app.test", now) else []).length)
switch (x509.verifyChain(site, [], [ca], "other.test", now)) {
    case chain: x509.Certificate[]:
        print("trusted")
        break
    case e: Error:
        print(e.message)
}
```

```text
2
x509: the certificate is not for `other.test` (it is for app.test)
```

### `x509.isRefused(cert, refused)`

`isRefused(c: Certificate, refused: string[]): boolean`: whether `refused` names the certificate, by its SHA-256 (hex) or by the
MD5 (hex) of the bits of its public key. `verifyChain` asks it for every certificate of a chain;
`certstore.refusedCertificates()` gives what Windows refuses.

## OCSP

### `x509.checkOcsp(response, leaf, issuer, timeMs?, nonce?)`

`checkOcsp(response: u8[], leaf: Certificate, issuer: Certificate, timeMs: integer = 0, nonce:
u8[] = []): OcspStatus || Error`:
checks a DER OCSPResponse (RFC 6960) about `leaf` at `timeMs` (0: now). It must be a successful
basic response signed by `issuer`, or by a delegated responder: a certificate in the response,
issued and signed by `issuer`, with extendedKeyUsage `OCSPSigning`, valid at that time. A
SingleResponse must have the leaf's CertID (SHA-1 or SHA-256 of the issuer's name and key, and
the leaf's serial), and thisUpdate <= time <= nextUpdate must hold, with 5 minutes of clock skew;
a response without nextUpdate is refused. With a `nonce` (the one given to `ocspRequest`), a
response that carries another nonce is refused; one without a nonce is accepted (many responders
send pre-made responses). The `OcspStatus` gives `status` ("good", "revoked" or "unknown"),
`revokedAt`, `producedAt`, `thisUpdate`, `nextUpdate`, `delegated` and `nonce` ("matched",
"absent", or "" when no nonce was asked for); anything that does not hold is an Error
(`x509: ocsp: ...`). Nothing is fetched here.

### `x509.ocspRequest(cert, issuer, nonce?)`

`ocspRequest(cert: Certificate, issuer: Certificate, nonce: u8[] = []): u8[]`: a DER OCSPRequest
for `cert` with one CertID (SHA-1 hashes of the issuer's name and key, as every responder
answers). It is not signed. A `nonce` of 1 to 32 bytes goes into a nonce extension (RFC 8954);
more than 32 bytes is a `CertError`.

### `x509.ocspTimes(response, cert, timeMs?)`

`ocspTimes(response: u8[], cert: Certificate, timeMs: integer = 0): OcspStatus || Error`: the
status and times a response gives about `cert`, matched by serial number and the issuer name
hash only, and WITHOUT checking who signed it. For a server that wants to know whether the
response it staples is still fresh and has no issuer at hand. A client uses `checkOcsp`.

## CRLs

### `x509.parseCrl(der, issuer?)`

`parseCrl(der: u8[], issuer: Certificate || null = null): Crl || Error`: a DER certificate revocation list (RFC 5280
5.1). Only the form is checked; `checkCrl` checks the rest. With `issuer`, the signature is checked first, before any
entry is read: give it for a CRL that came over the network (a forged one with millions of entries costs no more than
its hash). A `Crl` has `issuer`, `thisUpdate`, `nextUpdate`
(-1: none), `signatureAlgorithm`, `signature`, `tbs`, `der`, `revoked` (a map from a serial
number key to a `CrlEntry`: `revokedAt` and `reason`, a name of `CRL_REASONS` such as
`"keyCompromise"`, `"unspecified"` when the entry gives none), `number` (the CRL number or
null), `isDelta` and `baseNumber` (for a delta CRL, the number of the complete CRL it builds
on), the issuing distribution point (`hasIdp`, `idpUris`, `idpDirNames`, `onlyUser`, `onlyCa`,
`onlyAttribute`, `onlySomeReasons`, `indirect`) and `unknownCritical` (critical extensions this
module cannot process: such a CRL is never used). An extension that appears twice is an error.

### `x509.serialKey(serial)`

`serialKey(serial: bi.Big): string`: the key of a serial number in a CRL's `revoked` map (lowercase
hex of its bytes, two's complement as in the DER): `crl.revoked.get(x509.serialKey(cert.serial))`.

### `x509.checkCrl(crl, cert, issuer, timeMs?, delta?)`

`checkCrl(crl: Crl, cert: Certificate, issuer: Certificate, timeMs: integer = 0, delta: Crl ||
null = null): CrlStatus || Error`: the status of `cert` in the complete CRL `crl`, at `timeMs`
(0: now), for a CRL from the certificate's own issuer (RFC 5280 6.3). What must hold:

- the CRL is signed by `issuer` (an RSA key under 2048 bits is refused; the issuer's key usage,
  when it has one, must allow `cRLSign`) and names it as its issuer;
- thisUpdate <= time <= nextUpdate, with 5 minutes of skew; a CRL without nextUpdate is refused;
- it is complete (not a delta CRL), direct (not indirect), covers every reason and the kind of
  certificate (`onlyContainsCACerts`, `onlyContainsUserCerts`; attribute-only CRLs are
  refused);
- when it names a distribution point, that is one of the certificate's;
- it has no critical extension that cannot be processed (also none in an entry).

With `delta` (from the certificate's freshest-CRL point), the delta CRL is checked the same way
and must build on `crl` (its base CRL number is not above `crl`'s number, same issuer and
scope). An entry in the delta wins; `removeFromCRL` takes a certificate off the list. The
`CrlStatus` gives `status` ("good" or "revoked"; "certificateHold" counts as revoked),
`revokedAt`, `reason`, `thisUpdate`, `nextUpdate` and `usedDelta`. When something does not hold
the result is an Error (`x509: crl: ...`): such a CRL says nothing about the certificate.

## Making certificates

### `x509.createCertificate(spec, signatureAlgorithm, sign)`

`createCertificate(spec: CertificateSpec, signatureAlgorithm: string, sign: (u8[]) => u8[]):
u8[]`: a new version 3 certificate as DER, signed by `sign` (which gets the bytes to sign) under
`signatureAlgorithm` (`"ecdsa-with-SHA256"`, `"sha256WithRSAEncryption"`, `"Ed25519"`,
`"ML-DSA-44"` / `"ML-DSA-65"` / `"ML-DSA-87"` (sign with `crypto.mldsaSign(name, privateKey, tbs)`), or
`"rsassaPss"`, written with SHA-256, MGF1 over SHA-256 and a 32-byte salt: sign with
`crypto.rsaSignPss(key, tbs, "sha256", 32)`). A
`CertificateSpec` has `serial`, `subject` and `issuer` (names as text, `"C=US, O=Example,
CN=example.com"`; `\,` for a comma in a value), `notBefore`, `notAfter`, `publicKey`
(SubjectPublicKeyInfo, `key.toSpkiDer()`), and, if wanted, `isCa`, `pathLength`,
`keyUsage`, `extendedKeyUsage`, `dnsNames`, `ipAddresses`, `emails`, `uris`, `dirNames`,
`permitted` and `excluded` (name constraints as text: `"dns:.example.com"`, `"email:example.com"`,
`"uri:example.com"`, `"ip:10.0.0.0/8"`, `"dir:O=Example"`), `nameConstraintsCritical`, `issuerKeyId` (the issuer's
`subjectKeyId`, written as the authority key identifier) and `extraExtensions` (more
extensions, each an encoded `Extension` SEQUENCE). The subject key identifier is the
SHA-1 of the public key. A self-signed certificate has `issuer` = `subject` and is signed with
its own key. See the example above.

The tests are `crypto_pk_x509.av` (every target), the X.509 part of `crypto_pk_long.av`
(native code) and `crypto_pq_keys.av` (ML-DSA chains and their refusals; with OpenSSL 3.5,
`openssl verify` takes our ML-DSA chain and we take OpenSSL's) .
