# internal.digest

> **In short.** The hash code that [internal.hash](internal-hash.md) and
> [internal.crypto](internal-crypto.md) share: every hash algorithm written once (SHA-1, MD5, SHA-2,
> SHA-3, SHAKE, cSHAKE, KMAC, BLAKE2, BLAKE3, RIPEMD-160), the `Hasher` that works them piece by
> piece, HMAC, HKDF, PBKDF2, and `hex`, `fromHex` and `utf8`. Written in Aevium; needs no operating
> system, so it works in freestanding programs (kernels) too.

Most programs use [internal.crypto](internal-crypto.md) (these functions and the ciphers, keys and
passwords) or [internal.hash](internal-hash.md) (checksums and the common hashes) instead: they call
this module and keep its names, so `crypto.sha256` and `digest.sha256` give the same bytes. Import
`internal.digest` directly when a program has no operating system, or when it wants hashes without
compiling the rest of `internal.crypto`. Every function here is described on the page of
`internal.crypto`, under the same name without the module prefix; the `crypto.` examples work with
`digest.` too.

```aevium
import * as digest from internal.digest
print(digest.hex(digest.sha256(digest.utf8("abc"))))
```

### `digest.hex(data)`, `digest.fromHex(s)`, `digest.utf8(s)`

The bytes as lowercase hexadecimal text; the bytes that hexadecimal text stands for (capitals work; an odd length or another character stops the program); the UTF-8 bytes of a string.

### `digest.hasher(name, size?, key?)`, `digest.digest(name, data)`, `digest.digestHex(name, s)`

A new `Hasher` for the algorithm `name` (`size` sets the output length of SHAKE and BLAKE2, `key` makes BLAKE2 and BLAKE3 a MAC); the hash of `data` in one call; the hash of the UTF-8 bytes of `s` as hexadecimal text. `ALGORITHMS` lists the names; `Hasher` has `update(data)` and `finish()`, and works piece by piece; for SHAKE and cSHAKE `squeeze(n)` reads the result as a stream (the next `n` bytes each call).

### `digest.sha224(data)`, `digest.sha256(data)`, `digest.sha384(data)`, `digest.sha512(data)`, `digest.sha512224(data)`, `digest.sha512256(data)`

The SHA-2 family (FIPS 180-4), 28, 32, 48, 64, 28 and 32 bytes.

### `digest.sha3224(data)`, `digest.sha3256(data)`, `digest.sha3384(data)`, `digest.sha3512(data)`

SHA-3 (FIPS 202), 28, 32, 48 and 64 bytes.

### `digest.shake128(data, size)`, `digest.shake256(data, size)`

The SHAKE extendable-output functions: `size` bytes of result.

### `digest.cshake128(data, size, fname?, custom?)`, `digest.cshake256(data, size, fname?, custom?)`, `digest.kmac128(key, data, size?, custom?)`, `digest.kmac256(key, data, size?, custom?)`

cSHAKE and KMAC (NIST SP 800-185): SHAKE with a function name and a customization string, and the keyed hash over it.

### `digest.blake2b(data, size?, key?)`, `digest.blake2s(data, size?, key?)`, `digest.blake3(data, size?, key?)`, `digest.blake3DeriveKey(context, material, size?)`

BLAKE2 (64 and 32 bytes by default, keyed for a MAC) and BLAKE3 (32 bytes by default, any length, keyed, and key derivation from a context text).

### `digest.sha1(data)`, `digest.md5(data)`, `digest.ripemd160(data)`

SHA-1 (20 bytes), MD5 (16 bytes) and RIPEMD-160 (20 bytes). The first two are broken for security: only for old formats and protocols.

### `digest.hmac(name, key, data)`, `digest.hmacHex(name, key, s)`, `digest.hkdfExtract(name, secret, salt)`, `digest.hkdfExpand(name, prk, info, length)`, `digest.hkdf(name, secret, salt, info, length)`, `digest.pbkdf2(name, password, salt, iterations, length)`

HMAC (RFC 2104), HKDF (RFC 5869) and PBKDF2 (RFC 8018) over any hash name.

