# internal.crypto

> **In short.** Cryptography written in Aevium: hashes (SHA-2, SHA-3, SHAKE, BLAKE2, plus SHA-1
> and MD5; the hashes, HMAC, HKDF and PBKDF2 are written once in [internal.digest](internal-digest.md), which
[internal.hash](internal-hash.md) calls too), HMAC, HKDF, PBKDF2,
> ChaCha20-Poly1305, AES (CTR, CBC, GCM), X25519 key agreement and Ed25519
> signatures. Also password hashing (Argon2, scrypt, bcrypt), XChaCha20-Poly1305 and NaCl's
> `secretbox` and `box`, more AES modes (CCM, GCM-SIV, SIV, XTS, key wrap, CFB, OFB, ECB), more
> MACs and hashes (CMAC, KMAC, SipHash, BLAKE3, RIPEMD-160), streaming encryption and HMAC-DRBG.
> And public keys: RSA (key generation, PKCS #1 v1.5 and PSS signatures, OAEP encryption),
> ECDSA and ECDH on P-256, P-384, P-521 and secp256k1, and keys in PEM, DER and JWK. And
> post-quantum ones: ML-KEM key encapsulation (FIPS 203) and ML-DSA signatures (FIPS 204).
> Everything works on bytes
> (`u8[]`) and gives the same result on the interpreter, JS, wasm and native code.

> **Read this first.** This module was written from the specifications and is checked against
> their published test vectors (and, while it was written, against Node's `crypto` module over
> thousands of other inputs). It has **not been reviewed by cryptographers**, and **constant time
> is not promised**. Signing, decrypting and key agreement take the same steps whatever the private key is (RSA
> hides it with random numbers), but AES looks up secret bytes in tables, making or reading an RSA key
> takes a time that depends on it, the interpreter, the garbage collector and the JS engine take longer on some
> values than on others, and the compiler makes no promise about timing. So it is fine for
> checksums, file formats, talking to existing protocols, and learning. Do not rely on it yet
> where an attacker can measure how long your program takes, or where a mistake is costly.

**On this page**: [hashes](#hashes) · [the hasher](#the-hasher-piece-by-piece) ·
[HMAC and key derivation](#hmac-and-key-derivation) · [password hashing](#password-hashing) ·
[random bytes](#random-bytes) · [ChaCha20-Poly1305](#chacha20-and-poly1305) ·
[XChaCha20 and NaCl](#xchacha20-salsa20-and-nacls-boxes) · [AES](#aes) ·
[streaming encryption](#streaming-encryption) · [X25519 and Ed25519](#x25519-and-ed25519) ·
[post-quantum: ML-KEM, ML-DSA](#post-quantum-ml-kem-and-ml-dsa) ·
[public keys: RSA, ECDSA, ECDH](#public-keys-rsa-ecdsa-ecdh) · [bytes and text](#bytes-and-text) ·
[what is missing](#what-is-missing) · [speed](#speed) · [how it was checked](#how-it-was-checked)

```aevium
import * as crypto from internal.crypto
import * as random from internal.random

const key = random.bytes(32)
const nonce = random.bytes(12)
const sealed = crypto.chacha20Poly1305Seal(key, nonce, crypto.utf8("meet at noon"))
const opened = crypto.chacha20Poly1305Open(key, nonce, sealed) else []
print(sealed.length, crypto.hex(opened))
print(crypto.digestHex("sha3-256", "abc"))
```

```text
28 6d656574206174206e6f6f6e
3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532
```

Which one to use:

| Task | Use |
|---|---|
| a fingerprint of data | `sha256` (or `sha3256`, `blake2b`) |
| prove a message came from someone with the key | `hmac("sha256", key, data)`, compared with `equal` |
| turn a shared secret into keys | `hkdf` |
| store a password, check a login | `passwordHash`, `passwordVerify` (Argon2id) |
| turn a password into a key | `argon2id` (or `scrypt`, `pbkdf2` with many iterations) |
| encrypt | `xchacha20Poly1305Seal` with `random.bytes(24)` nonces, or `chacha20Poly1305Seal` / `aesGcmSeal` with a new 12-byte nonce for every message |
| encrypt a file or a stream in pieces | `cipher`, `decipher` |
| talk to libsodium or NaCl | `secretbox`, `box`, `boxSeal` |
| keys and nonces | `random.bytes` ([internal.random](internal-random.md)) |
| agree on a key with someone over an open line | `x25519`, then `hkdf` |
| sign, so that anyone with the public key can check | `ed25519Sign`, `ed25519Verify` |
| agree on a key, or sign, so that a future quantum computer cannot break it | `mlkemEncapsulate` (with X25519, as TLS does), `mldsaSign` |
| use the keys of other systems (certificates, JWTs, SSH, TLS) | `rsaSign` / `rsaVerify`, `ecdsaSign` / `ecdsaVerify`, `ecdh`, with keys from `rsaPrivateKey`, `ecPublicKey`, ... |

## Hashes

Every hash takes bytes and gives bytes. `crypto.ALGORITHMS` lists the names that `hasher`,
`digest` and `hmac` accept: `"sha224"`, `"sha256"`, `"sha384"`, `"sha512"`, `"sha512-256"`,
`"sha3-224"`, `"sha3-256"`, `"sha3-384"`, `"sha3-512"`, `"shake128"`, `"shake256"`, `"blake2b"`,
`"blake2s"`, `"sha1"`, `"md5"`, `"sha512-224"`, `"ripemd160"`, `"blake3"` (upper case and `_` for
`-` are accepted too).

### `crypto.digest(name, data)`

`digest(name: string, data: u8[]): u8[]`: the hash of `data` with the algorithm `name`.

```aevium
import * as crypto from internal.crypto
print(crypto.digest("sha256", [1, 2, 3]).length)
```

```text
32
```

### `crypto.digestHex(name, s)`

`digestHex(name: string, s: string): string`: the hash of the UTF-8 bytes of `s`, as hexadecimal
text.

```aevium
import * as crypto from internal.crypto
print(crypto.digestHex("sha512-256", "abc"))
```

```text
53048e2681941ef99b2e29b76b4c7dabe4c2d0c634fc6d46e0e2f13107e7af23
```

### `crypto.sha224(data)`, `crypto.sha256(data)`, `crypto.sha384(data)`, `crypto.sha512(data)`, `crypto.sha512256(data)`

SHA-2 (FIPS 180-4): 28, 32, 48, 64 and 32 bytes. `sha512256` is SHA-512/256, which is faster
than SHA-256 on 64-bit machines.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.sha256(crypto.utf8("abc"))), crypto.sha384([]).length)
```

```text
ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad 48
```

### `crypto.sha3224(data)`, `crypto.sha3256(data)`, `crypto.sha3384(data)`, `crypto.sha3512(data)`

SHA-3 (FIPS 202): 28, 32, 48 and 64 bytes.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.sha3256([])))
```

```text
a7ffc6f8bf1ed76651c14756a061d662f580ff4de43b49fa82d80a4b80f8434a
```

### `crypto.shake128(data, size)`, `crypto.shake256(data, size)`

SHAKE128 and SHAKE256 (FIPS 202): as many bytes as asked for (at least 1).

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.shake128([], 8)), crypto.shake256([], 1000).length)
```

```text
7f9c2ba4e88f827d 1000
```

### `crypto.blake2b(data, size?, key?)`, `crypto.blake2s(data, size?, key?)`

BLAKE2b and BLAKE2s (RFC 7693): `size` bytes (1 to 64 for BLAKE2b, default 64; 1 to 32 for
BLAKE2s, default 32). With a `key` (at most as long as the default size) the result is a MAC.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.blake2s(crypto.utf8("abc"), 16)), crypto.blake2b([], 32, [7, 7]).length)
```

```text
aa4938119b1dc7b87cbad0ffd200d0ae 32
```

### `crypto.sha1(data)`, `crypto.md5(data)`

SHA-1 (20 bytes) and MD5 (16 bytes), the implementations in [internal.digest](internal-digest.md) that [internal.hash](internal-hash.md) calls:
both are broken for security; only for old formats and protocols that require them.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.sha1(crypto.utf8("abc"))))
```

```text
a9993e364706816aba3e25717850c26c9cd0d89d
```

### `crypto.sha512224(data)`

SHA-512/224 (FIPS 180-4): SHA-512 with other start values, cut to 28 bytes.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.sha512224(crypto.utf8("abc"))))
```

```text
4634270f707b6a54daae7530460842e20e37ed265ceee9a43e8924aa
```

### `crypto.ripemd160(data)`

RIPEMD-160: 20 bytes, for Bitcoin addresses (`ripemd160(sha256(publicKey))`) and old PGP keys.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.ripemd160(crypto.utf8("abc"))))
```

```text
8eb208f7e05d987a9b044a8e98c6b087f15a0bfc
```

### `crypto.blake3(data, size?, key?)`

`blake3(data: u8[], size: integer = 32, key: u8[] = []): u8[]`: BLAKE3, `size` bytes (any number:
it is an extendable output, the first 32 bytes are the usual hash), keyed with a 32-byte `key`
(then a MAC). `hasher("blake3", size, key)` works piece by piece.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.blake3([])), crypto.blake3([], 100).length)
```

```text
af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262 100
```

### `crypto.blake3DeriveKey(context, material, size?)`

`blake3DeriveKey(context: string, material: u8[], size: integer = 32): u8[]`: BLAKE3's key
derivation: `size` bytes of key from `material` for the purpose `context`, a fixed text unique to
the application and the use (`"myapp 2026-11-17 session keys"`). Different contexts give
unrelated keys.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const secret = random.bytes(32)
print(crypto.equal(crypto.blake3DeriveKey("app v1 files", secret), crypto.blake3DeriveKey("app v1 mail", secret)))
```

```text
false
```

## The hasher: piece by piece

### `crypto.hasher(name, size?, key?)`

`hasher(name: string, size: integer = 0, key: u8[] = []): Hasher`: starts a hash to which data
is given in pieces, for data that does not fit in memory or arrives bit by bit. `size` sets the
length of SHAKE and BLAKE2 results (0: the usual one), `key` makes BLAKE2 keyed. An unknown name
is an error.

A `Hasher` has:

- `h.update(data: u8[])`: adds bytes;
- `h.finish(): u8[]`: the hash of everything added. A hasher gives one result; `update` or
  `finish` after it is an error;
- `h.copy(): Hasher`: an independent hasher in the same state, to hash several messages that
  start the same;
- `h.squeeze(n: integer): u8[]`: SHAKE128, SHAKE256 and cSHAKE only: the next `n` bytes of the
  result, read as a stream of any length (an "extendable-output function"). The first call
  ends the message; each call goes on where the last stopped, so `squeeze(5)` then
  `squeeze(200)` gives the 205 bytes of one result. `update` and `finish` are errors after it,
  and so is `squeeze` on a hash with a result of one size;
- `h.algorithm`, `h.size` (bytes of the result) and `h.block` (bytes per block, what HMAC uses).

```aevium
import * as crypto from internal.crypto
const h = crypto.hasher("sha256")
h.update(crypto.utf8("a"))
h.update(crypto.utf8("bc"))
print(crypto.hex(h.finish()))
```

```text
ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
```

SHA-1 and MD5 work piece by piece like the SHA-2 hashes (`hasher("sha1")`, `hasher("md5")`).

## HMAC and key derivation

### `crypto.hmac(name, key, data)`

`hmac(name: string, key: u8[], data: u8[]): u8[]`: the HMAC (RFC 2104) of `data` with `key`,
over any hash of the list except SHAKE: a tag that only someone who knows the key can make.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.hmac("sha512", crypto.utf8("Jefe"), crypto.utf8("what do ya want for nothing?"))).slice(0, 32))
```

```text
164b7a7bfcf819e2e395fbe73b56e0a3
```

### `crypto.hmacHex(name, key, s)`

`hmacHex(name: string, key: string, s: string): string`: with a text key over text, as
hexadecimal text.

```aevium
import * as crypto from internal.crypto
print(crypto.hmacHex("sha256", "Jefe", "what do ya want for nothing?"))
```

```text
5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843
```

### `crypto.kmac128(key, data, size?, custom?)`, `crypto.kmac256(key, data, size?, custom?)`

`kmac128(key: u8[], data: u8[], size: integer = 32, custom: u8[] = []): u8[]` and
`kmac256(key: u8[], data: u8[], size: integer = 64, custom: u8[] = []): u8[]` (NIST SP 800-185):
the MACs of SHA-3, with a key of any length (at least 16 or 32 bytes), any output size and an
optional customization string that separates uses.

```aevium
import * as crypto from internal.crypto
const key = crypto.fromHex("404142434445464748494a4b4c4d4e4f505152535455565758595a5b5c5d5e5f")
print(crypto.hex(crypto.kmac128(key, [0, 1, 2, 3])))
```

```text
e5780b0d3ea6f7d3a429c5706aa43a00fadbd7d49628839e3187243f456ee14e
```

### `crypto.cshake128(data, size, fname?, custom?)`, `crypto.cshake256(data, size, fname?, custom?)`

`cshake128(data: u8[], size: integer, fname: u8[] = [], custom: u8[] = []): u8[]` and the same for
`cshake256` (NIST SP 800-185): SHAKE with a function name (for NIST's own functions; leave it
empty) and a customization string; `size` bytes. With both empty they are SHAKE128 and SHAKE256.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.cshake128([0, 1, 2, 3], 32, [], crypto.utf8("Email Signature"))).slice(0, 16))
```

```text
c1c36925b6409a04
```

### `crypto.siphash(key, data, size?)`

`siphash(key: u8[], data: u8[], size: integer = 8): u8[]`: SipHash-2-4, an 8-byte (or, with
`size` 16, 16-byte) MAC with a 16-byte key: fast on short inputs, made for hash tables that an
attacker should not be able to fill with collisions (with a random key per table or program).

```aevium
import * as crypto from internal.crypto
const key = crypto.fromHex("000102030405060708090a0b0c0d0e0f")
print(crypto.hex(crypto.siphash(key, [])))
```

```text
310e0edd47db6f72
```

AES-CMAC is with the AES modes ([`aesCmac`](#cryptoaescmackey-data)). Keyed BLAKE2 and BLAKE3
are MACs too: `blake2b(data, 32, key)`, `blake3(data, 32, key)`.

### `crypto.equal(a, b)`

`equal(a: u8[], b: u8[]): boolean`: whether two byte arrays are the same. Use it to compare tags:
it looks at every byte even after the first difference, so the time it takes does not tell where
the difference is (arrays of different lengths are unequal at once: lengths are not secret). As
said at the top, the compiler and the runtimes make no promise about timing; this only avoids
the obvious leak of `==` stopping early.

```aevium
import * as crypto from internal.crypto
print(crypto.equal([1, 2, 3], [1, 2, 3]), crypto.equal([1, 2, 3], [1, 2, 4]))
```

```text
true false
```

### `crypto.hkdf(name, secret, salt, info, length)`

`hkdf(name: string, secret: u8[], salt: u8[], info: u8[], length: integer): u8[]`: HKDF (RFC
5869): `length` bytes of key from a secret (such as the result of `x25519`), a `salt` (may be
empty) and `info`, which says what the key is for (different `info`, unrelated keys). At most 255
times the hash size.

```aevium
import * as crypto from internal.crypto
const k = crypto.hkdf("sha256", crypto.utf8("shared secret"), [], crypto.utf8("file key"), 32)
print(k.length)
```

```text
32
```

### `crypto.hkdfExtract(name, secret, salt)`, `crypto.hkdfExpand(name, prk, info, length)`

The two steps of `hkdf`, for protocols (such as TLS 1.3) that use them separately: `extract`
gives a pseudorandom key the size of the hash, `expand` stretches it.

```aevium
import * as crypto from internal.crypto
const prk = crypto.hkdfExtract("sha256", crypto.utf8("secret"), [])
print(prk.length, crypto.hkdfExpand("sha256", prk, [], 100).length)
```

```text
32 100
```

### `crypto.pbkdf2(name, password, salt, iterations, length)`

`pbkdf2(name: string, password: u8[], salt: u8[], iterations: integer, length: integer): u8[]`:
PBKDF2 (RFC 8018) with HMAC over `name`: `length` bytes of key from a password. The salt should
be random (16 bytes) and stored with the result; the more iterations, the slower each guess
(today's advice for SHA-256 is 600000, which takes seconds here: see [speed](#speed)).

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.pbkdf2("sha1", crypto.utf8("password"), crypto.utf8("salt"), 2, 20)))
```

```text
ea6c014dc72d6f8ccd1ed92ace1d41f0d8de8957
```

## Password hashing

A password hash is made slow and memory-hungry on purpose, so that someone who steals the stored
hashes needs a long time for each guess. Store the string from `passwordHash`, check a login with
`passwordVerify`. All of these are **slow on the interpreter** (hundreds of times slower than
native code: a `passwordHash` with the default cost takes about a second natively, minutes on
the interpreter): use native code (`--target native`) for programs that hash passwords, or the JS
target. See [speed](#speed).

### `crypto.passwordHash(password, memory?, iterations?, lanes?)`

`passwordHash(password: string, memory: integer = 19456, iterations: integer = 2, lanes: integer = 1): string`:
Argon2id over the UTF-8 bytes of `password`, with a new random 16-byte salt, as a PHC string
(`$argon2id$v=19$m=19456,t=2,p=1$<salt>$<hash>`, base64 without padding) that holds the cost and
the salt, so that `passwordVerify` needs nothing else. The default cost is OWASP's
recommendation (19 MiB of memory, 2 passes, 1 lane: about 0.9 s natively here); raise it when the
machine allows, and use `passwordNeedsRehash` to upgrade old hashes at login.

```aevium
import * as crypto from internal.crypto
const stored = crypto.passwordHash("correct horse", 64, 1)   // a tiny cost for this example
print(stored.slice(0, 28), stored.length)
```

```text
$argon2id$v=19$m=64,t=1,p=1$ 94
```

### `crypto.passwordVerify(password, encoded, maxMemory?, maxCost?)`

`passwordVerify(password: string, encoded: string, maxMemory: integer = 262144, maxCost: integer = 16): boolean`: whether `password` is the one the
stored string was made from. It takes Argon2 PHC strings (`$argon2id$`, `$argon2i$`, `$argon2d$`,
version 19, from this module or any other library) and bcrypt strings (`$2a$`, `$2b$`, `$2y$`);
anything else is `false`. The hashes are compared with `equal`. The cost comes from the stored
string, so it has ceilings, and a string above them is an `Error` before any work is done: more than
`maxMemory` KiB of memory (256 MiB), more passes than fill 8 times `maxMemory` in all, or a bcrypt cost above
`maxCost`. Within the ceilings a check can still take many seconds of a processor: a service that
takes hashes from elsewhere (an import) should pass ceilings near the cost it uses itself.

```aevium
import * as crypto from internal.crypto
const stored = crypto.passwordHash("correct horse", 64, 1)
print(crypto.passwordVerify("correct horse", stored), crypto.passwordVerify("correct horsf", stored))
```

```text
true false
```

### `crypto.passwordNeedsRehash(encoded, memory?, iterations?, lanes?)`

`passwordNeedsRehash(encoded: string, memory: integer = 19456, iterations: integer = 2, lanes: integer = 1): boolean`:
whether a stored hash is not Argon2id or costs less than the given cost (by default
`passwordHash`'s). After a successful `passwordVerify`, hash the password again and store the
new string.

```aevium
import * as crypto from internal.crypto
const old = crypto.passwordHash("pw", 64, 1)
print(crypto.passwordNeedsRehash(old), crypto.passwordNeedsRehash(old, 64, 1, 1))
```

```text
true false
```

### `crypto.argon2id(password, salt, memory, iterations, lanes?, length?, secret?, ad?)`

`argon2id(password: u8[], salt: u8[], memory: integer, iterations: integer, lanes: integer = 1, length: integer = 32, secret: u8[] = [], ad: u8[] = []): u8[]`:
Argon2id (RFC 9106), the raw function under `passwordHash`, also a key derivation function:
`length` bytes (at least 4) from a password and a salt (at least 8 bytes; 16 random ones),
using `memory` KiB (at least 8 per lane), `iterations` passes over it and `lanes` lanes. The
lanes are computed one after another here (no threads), but they change the result, so they must
match the other side. `secret` is a key kept apart from the stored hashes (a "pepper"), `ad`
associated data.

```aevium
import * as crypto from internal.crypto
const key = crypto.argon2id(crypto.utf8("password"), crypto.utf8("somesalt"), 64, 2, 1, 16)
print(crypto.hex(key))
```

```text
0a96a163decc356a36bb21964238e2e2
```

### `crypto.argon2i(password, salt, memory, iterations, lanes?, length?, secret?, ad?)`, `crypto.argon2d(password, salt, memory, iterations, lanes?, length?, secret?, ad?)`

The other two types, with the same parameters. Argon2i reads memory in an order that does not
depend on the password (no timing leak, weaker against graphics cards); Argon2d in an order that
does (strongest against graphics cards, but for places where nobody can measure timing, such as
proof of work). Argon2id mixes both and is the one to use for passwords.

```aevium
import * as crypto from internal.crypto
print(crypto.argon2i(crypto.utf8("pw"), crypto.utf8("saltsalt"), 8, 1).length, crypto.argon2d(crypto.utf8("pw"), crypto.utf8("saltsalt"), 8, 1, 1, 64).length)
```

```text
32 64
```

### `crypto.scrypt(password, salt, n, r, p, length)`

`scrypt(password: u8[], salt: u8[], n: integer, r: integer, p: integer, length: integer): u8[]`
(RFC 7914): `length` bytes of key from a password and a salt, with the cost `n` (a power of 2;
2^14 = 16384 with `r` = 8 and `p` = 1 is the usual choice, 16 MiB of memory: about 0.6 s natively
here), the block size `r` and the parallelism `p` (computed one after another). The same as
Node's `crypto.scrypt` and Python's `hashlib.scrypt`.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.scrypt(crypto.utf8("pw"), crypto.utf8("salt"), 16, 1, 1, 16)))
```

```text
086be1ce38ba574b6133f2c1cfafecb7
```

### `crypto.bcrypt(password, cost?, salt?)`

`bcrypt(password: string, cost: integer = 12, salt: u8[] = []): string`: the bcrypt hash string
(`$2b$12$` and 53 characters: 60 in all) of `password` with 2^cost rounds (4 to 31) and a 16-byte
salt (random when empty, which is what you want). Only the first 72 bytes of the password count.
For systems that already store bcrypt; new ones should use `passwordHash`.

```aevium
import * as crypto from internal.crypto
const stored = crypto.bcrypt("hunter2", 4)
print(stored.slice(0, 7), stored.length)
```

```text
$2b$04$ 60
```

### `crypto.bcryptVerify(password, encoded, maxCost?)`

`bcryptVerify(password: string, encoded: string, maxCost: integer = 16): boolean`: whether `password` is the one a
bcrypt string (`$2a$`, `$2b$` or `$2y$`) was made from; a string that is not bcrypt gives `false`,
and one that asks for a cost above `maxCost` is an `Error` before any work (each step doubles the time).
(`passwordVerify` calls it for bcrypt strings.)

```aevium
import * as crypto from internal.crypto
print(crypto.bcryptVerify("U*U", "$2a$05$CCCCCCCCCCCCCCCCCCCCC.E5YPO9kmyuRGyh0XouQYb4YMJKvyOeW"))
```

```text
true
```

## Random bytes

Keys, nonces and salts come from [internal.random](internal-random.md): `random.bytes(32)`. It asks the operating
system's cryptographic generator on every target and stops the program when that gives nothing; there is
no weaker generator behind it. A number in a range is `random.int(low, high)`, a big one
`random.bigBelow(bound)`. This module has no functions of its own for it.

```aevium
import * as random from internal.random
print(random.bytes(16).length)
```

```text
16
```

### `crypto.hmacDrbg(seed, nonce?, personalization?, name?)`

`hmacDrbg(seed: u8[], nonce: u8[] = [], personalization: u8[] = [], name: string = "sha256"): HmacDrbg`
(NIST SP 800-90A): a deterministic random bit generator: from the same seed it gives the same
bytes on every target, which tests, simulations, procedural content and deterministic nonces
need. The seed should hold at least 32 bytes of entropy when the output must be unpredictable.
An `HmacDrbg` has:

- `d.generate(n: integer, additional: u8[] = []): u8[]`: the next `n` bytes, with optional
  additional input mixed in first;
- `d.reseed(entropy: u8[], additional: u8[] = [])`: mixes in new entropy.

```aevium
import * as crypto from internal.crypto
const a = crypto.hmacDrbg(crypto.utf8("seed for the level generator"))
const b = crypto.hmacDrbg(crypto.utf8("seed for the level generator"))
print(crypto.equal(a.generate(16), b.generate(16)), a.generate(100).length)
```

```text
true 100
```

### `crypto.wipe(data)`

`wipe(data: u8[])`: overwrites the array with zeros in place, for a key or password that is no
longer needed. It clears this array only: copies made before (by `slice`, `concat`, `utf8`, a
function that kept one, or the garbage collector moving the array in memory) may still hold the
bytes, and a string a password came from cannot be wiped at all. It narrows the window; it does
not close it.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(4)
crypto.wipe(key)
print(key)
```

```text
[0, 0, 0, 0]
```

## ChaCha20 and Poly1305

Authenticated encryption: the result carries a 16-byte tag, and opening checks it before
decrypting anything. Both sides need the same 32-byte key; each message needs its own 12-byte
nonce, which need not be secret (send it along) but must **never** repeat with the same key. With
random nonces, change the key before about 2^32 messages.

### `crypto.chacha20Poly1305Seal(key, nonce, plaintext, aad?)`

`chacha20Poly1305Seal(key: u8[], nonce: u8[], plaintext: u8[], aad: u8[] = []): u8[]`
(RFC 8439): the ciphertext followed by the tag (16 bytes longer than the plaintext). The tag also
covers `aad`, data that travels in the clear (a header, a file name) but must not be changed.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const sealed = crypto.chacha20Poly1305Seal(random.bytes(32), random.bytes(12), crypto.utf8("hi"))
print(sealed.length)
```

```text
18
```

### `crypto.chacha20Poly1305Open(key, nonce, sealed, aad?)`

`chacha20Poly1305Open(key: u8[], nonce: u8[], sealed: u8[], aad: u8[] = []): u8[] || Error`: the
plaintext, or an error when the tag does not match (the message was changed, or the key, nonce or
`aad` differ). On an error nothing is decrypted. See [errors as values](errors.md#errors-as-values-t--error).

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(32)
const nonce = random.bytes(12)
const sealed = crypto.chacha20Poly1305Seal(key, nonce, crypto.utf8("hi"), crypto.utf8("v1"))
switch (crypto.chacha20Poly1305Open(key, nonce, sealed, crypto.utf8("v2"))) {
    case p: u8[]:
        print("opened", p)
        break
    case e: Error:
        print(e.message)
}
```

```text
crypto: the tag does not match (the message was changed, or the key, nonce or aad is wrong)
```

### `crypto.chacha20(key, nonce, data, counter?)`

`chacha20(key: u8[], nonce: u8[], data: u8[], counter: integer = 0): u8[]`: the bare ChaCha20
stream cipher: `data` XORed with the key stream from block `counter`. The same call encrypts and
decrypts. There is no tag, so changes go unnoticed: only for protocols that add their own.

```aevium
import * as crypto from internal.crypto
const key = crypto.fromHex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f")
print(crypto.hex(crypto.chacha20(key, crypto.fromHex("000000090000004a00000000"), [0, 0, 0, 0], 1)))
```

```text
10f1e7e4
```

### `crypto.poly1305(key, data)`

`poly1305(key: u8[], data: u8[]): u8[]`: the 16-byte Poly1305 tag (RFC 8439) with a 32-byte
**one-time** key: two messages tagged with the same key give the key away.

```aevium
import * as crypto from internal.crypto
const key = crypto.fromHex("85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b")
print(crypto.hex(crypto.poly1305(key, crypto.utf8("Cryptographic Forum Research Group"))))
```

```text
a8061dc1305136c6c22b8baf0c0127a9
```

## XChaCha20, Salsa20 and NaCl's boxes

The 24-byte nonce of XChaCha20 and XSalsa20 is long enough to be chosen at random for every
message (`random.bytes(24)`) without counting how many were sent. `secretbox` and `box` are the
formats of NaCl and libsodium (`crypto_secretbox_easy`, `crypto_box_easy`, `crypto_box_seal`):
byte for byte the same, so they open what libsodium, TweetNaCl, PyNaCl and Go's
`x/crypto/nacl` make, and the other way round. Note their layout: the 16-byte tag comes
**before** the ciphertext (in the AEADs above it comes after).

### `crypto.xchacha20Poly1305Seal(key, nonce, plaintext, aad?)`, `crypto.xchacha20Poly1305Open(key, nonce, sealed, aad?)`

`xchacha20Poly1305Seal(key: u8[], nonce: u8[], plaintext: u8[], aad: u8[] = []): u8[]` and
`xchacha20Poly1305Open(key: u8[], nonce: u8[], sealed: u8[], aad: u8[] = []): u8[] || Error`
(draft-irtf-cfrg-xchacha, libsodium's `crypto_aead_xchacha20poly1305_ietf`): ChaCha20-Poly1305
with a 32-byte key and a 24-byte nonce; the ciphertext with the 16-byte tag after it.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(32)
const nonce = random.bytes(24)
const sealed = crypto.xchacha20Poly1305Seal(key, nonce, crypto.utf8("hi"), crypto.utf8("v1"))
print(sealed.length, crypto.xchacha20Poly1305Open(key, nonce, sealed, crypto.utf8("v1")) else [])
```

```text
18 [104, 105]
```

### `crypto.xchacha20(key, nonce, data, counter?)`

`xchacha20(key: u8[], nonce: u8[], data: u8[], counter: integer = 0): u8[]`: the bare stream
cipher with a 24-byte nonce, from block `counter`. No tag.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.xchacha20(crypto.fromHex("808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f"), crypto.fromHex("404142434445464748494a4b4c4d4e4f5051525354555658"), [0, 0, 0, 0])))
```

```text
1131ce9a
```

### `crypto.hchacha20(key, input)`, `crypto.hsalsa20(key, input)`

`hchacha20(key: u8[], input: u8[]): u8[]` and `hsalsa20(key: u8[], input: u8[]): u8[]`: 32 bytes
from a 32-byte key and 16 bytes of input, the first step of XChaCha20 and XSalsa20 (and, with
16 zero bytes, how NaCl turns an X25519 secret into a key).

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.hsalsa20(crypto.fromHex("4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742"), crypto.fromHex("00000000000000000000000000000000"))).slice(0, 16))
```

```text
1b27556473e985d4
```

### `crypto.secretbox(key, nonce, message)`, `crypto.secretboxOpen(key, nonce, boxed)`

`secretbox(key: u8[], nonce: u8[], message: u8[]): u8[]`: XSalsa20-Poly1305 with a 32-byte key and
a 24-byte nonce: the 16-byte tag, then the ciphertext. `secretboxOpen(key: u8[], nonce: u8[],
boxed: u8[]): u8[] or Error`: the message, or an error when the tag does not match.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(32)
const nonce = random.bytes(24)
const boxed = crypto.secretbox(key, nonce, crypto.utf8("hi"))
print(boxed.length, crypto.secretboxOpen(key, nonce, boxed) else [])
```

```text
18 [104, 105]
```

### `crypto.boxKeypair()`

`boxKeypair(): (u8[], u8[])`: a new key pair for `box`, as (public key, private key), 32 bytes
each. They are X25519 keys: `x25519PublicKey(private)` gives the public half again.

```aevium
import * as crypto from internal.crypto
const (publicKey, privateKey) = crypto.boxKeypair()
print(crypto.equal(crypto.x25519PublicKey(privateKey), publicKey))
```

```text
true
```

### `crypto.box(theirPublic, myPrivate, nonce, message)`, `crypto.boxOpen(theirPublic, myPrivate, nonce, boxed)`

`box(theirPublic: u8[], myPrivate: u8[], nonce: u8[], message: u8[]): u8[]`: `message` encrypted
from me to the owner of `theirPublic` (X25519, then XSalsa20-Poly1305), the tag first. They open
it with `boxOpen(theirPublic: u8[], myPrivate: u8[], nonce: u8[], boxed: u8[]): u8[] || Error`,
passing my public key and their private key; a box that opens also proves it was made with my
key. The 24-byte nonce must not repeat between the same two keys; random ones are fine. A public
key of small order is refused (an error from `box`, an `Error` value from `boxOpen`).

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const (alicePub, alicePriv) = crypto.boxKeypair()
const (bobPub, bobPriv) = crypto.boxKeypair()
const nonce = random.bytes(24)
const boxed = crypto.box(bobPub, alicePriv, nonce, crypto.utf8("hi bob"))
print(crypto.boxOpen(alicePub, bobPriv, nonce, boxed) else [])
```

```text
[104, 105, 32, 98, 111, 98]
```

### `crypto.boxSharedKey(theirPublic, myPrivate)`

`boxSharedKey(theirPublic: u8[], myPrivate: u8[]): u8[]` (libsodium's `crypto_box_beforenm`):
the 32-byte key `box` uses between the two keys; worked out once, it goes to `secretbox` for every
message, which is faster than `box` each time.

```aevium
import * as crypto from internal.crypto
const (aPub, aPriv) = crypto.boxKeypair()
const (bPub, bPriv) = crypto.boxKeypair()
print(crypto.equal(crypto.boxSharedKey(bPub, aPriv), crypto.boxSharedKey(aPub, bPriv)))
```

```text
true
```

### `crypto.boxSeal(theirPublic, message)`, `crypto.boxSealOpen(myPublic, myPrivate, sealed)`

`boxSeal(theirPublic: u8[], message: u8[]): u8[]`: a sealed box (libsodium's
`crypto_box_seal`): a message for the owner of `theirPublic` from nobody in particular. A new
key pair is made for each message; its public key is the first 32 bytes, and the nonce is
BLAKE2b-192 of the two public keys, so the result is 48 bytes longer than the message.
`boxSealOpen(myPublic: u8[], myPrivate: u8[], sealed: u8[]): u8[] || Error` opens it.

```aevium
import * as crypto from internal.crypto
const (pub, priv) = crypto.boxKeypair()
const sealed = crypto.boxSeal(pub, crypto.utf8("anonymous tip"))
print(sealed.length, crypto.boxSealOpen(pub, priv, sealed) else [])
```

```text
61 [97, 110, 111, 110, 121, 109, 111, 117, 115, 32, 116, 105, 112]
```

### `crypto.xsalsa20(key, nonce, data, counter?)`, `crypto.salsa20(key, nonce, data, counter?)`

`xsalsa20(key: u8[], nonce: u8[], data: u8[], counter: integer = 0): u8[]` (32-byte key, 24-byte
nonce) and `salsa20(key: u8[], nonce: u8[], data: u8[], counter: integer = 0): u8[]` (Salsa20/20,
32-byte or 16-byte key, 8-byte nonce, 64-bit block counter): the bare stream ciphers, for
protocols that need them. No tag.

```aevium
import * as crypto from internal.crypto
const key = crypto.fromHex("1b27556473e985d462cd51197a9a46c76009549eac6474f206c4ee0844f68389")
print(crypto.hex(crypto.xsalsa20(key, crypto.fromHex("69696ee955b62b73cd62bda875fc73d68219e0036b7a0b37"), [0, 0, 0, 0])))
```

```text
eea6a725
```

## AES

AES (FIPS 197) with a 16, 24 or 32-byte key (AES-128, AES-192, AES-256).

### `crypto.aesGcmSeal(key, nonce, plaintext, aad?)`

`aesGcmSeal(key: u8[], nonce: u8[], plaintext: u8[], aad: u8[] = []): u8[]` (NIST SP 800-38D):
the ciphertext followed by a 16-byte tag. The nonce is usually 12 bytes (other lengths work) and
must never repeat with the same key.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.aesGcmSeal(crypto.fromHex("00000000000000000000000000000000"), crypto.fromHex("000000000000000000000000"), [])))
```

```text
58e2fccefa7e3061367f1d57a4e7455a
```

### `crypto.aesGcmOpen(key, nonce, sealed, aad?)`

`aesGcmOpen(key: u8[], nonce: u8[], sealed: u8[], aad: u8[] = []): u8[] || Error`: the plaintext,
or an error when the tag does not match; then nothing is decrypted.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(16)
const sealed = crypto.aesGcmSeal(key, [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], crypto.utf8("hi"))
print(crypto.aesGcmOpen(key, [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], sealed) else [])
```

```text
[104, 105]
```

### `crypto.aesCtr(key, iv, data)`

`aesCtr(key: u8[], iv: u8[], data: u8[]): u8[]` (NIST SP 800-38A): `data` XORed with the
encrypted counter blocks starting at the 16-byte `iv`, counted up as one 128-bit big-endian
number. The same call encrypts and decrypts. No tag: prefer `aesGcmSeal`.

```aevium
import * as crypto from internal.crypto
const key = crypto.fromHex("2b7e151628aed2a6abf7158809cf4f3c")
print(crypto.hex(crypto.aesCtr(key, crypto.fromHex("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff"), crypto.fromHex("6bc1bee22e409f96"))))
```

```text
874d6191b620e326
```

### `crypto.aesCbcEncrypt(key, iv, plaintext)`

`aesCbcEncrypt(key: u8[], iv: u8[], plaintext: u8[]): u8[]`: AES in CBC mode with PKCS#7
padding (1 to 16 bytes added, so the result is a whole number of 16-byte blocks). The 16-byte
`iv` must be unpredictable and new for each message. For formats that need CBC; it has no tag.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
print(crypto.aesCbcEncrypt(random.bytes(16), random.bytes(16), crypto.utf8("sixteen bytes!!!")).length)
```

```text
32
```

### `crypto.aesCbcDecrypt(key, iv, ciphertext)`

`aesCbcDecrypt(key: u8[], iv: u8[], ciphertext: u8[]): u8[] || Error`: the plaintext, or an error
when the length or the padding is wrong. Without a tag, a changed ciphertext mostly decrypts to
garbage rather than an error; and a program that tells others whether the padding was right
lets them decrypt messages (a *padding oracle*). Check a MAC (`hmac`) over the ciphertext first.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(16)
const iv = random.bytes(16)
print(crypto.aesCbcDecrypt(key, iv, crypto.aesCbcEncrypt(key, iv, [1, 2, 3])) else [])
```

```text
[1, 2, 3]
```

### `crypto.aesCcmSeal(key, nonce, plaintext, aad?, tagLength?)`, `crypto.aesCcmOpen(key, nonce, sealed, aad?, tagLength?)`

`aesCcmSeal(key: u8[], nonce: u8[], plaintext: u8[], aad: u8[] = [], tagLength: integer = 16): u8[]`
and `aesCcmOpen(key: u8[], nonce: u8[], sealed: u8[], aad: u8[] = [], tagLength: integer = 16): u8[] || Error`
(RFC 3610, NIST SP 800-38C): AES-CCM, the AEAD of Bluetooth, Zigbee, 802.15.4 and TLS's CCM
suites. The nonce is 7 to 13 bytes (13 is usual; a shorter nonce allows longer messages), the
tag 4 to 16 bytes (even); both sides must use the same `tagLength`.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(16)
const nonce = random.bytes(13)
const sealed = crypto.aesCcmSeal(key, nonce, crypto.utf8("hi"), [], 8)
print(sealed.length, crypto.aesCcmOpen(key, nonce, sealed, [], 8) else [])
```

```text
10 [104, 105]
```

### `crypto.aesGcmSivSeal(key, nonce, plaintext, aad?)`, `crypto.aesGcmSivOpen(key, nonce, sealed, aad?)`

`aesGcmSivSeal(key: u8[], nonce: u8[], plaintext: u8[], aad: u8[] = []): u8[]` and
`aesGcmSivOpen(key: u8[], nonce: u8[], sealed: u8[], aad: u8[] = []): u8[] || Error` (RFC 8452):
like AES-GCM (16 or 32-byte key, 12-byte nonce, the tag after the ciphertext), but resistant to
nonce misuse: a repeated nonce only reveals whether two messages were equal, where with GCM it
gives away the authentication key.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.aesGcmSivSeal(crypto.fromHex("01000000000000000000000000000000"), crypto.fromHex("030000000000000000000000"), [])))
```

```text
dc20e2d83f25705bb49e439eca56de25
```

### `crypto.aesSivSeal(key, plaintext, ad?)`, `crypto.aesSivOpen(key, sealed, ad?)`

`aesSivSeal(key: u8[], plaintext: u8[], ad: u8[][] = []): u8[]` and
`aesSivOpen(key: u8[], sealed: u8[], ad: u8[][] = []): u8[] || Error` (RFC 5297): AES-SIV, the
16-byte synthetic IV followed by the ciphertext, with a 32, 48 or 64-byte key (two AES keys) and
a list of associated data strings (each one counts separately). With a nonce among them it is a
nonce-misuse-resistant AEAD; without, it is deterministic: the same input gives the same output,
which is what wrapping keys and making searchable encrypted indexes want.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(32)
const a = crypto.aesSivSeal(key, crypto.utf8("same"), [crypto.utf8("header")])
print(crypto.equal(a, crypto.aesSivSeal(key, crypto.utf8("same"), [crypto.utf8("header")])), crypto.aesSivOpen(key, a, [crypto.utf8("header")]) else [])
```

```text
true [115, 97, 109, 101]
```

### `crypto.aesXtsEncrypt(key, tweak, data)`, `crypto.aesXtsDecrypt(key, tweak, data)`

`aesXtsEncrypt(key: u8[], tweak: u8[], data: u8[]): u8[]` and `aesXtsDecrypt(key: u8[], tweak:
u8[], data: u8[]): u8[]` (IEEE 1619, NIST SP 800-38E): AES-XTS, the mode of disk and file-system
encryption, with a 32 or 64-byte key (two AES keys) and a 16-byte tweak, usually the sector number
as a little-endian number. The data is 16 bytes or more (ciphertext stealing for a partial last
block) and keeps its length; there is no tag.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(64)
const sector: u8[] = [7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
const c = crypto.aesXtsEncrypt(key, sector, crypto.utf8("twenty bytes of data"))
print(c.length, crypto.aesXtsDecrypt(key, sector, c).length)
```

```text
20 20
```

### `crypto.aesKeyWrap(kek, keyData)`, `crypto.aesKeyUnwrap(kek, wrapped)`

`aesKeyWrap(kek: u8[], keyData: u8[]): u8[]` and `aesKeyUnwrap(kek: u8[], wrapped: u8[]): u8[] || Error`
(RFC 3394, NIST SP 800-38F "KW", Node's `id-aes128-wrap`): a key (16 bytes or more, a multiple of
8) encrypted with a key-encryption key, 8 bytes longer, with an integrity check that unwrapping
tests.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.aesKeyWrap(crypto.fromHex("000102030405060708090a0b0c0d0e0f"), crypto.fromHex("00112233445566778899aabbccddeeff"))))
```

```text
1fa68b0a8112b447aef34bd8fb5a7b829d3e862371d2cfe5
```

### `crypto.aesKeyWrapPad(kek, keyData)`, `crypto.aesKeyUnwrapPad(kek, wrapped)`

`aesKeyWrapPad(kek: u8[], keyData: u8[]): u8[]` and `aesKeyUnwrapPad(kek: u8[], wrapped: u8[]): u8[] || Error`
(RFC 5649, "KWP", Node's `id-aes128-wrap-pad`): the same for key data of any length from 1 byte.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const kek = random.bytes(32)
print(crypto.aesKeyUnwrapPad(kek, crypto.aesKeyWrapPad(kek, [1, 2, 3])) else [])
```

```text
[1, 2, 3]
```

### `crypto.aesCfbEncrypt(key, iv, plaintext, segment?)`, `crypto.aesCfbDecrypt(key, iv, ciphertext, segment?)`

`aesCfbEncrypt(key: u8[], iv: u8[], plaintext: u8[], segment: integer = 128): u8[]` and
`aesCfbDecrypt(key: u8[], iv: u8[], ciphertext: u8[], segment: integer = 128): u8[]` (NIST SP
800-38A): CFB with 16-byte segments (`aes-128-cfb`) or, with `segment` 8, 1-byte segments
(`aes-128-cfb8`). Any length, no padding, no tag.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(16)
const iv = random.bytes(16)
print(crypto.aesCfbDecrypt(key, iv, crypto.aesCfbEncrypt(key, iv, [1, 2, 3], 8), 8))
```

```text
[1, 2, 3]
```

### `crypto.aesOfb(key, iv, data)`

`aesOfb(key: u8[], iv: u8[], data: u8[]): u8[]` (NIST SP 800-38A): OFB, `data` XORed with the IV
encrypted again and again. The same call encrypts and decrypts. No tag.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.aesOfb(crypto.fromHex("2b7e151628aed2a6abf7158809cf4f3c"), crypto.fromHex("000102030405060708090a0b0c0d0e0f"), crypto.fromHex("6bc1bee22e409f96"))))
```

```text
3b3fd92eb72dad20
```

### `crypto.aesEcbEncrypt(key, plaintext)`, `crypto.aesEcbDecrypt(key, ciphertext)`

`aesEcbEncrypt(key: u8[], plaintext: u8[]): u8[]` and `aesEcbDecrypt(key: u8[], ciphertext: u8[]): u8[] || Error`:
ECB with PKCS#7 padding (as Node's `aes-128-ecb`): each block encrypted on its own.

> **Warning.** ECB is not a way to encrypt data: equal 16-byte blocks give equal ciphertext
> blocks, so the patterns of the data show through (the well-known picture of a penguin), and
> blocks can be cut, swapped and replayed unnoticed. It is here for formats that require it;
> anything new should use an AEAD (`aesGcmSeal`, `xchacha20Poly1305Seal`).

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(16)
const twice = crypto.aesEcbEncrypt(key, crypto.utf8("sixteen bytes!!!sixteen bytes!!!"))
print(crypto.equal(twice.slice(0, 16), twice.slice(16, 32)))
```

```text
true
```

### `crypto.aesCmac(key, data)`

`aesCmac(key: u8[], data: u8[]): u8[]` (RFC 4493, NIST SP 800-38B): the 16-byte AES-CMAC of
`data` with a 16, 24 or 32-byte key, a MAC used by IPsec, 802.11, Bluetooth and EMV. Compare tags
with `equal`.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.aesCmac(crypto.fromHex("2b7e151628aed2a6abf7158809cf4f3c"), [])))
```

```text
bb1d6929e95937287fa37d129b756746
```

### `crypto.aes(key)`

`aes(key: u8[]): Aes`: the block cipher itself, with its round keys worked out, for modes this
module does not have. An `Aes` has `encryptBlock(block: u8[]): u8[]` and
`decryptBlock(block: u8[]): u8[]` for one 16-byte block.

```aevium
import * as crypto from internal.crypto
const a = crypto.aes(crypto.fromHex("000102030405060708090a0b0c0d0e0f"))
print(crypto.hex(a.encryptBlock(crypto.fromHex("00112233445566778899aabbccddeeff"))))
```

```text
69c4e0d86a7b0430d8cdb78070b4c55a
```

## Streaming encryption

For data that comes in pieces or does not fit in memory (files, network streams), a `Cipher`
encrypts piece by piece and a `Decipher` decrypts. Every piece's output, followed by what
`finish` gives, is exactly what the one-call function gives (`aesGcmSeal`,
`chacha20Poly1305Seal`, `aesCbcEncrypt`, `aesCtr`, ...), so the two can be mixed: seal in
one call, open in pieces, or the other way round.

### `crypto.cipher(name, key, iv, aad?)`

`cipher(name: string, key: u8[], iv: u8[], aad: u8[] = []): Cipher`: an encryption for `name`:
`"aes-ctr"`, `"aes-ofb"`, `"aes-cbc"` (16-byte IV; CBC with PKCS#7 padding), `"aes-gcm"` (12-byte
nonce), `"chacha20"`, `"chacha20-poly1305"` (12-byte nonce), `"xchacha20"`,
`"xchacha20-poly1305"` (24-byte nonce). AES takes a 16, 24 or 32-byte key, the others 32 bytes;
`aad` is for the AEADs. A `Cipher` has:

- `c.update(data: u8[]): u8[]`: the ciphertext of this piece (CBC gives whole blocks only and
  keeps the rest for later);
- `c.finish(): u8[]`: the end: CBC's last block with the padding, or the 16-byte tag of an AEAD
  (nothing for the stream ciphers). The cipher cannot be used after it.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(32)
const nonce = random.bytes(12)
const c = crypto.cipher("chacha20-poly1305", key, nonce)
const sealed = c.update(crypto.utf8("hello ")).concat(c.update(crypto.utf8("world"))).concat(c.finish())
print(crypto.chacha20Poly1305Open(key, nonce, sealed) else [])
```

```text
[104, 101, 108, 108, 111, 32, 119, 111, 114, 108, 100]
```

### `crypto.decipher(name, key, iv, aad?)`

`decipher(name: string, key: u8[], iv: u8[], aad: u8[] = []): Decipher`: the decryption for the
same names. A `Decipher` has `d.update(data: u8[]): u8[]` and `d.finish(): u8[] || Error`. For an
AEAD, give it the ciphertext with the tag at the end, as `seal` and `Cipher` make it: it keeps
the last 16 bytes it was given back as the tag and checks them in `finish`, which is an error
when they do not match; for CBC, `finish` removes the padding (an error when it is wrong).

> **Careful.** The plaintext that `update` gives has not been checked yet: only a `finish` without
> an error says the message is authentic. Do not act on the pieces (run them, show them, store
> them as trusted) before that; when that is hard, open the whole message with the one-call
> function instead.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(16)
const nonce = random.bytes(12)
const sealed = crypto.aesGcmSeal(key, nonce, crypto.utf8("in pieces"))
const d = crypto.decipher("aes-gcm", key, nonce)
const first = d.update(sealed.slice(0, 5))
const rest = d.update(sealed.slice(5, sealed.length))
switch (d.finish()) {
    case tail: u8[]:
        print(first.concat(rest).concat(tail).length, "bytes, authentic")
        break
    case e: Error:
        print(e.message)
}
```

```text
9 bytes, authentic
```

## X25519 and Ed25519

Public-key cryptography on Curve25519. A private key is 32 random bytes (`random.bytes(32)`);
its public key, also 32 bytes, can be given to anyone.

Numbers modulo 2^255 - 19 are kept as 16 pieces ("limbs") of 16 bits in ordinary `integer`s, as
in TweetNaCl: every product and sum stays below 2^44, so the arithmetic is exact on every target,
including JS, where whole numbers are exact only up to 2^53.

### `crypto.x25519(privateKey, publicKey)`

`x25519(privateKey: u8[], publicKey: u8[]): u8[]` (RFC 7748): the 32-byte shared secret of my
private key and the other side's public key; both sides get the same bytes. Pass it through
`hkdf` to make keys. A result of all zeros means the other side sent a bad public key; protocols
such as TLS ask to check for it.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const a = random.bytes(32)
const b = random.bytes(32)
print(crypto.equal(crypto.x25519(a, crypto.x25519PublicKey(b)), crypto.x25519(b, crypto.x25519PublicKey(a))))
```

```text
true
```

### `crypto.x25519PublicKey(privateKey)`

`x25519PublicKey(privateKey: u8[]): u8[]`: the public key to send to the other side.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.x25519PublicKey(crypto.fromHex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a"))))
```

```text
8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a
```

### `crypto.ed25519PublicKey(privateKey)`

`ed25519PublicKey(privateKey: u8[]): u8[]` (RFC 8032): the 32-byte public key that checks the
signatures of a 32-byte private key.

```aevium
import * as crypto from internal.crypto
print(crypto.hex(crypto.ed25519PublicKey(crypto.fromHex("9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60"))))
```

```text
d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a
```

### `crypto.ed25519Sign(privateKey, message)`

`ed25519Sign(privateKey: u8[], message: u8[]): u8[]`: the 64-byte signature. Signing the same
message with the same key always gives the same signature.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
print(crypto.ed25519Sign(random.bytes(32), crypto.utf8("hello")).length)
```

```text
64
```

### `crypto.ed25519Verify(publicKey, message, signature)`

`ed25519Verify(publicKey: u8[], message: u8[], signature: u8[]): boolean`: whether the signature
was made with the private key of `publicKey` over exactly this message. Wrong lengths, a public
key that is not a point of the curve, and a signature whose second half is not below the group
order are all `false`.

```aevium
import * as crypto from internal.crypto
import * as random from internal.random
const key = random.bytes(32)
const sig = crypto.ed25519Sign(key, crypto.utf8("pay 10"))
print(crypto.ed25519Verify(crypto.ed25519PublicKey(key), crypto.utf8("pay 10"), sig), crypto.ed25519Verify(crypto.ed25519PublicKey(key), crypto.utf8("pay 99"), sig))
```

```text
true false
```

## Post-quantum: ML-KEM and ML-DSA

Key agreement and signatures that are believed to stay safe against a large quantum computer,
which would break X25519, Ed25519, RSA and ECDSA: ML-KEM (FIPS 203, the former Kyber) and
ML-DSA (FIPS 204, the former Dilithium), written from the two standards and checked against
NIST's known-answer tests and OpenSSL 3.5 (see [how it was checked](#how-it-was-checked)).
Keys, ciphertexts and signatures are plain bytes in the layouts of the standards, the same bytes
OpenSSL, BoringSSL and Go use.

| Parameter set | Security category | Sizes in bytes |
|---|---|---|
| `"ML-KEM-512"` | 1 (like AES-128) | encapsulation key 800, decapsulation key 1632, ciphertext 768 |
| `"ML-KEM-768"` (default) | 3 (like AES-192) | 1184, 2400, 1088 |
| `"ML-KEM-1024"` | 5 (like AES-256) | 1568, 3168, 1568 |
| `"ML-DSA-44"` | 2 | public key 1312, private key 2560, signature 2420 |
| `"ML-DSA-65"` (default) | 3 | 1952, 4032, 3309 |
| `"ML-DSA-87"` | 5 | 2592, 4896, 4627 |

The shared key of ML-KEM is always 32 bytes. TLS uses ML-KEM-768 together with X25519 (the
hybrid group X25519MLKEM768, the first group of [internal.tls](internal-tls.md#post-quantum-key-exchange-and-signatures)
by default), so that the connection stays safe while either one holds.

What is done about timing: in decapsulation no secret value chooses a branch or a table entry,
there is no division of a secret number (the "KyberSlash" leak of the first Kyber code: the
division of Compress is a multiplication here), and the check of the ciphertext picks the key
with a mask. Signing repeats an unknown number of times, as FIPS 204 allows. The language makes
no promise about timing (the interpreter, the garbage collector and the JS engine take longer
on some values), so the warning at the top of this page holds here too.

### `crypto.mlkemGenerate(name?, seed?)`

`mlkemGenerate(name: string = "ML-KEM-768", seed: u8[] = []): (u8[], u8[])`: a new key pair,
`(encapsulationKey, decapsulationKey)`. Give the encapsulation key to the other side; keep the
decapsulation key secret. The pair comes from 64 random bytes, or from `seed` (64 bytes: d then z
of FIPS 203 ML-KEM.KeyGen_internal; OpenSSL's `hexseed`), which makes the same pair again: a
64-byte seed is the short way to store a decapsulation key.

```aevium
import * as crypto from internal.crypto
const (ek, dk) = crypto.mlkemGenerate("ML-KEM-768")
print(ek.length, dk.length)
const seed = crypto.fromHex("00".repeat(64))
const (ek2, dk2) = crypto.mlkemGenerate("ML-KEM-512", seed)
print(crypto.hex(crypto.sha256(ek2)).slice(0, 16), crypto.equal(dk2, crypto.mlkemGenerate("ML-KEM-512", seed).1))
```

```text
1184 2400
52b46f0597ac5cb1 true
```

### `crypto.mlkemEncapsulate(name, encapsulationKey, message?)`

`mlkemEncapsulate(name: string, encapsulationKey: u8[], message: u8[] = []): (u8[], u8[]) || Error`:
`(ciphertext, sharedKey)` for the other side's encapsulation key. Send the ciphertext; the other
side's `mlkemDecapsulate` gives it the same 32-byte shared key, from which `hkdf` makes keys. An
encapsulation key of the wrong length or holding a number not below q = 3329 (the check of FIPS
203 section 7.2) is an error. `message` is only for known-answer tests: the 32 bytes m that are
otherwise random (as they must be).

```aevium
import * as crypto from internal.crypto
const (ek, dk) = crypto.mlkemGenerate()
const (ciphertext, key) = crypto.mlkemEncapsulate("ML-KEM-768", ek) else ([], [])
const theirs = crypto.mlkemDecapsulate("ML-KEM-768", dk, ciphertext) else []
print(ciphertext.length, key.length, crypto.equal(key, theirs))
print(crypto.mlkemEncapsulate("ML-KEM-768", ek.slice(0, 100)) else ([], []))
```

```text
1088 32 true
([], [])
```

### `crypto.mlkemDecapsulate(name, decapsulationKey, ciphertext)`

`mlkemDecapsulate(name: string, decapsulationKey: u8[], ciphertext: u8[]): u8[] || Error`: the
32-byte shared key of a ciphertext made for my encapsulation key. A changed or forged ciphertext
is **not** an error: it gives another key that looks random ("implicit rejection"), so the two
sides simply do not agree and the protocol fails at its next step without telling an attacker
why. Errors are only for wrong lengths and for a decapsulation key whose stored hash of the
encapsulation key does not match (the checks of FIPS 203 section 7.3).

```aevium
import * as crypto from internal.crypto
const (ek, dk) = crypto.mlkemGenerate("ML-KEM-512")
const (c, key) = crypto.mlkemEncapsulate("ML-KEM-512", ek) else ([], [])
c[0] = c[0] ^ 1
const other = crypto.mlkemDecapsulate("ML-KEM-512", dk, c) else []
print(other.length, crypto.equal(key, other))
switch (crypto.mlkemDecapsulate("ML-KEM-512", dk, c.slice(1))) {
    case k: u8[]:
        print("a key")
        break
    case e: Error:
        print(e.message)
}
```

```text
32 false
crypto.mlkemDecapsulate: an ML-KEM-512 ciphertext is 768 bytes, not 767
```

### `crypto.mldsaGenerate(name?, seed?)`

`mldsaGenerate(name: string = "ML-DSA-65", seed: u8[] = []): (u8[], u8[])`: a new signing key
pair, `(publicKey, privateKey)`, from 32 random bytes or from `seed` (32 bytes: xi of FIPS 204
ML-DSA.KeyGen_internal; OpenSSL's `hexseed`), which makes the same pair again.

```aevium
import * as crypto from internal.crypto
const (pk, sk) = crypto.mldsaGenerate("ML-DSA-44", crypto.fromHex("00".repeat(32)))
print(pk.length, sk.length, crypto.hex(pk.slice(0, 8)))
```

```text
1312 2560 ba71f9f64e11baeb
```

### `crypto.mldsaSign(name, privateKey, message, context?, hash?, rnd?)`

`mldsaSign(name: string, privateKey: u8[], message: u8[], context: u8[] = [], hash: string = "", rnd: u8[] = []): u8[]`:
the signature of `message` (FIPS 204 ML-DSA.Sign). `context` (0 to 255 bytes) separates the uses
of one key: a signature made with one context does not check with another. With `hash` (a name
of `ALGORITHMS`: the SHA-2 and SHA-3 hashes, `"shake128"`, `"shake256"`) it is HashML-DSA: the
message is hashed and the hash signed, with the hash's name inside the signed bytes; the
default `""` is pure ML-DSA (what OpenSSL, X.509 and TLS use). `rnd` empty signs "hedged", with
32 fresh random bytes, so two signatures of one message differ; 32 given bytes are used as they
are, and 32 zero bytes are FIPS 204's deterministic variant. A private key of the wrong length or
a context over 255 bytes is an error.

```aevium
import * as crypto from internal.crypto
const (pk, sk) = crypto.mldsaGenerate("ML-DSA-44")
const message = crypto.utf8("pay 10")
const sig = crypto.mldsaSign("ML-DSA-44", sk, message, crypto.utf8("invoices"))
print(sig.length, crypto.mldsaVerify("ML-DSA-44", pk, message, sig, crypto.utf8("invoices")), crypto.mldsaVerify("ML-DSA-44", pk, message, sig))
```

```text
2420 true false
```

### `crypto.mldsaVerify(name, publicKey, message, signature, context?, hash?)`

`mldsaVerify(name: string, publicKey: u8[], message: u8[], signature: u8[], context: u8[] = [], hash: string = ""): boolean`:
whether `signature` was made by the private key of `publicKey` over exactly this message, with
this context and (for HashML-DSA) this hash. Wrong lengths, a malformed hint part, a context
over 255 bytes and a changed message, signature or key are all `false`.

```aevium
import * as crypto from internal.crypto
const (pk, sk) = crypto.mldsaGenerate("ML-DSA-44")
const sig = crypto.mldsaSign("ML-DSA-44", sk, crypto.utf8("pay 10"), [], "sha256")
print(crypto.mldsaVerify("ML-DSA-44", pk, crypto.utf8("pay 10"), sig, [], "sha256"), crypto.mldsaVerify("ML-DSA-44", pk, crypto.utf8("pay 99"), sig, [], "sha256"), crypto.mldsaVerify("ML-DSA-44", pk, crypto.utf8("pay 10"), sig.slice(1)))
```

```text
true false false
```

### `crypto.mldsaSignMu(name, privateKey, mu, rnd?)`, `crypto.mldsaVerifyMu(name, publicKey, mu, signature)`

`mldsaSignMu(name: string, privateKey: u8[], mu: u8[], rnd: u8[] = []): u8[]` and
`mldsaVerifyMu(name: string, publicKey: u8[], mu: u8[], signature: u8[]): boolean`: sign and check
the 64-byte message representative mu made outside ("external mu" of FIPS 204):
mu = SHAKE256(tr || M', 64) with tr = SHAKE256(publicKey, 64) and M' = 0, the context's length, the
context, the message (pure ML-DSA). A hasher makes mu piece by piece, for a message too large to
hold or one that is hashed where the key is not; the signature is the same as `mldsaSign` makes
of the whole message.

```aevium
import * as crypto from internal.crypto
const (pk, sk) = crypto.mldsaGenerate("ML-DSA-44")
const h = crypto.hasher("shake256", 64)
h.update(crypto.shake256(pk, 64))
h.update([0, 0])
h.update(crypto.utf8("a long "))
h.update(crypto.utf8("message"))
const mu = h.finish()
const sig = crypto.mldsaSignMu("ML-DSA-44", sk, mu)
print(crypto.mldsaVerify("ML-DSA-44", pk, crypto.utf8("a long message"), sig), crypto.mldsaVerifyMu("ML-DSA-44", pk, mu, sig))
```

```text
true true
```

### Post-quantum keys in files: `crypto.pqGenerate(name, seed?)`, `crypto.pqPrivateKey(pem)`, `crypto.pqPrivateKeyDer(der)`, `crypto.pqPublicKey(pem)`, `crypto.pqPublicKeyDer(der)`

`pqGenerate(name: string, seed: u8[] = []): PqPrivateKey` makes a key pair of any of the six sets
(from `seed`: 64 bytes d || z for ML-KEM, 32 bytes xi for ML-DSA; else random).
`pqPrivateKey(pem: string): PqPrivateKey || Error` and `pqPrivateKeyDer(der)` read a PKCS #8
private key (`PRIVATE KEY`); `pqPublicKey(pem: string): PqPublicKey || Error` and
`pqPublicKeyDer(der)` read a SubjectPublicKeyInfo (`PUBLIC KEY`). The encodings are those of the
IETF LAMPS documents for ML-DSA and ML-KEM in X.509, which OpenSSL 3.5 reads and writes: the
algorithm identifier is the set's OID with no parameters, the public key is the raw FIPS bytes, and
the private key is one of three forms:

| form | what is stored | |
|---|---|---|
| `"seed"` | the 32- or 64-byte seed (`[0]`) | smallest; every reader can check it |
| `"expanded"` | the FIPS private / decapsulation key | for keys made without a seed |
| `"both"` (the default, as OpenSSL writes) | the seed and the expanded key | |

A `PqPrivateKey` has `name`, `seed` (empty when it was read in the expanded form only),
`privateKey` (the expanded key, what `mldsaSign` and `mlkemDecapsulate` take), `publicKey`,
`pub()` (a `PqPublicKey`: `name`, `key`, `toSpkiDer()`, `toPem()`), `toDer(form?)` and
`toPem(form?)`. Reading checks everything that can be checked: no parameters, the lengths, a
"both" key whose expanded part is the seed's, an expanded ML-KEM key that holds the hash of its
encapsulation key and only numbers below q (FIPS 203 7.2, 7.3), an expanded ML-DSA key whose s1 and
s2 are in range and whose t0 and tr are those of its rho, s1 and s2 (the key is made again), and a
public key `[1]` (OneAsymmetricKey) that is the key's own. ML-DSA certificates are
[internal.x509](internal-x509.md)'s; ML-DSA certificates in TLS 1.3 are [internal.tls](internal-tls.md)'s.

```aevium
import * as crypto from internal.crypto
const seed: u8[] = []
for (const i of 0..32) {
    seed.push(u8(i))
}
const key = crypto.pqGenerate("ML-DSA-44", seed)
const pem = key.toPem("seed")
print(pem.trimEnd())
const back = crypto.pqPrivateKey(pem) else panic("read")
const pub = crypto.pqPublicKey(key.pub().toPem()) else panic("read")
const sig = crypto.mldsaSign(back.name, back.privateKey, crypto.utf8("hello"))
print(back.name, crypto.mldsaVerify(pub.name, pub.key, crypto.utf8("hello"), sig), back.toDer("expanded").length, back.toDer().length)
```

```text
-----BEGIN PRIVATE KEY-----
MDQCAQAwCwYJYIZIAWUDBAMRBCKAIAABAgMEBQYHCAkKCwwNDg8QERITFBUWFxgZ
GhscHR4f
-----END PRIVATE KEY-----
ML-DSA-44 true 2588 2626
```

(The same text as `openssl genpkey -algorithm ML-DSA-44 -pkeyopt hexseed:000102...1f` with
`openssl pkey -provparam ml-dsa.output_formats=seed-only`.)

## Public keys: RSA, ECDSA, ECDH

RSA and the elliptic curves P-256, P-384, P-521 and secp256k1: what certificates, TLS, JWTs,
SSH and most other systems use. Keys are objects (`RsaPrivateKey`, `RsaPublicKey`,
`EcPrivateKey`, `EcPublicKey`) that are read from and written to PEM, DER and JWK. The numbers
are [internal.bigint](internal-bigint.md)'s `Big`, the formats are written with
[internal.asn1](internal-asn1.md), and the engine is [internal.pubkey](internal-pubkey.md).

> **Slower and leakier than the rest.** RSA key generation takes seconds and an RSA-2048
> signature about a tenth of a second on native code (see [speed](#speed)); on the interpreter
> they take minutes, so the examples that use a private key run on native code. RSA key
> generation and signing, and ECDSA signing, take a time that depends on the secret numbers.
> Signing checks its result with the public key (a wrong result would give the key away).

Which one to use: for a new system, `ed25519Sign` and `x25519` above are simpler and faster.
`ecdsaSign` with P-256 is what TLS, WebAuthn and JWT (`ES256`) use most; `rsaSign` is what
most certificates carry and what older systems expect (`RS256`), `rsaSignPss` the newer RSA
signature (`PS256`, TLS 1.3); `rsaEncrypt` only for systems that ask for RSA-OAEP.

### RSA keys

`RsaPublicKey` has `n`, `e` (as `Big`s), `bits` and `size` (bytes of a signature), and writes
itself with `toPem(format?)` (`"spki"`, the default, as `PUBLIC KEY`, or `"pkcs1"` as `RSA
PUBLIC KEY`), `toSpkiDer()`, `toPkcs1Der()` and `toJwk()`. `RsaPrivateKey` also has `d`,
`primeP`, `primeQ`, `dp`, `dq`, `qinv`, gives its `publicKey()`, and writes itself with
`toPem(format?)` (`"pkcs8"`, the default, as `PRIVATE KEY`, or `"pkcs1"` as `RSA PRIVATE KEY`;
not encrypted: keep it secret), `toPkcs8Der()`, `toPkcs1Der()` and `toJwk()`.

### `crypto.rsaGenerate(bits?, e?)`

`rsaGenerate(bits: integer = 2048, e: integer = 65537): RsaPrivateKey`: a new key from two
random primes (1024 to 16384 bits; 2048 or more for real use, 3072 for use past 2030). Seconds
on native code for 2048 bits, longer for more.

```aevium target=native
import * as crypto from internal.crypto
const key = crypto.rsaGenerate(2048)
print(key.bits, key.size, key.e, key.toPem().startsWith("-----BEGIN PRIVATE KEY-----"))
```

```text
2048 256 65537 true
```

### `crypto.rsaSign(key, message, hash?)`, `crypto.rsaVerify(key, message, signature, hash?)`

`rsaSign(key: RsaPrivateKey, message: u8[], hash: string = "sha256"): u8[]`: the PKCS #1 v1.5
signature (RFC 8017, 8.2), `key.size` bytes; the same key and message always give the same
signature. `rsaVerify(key: RsaPublicKey, message: u8[], signature: u8[], hash: string =
"sha256"): boolean`: whether it is valid (a wrong length is `false`).

```aevium target=native
import * as crypto from internal.crypto
const key = crypto.rsaGenerate(2048)
const sig = crypto.rsaSign(key, crypto.utf8("pay 10"))
print(sig.length, crypto.rsaVerify(key.publicKey(), crypto.utf8("pay 10"), sig), crypto.rsaVerify(key.publicKey(), crypto.utf8("pay 99"), sig))
```

```text
256 true false
```

### `crypto.rsaSignPss(key, message, hash?, saltLength?)`, `crypto.rsaVerifyPss(key, message, signature, hash?, saltLength?)`

RSA-PSS (RFC 8017, 8.1, with MGF1 over the same hash): a random salt of `saltLength` bytes (-1:
as long as the hash, or as much as the key allows), so each signature is different.
`rsaVerifyPss` accepts any salt length unless `saltLength` says one.

```aevium target=native
import * as crypto from internal.crypto
const key = crypto.rsaGenerate(2048)
const sig = crypto.rsaSignPss(key, crypto.utf8("hi"), "sha384")
print(crypto.rsaVerifyPss(key.publicKey(), crypto.utf8("hi"), sig, "sha384"), crypto.rsaVerifyPss(key.publicKey(), crypto.utf8("hi"), sig, "sha384", 20))
```

```text
true false
```

### `crypto.rsaEncrypt(key, message, hash?, label?)`, `crypto.rsaDecrypt(key, ciphertext, hash?, label?)`

RSA-OAEP (RFC 8017, 7.1, with MGF1 over the same hash; Node's default hash is SHA-1, pass
`"sha1"` to read what it writes by default). At most `key.size - 2 * hash size - 2` bytes: 190
with RSA-2048 and SHA-256; for more, encrypt a random key for `aesGcmSeal`. `rsaDecrypt`
gives an error that only says it failed.

```aevium target=native
import * as crypto from internal.crypto
const key = crypto.rsaGenerate(2048)
const ct = crypto.rsaEncrypt(key.publicKey(), crypto.utf8("secret"))
print(ct.length, crypto.rsaDecrypt(key, ct) else [], crypto.rsaDecrypt(key, ct, "sha256", crypto.utf8("other label")) else [])
```

```text
256 [115, 101, 99, 114, 101, 116] []
```

### `crypto.rsaPublicKey(pemOrJwk)`, `crypto.rsaPrivateKey(pemOrJwk)`

`rsaPublicKey(pemOrJwk: string): RsaPublicKey || Error` reads a `PUBLIC KEY` or `RSA PUBLIC
KEY` PEM block, or a JWK (text that starts with `{`); `rsaPrivateKey(pemOrJwk: string):
RsaPrivateKey or Error` a `PRIVATE KEY` or `RSA PRIVATE KEY` block, or a JWK with the private
parts. Encrypted PEM is not read yet.

```aevium
import * as crypto from internal.crypto
// (a 512-bit key made by Node, short enough for this page; real keys have 2048 bits or more)
const pem = "-----BEGIN PUBLIC KEY-----\nMFwwDQYJKoZIhvcNAQEBBQADSwAwSAJBALImQJmtPlfHWIEPcheVi3TWgkOlu2Ke\nrPyopPUnm3snqI/evRryCN++1iZDyUJgqM7ToatvWVOteFIp3c3wrRECAwEAAQ==\n-----END PUBLIC KEY-----\n"
const key = crypto.rsaPublicKey(pem) else panic("not a key")
print(key.bits, key.e, (crypto.rsaPublicKey("{\"kty\":\"RSA\"}") else null) == null)
```

```text
512 65537 true
```

### `crypto.rsaPublicKeyDer(der)`, `crypto.rsaPrivateKeyDer(der)`

The same from DER: SubjectPublicKeyInfo or PKCS #1 for a public key, PKCS #8 or PKCS #1 for a
private one.

### Elliptic curves

A `Curve` (`crypto.ecCurve(name)`) has the curve's numbers: `name`, `prime`, `a`, `b`, `gx`,
`gy`, `n`, `size` (bytes of a coordinate) and `scalarSize` (bytes of a private key, and of r
and s). `EcPublicKey` has `curve`, `x` and `y`, checked to be a point of the curve when it is
made, and writes itself with `toBytes(compressed?)` (SEC 1: `04 || x || y`, or `02`/`03 || x`),
`toPem()`, `toSpkiDer()` and `toJwk()`. `EcPrivateKey` has `curve`, `d` and its public key
`pub` (also `publicKey()`), and writes itself with `toBytes()`, `toPem(format?)` (`"pkcs8"`,
the default, or `"sec1"` as `EC PRIVATE KEY`), `toPkcs8Der()`, `toSec1Der()` and `toJwk()`.

### `crypto.ecCurve(name)`

`ecCurve(name: string): Curve`: `"P-256"`, `"P-384"`, `"P-521"` or `"secp256k1"` (also
`"secp256r1"`, `"prime256v1"`, `"secp384r1"`, `"secp521r1"`).

```aevium
import * as crypto from internal.crypto
const c = crypto.ecCurve("prime256v1")
print(c.name, c.size, c.n.toHex())
```

```text
P-256 32 ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551
```

### `crypto.ecGenerate(curve?)`

`ecGenerate(curve: string = "P-256"): EcPrivateKey`: a new random key.

```aevium target=native
import * as crypto from internal.crypto
const key = crypto.ecGenerate("P-384")
print(key.toBytes().length, key.pub.toBytes().length, key.pub.toBytes(true).length)
```

```text
48 97 49
```

### `crypto.ecPrivateKeyFromBytes(curve, bytes)`, `crypto.ecPublicKeyFromBytes(curve, bytes)`

`ecPrivateKeyFromBytes(curve: string, bytes: u8[]): EcPrivateKey || Error`: the key whose
number is these big-endian bytes (`scalarSize` of them, from 1 to n - 1).
`ecPublicKeyFromBytes(curve: string, bytes: u8[]): EcPublicKey || Error`: a SEC 1 point,
uncompressed or compressed; a point that is not on the curve is an error.

```aevium
import * as crypto from internal.crypto
const g = crypto.ecPublicKeyFromBytes("secp256k1", crypto.fromHex("0279be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798")) else panic("not a point")
print(g.y.toHex(), (crypto.ecPublicKeyFromBytes("P-256", [4, 1, 2]) else null) == null)
```

```text
483ada7726a3c4655da4fbfc0e1108a8fd17b448a68554199c47d08ffb10d4b8 true
```

### `crypto.ecPublicKey(pemOrJwk)`, `crypto.ecPrivateKey(pemOrJwk)`, `crypto.ecPublicKeyDer(der)`, `crypto.ecPrivateKeyDer(der)`

Keys from a `PUBLIC KEY`, `PRIVATE KEY` or `EC PRIVATE KEY` PEM block or a JWK
(`{"kty":"EC","crv":"P-256",...}`), and from DER (SubjectPublicKeyInfo; PKCS #8 or SEC 1).

```aevium
import * as crypto from internal.crypto
const jwk = "{\"kty\":\"EC\",\"x\":\"YP7UuiVanTHJYet0xjVtaMBJuJI7Yfps5mliLmDyn7Y\",\"y\":\"eQP-EAi4vJmkGunpVii8ZPLxsgwtfp9Rd6PClNRGIpk\",\"crv\":\"P-256\"}"
const key = crypto.ecPublicKey(jwk) else panic("not a key")
print(key.curve.name, crypto.hex(key.toBytes(true)))
```

```text
P-256 0360fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6
```

### `crypto.ecdsaSign(key, message, hash?, format?)`, `crypto.ecdsaVerify(key, message, signature, hash?, format?)`

`ecdsaSign(key: EcPrivateKey, message: u8[], hash: string = "", format: string = "der"): u8[]`:
an ECDSA signature (FIPS 186-5) with the deterministic nonce of RFC 6979, so the same key and
message always give the same signature. `hash` "" is the curve's usual one (SHA-256 for P-256
and secp256k1, SHA-384 for P-384, SHA-512 for P-521). `format` is `"der"` (X.509, TLS) or
`"raw"` (r and s side by side, as JWS and WebCrypto write them). `ecdsaVerify` says whether a
signature is valid: a wrong length or form, or r or s not from 1 to n - 1, is `false`.

```aevium target=native
import * as crypto from internal.crypto
const key = crypto.ecGenerate()
const sig = crypto.ecdsaSign(key, crypto.utf8("hello"), "", "raw")
print(sig.length, crypto.ecdsaVerify(key.pub, crypto.utf8("hello"), sig, "", "raw"), sig == crypto.ecdsaSign(key, crypto.utf8("hello"), "", "raw"))
```

```text
64 true true
```

### `crypto.ecdh(privateKey, publicKey)`

`ecdh(privateKey: EcPrivateKey, publicKey: EcPublicKey): u8[] || Error`: the shared secret of
my private key and the other side's public key (the x coordinate, `size` bytes); both sides get
the same bytes. Pass it through `hkdf`. Keys on different curves are an error.

```aevium target=native
import * as crypto from internal.crypto
const a = crypto.ecGenerate()
const b = crypto.ecGenerate()
print(crypto.equal(crypto.ecdh(a, b.pub) else [], crypto.ecdh(b, a.pub) else [u8(1)]))
```

```text
true
```

## Bytes and text

### `crypto.hex(data)`

`hex(data: u8[]): string`: the bytes as lowercase hexadecimal text.

```aevium
import * as crypto from internal.crypto
print(crypto.hex([0, 15, 171, 255]))
```

```text
000fabff
```

### `crypto.fromHex(s)`

`fromHex(s: string): u8[]`: the bytes that hexadecimal text stands for (an error if it is not
hexadecimal).

```aevium
import * as crypto from internal.crypto
print(crypto.fromHex("000fabff"))
```

```text
[0, 15, 171, 255]
```

### `crypto.utf8(s)`

`utf8(s: string): u8[]`: the UTF-8 bytes of a string.

```aevium
import * as crypto from internal.crypto
print(crypto.utf8("hé"))
```

```text
[104, 195, 169]
```

## What is missing

- Revocation of certificates (CRL, OCSP). (X.509 certificates are read, checked and made by
  [internal.x509](internal-x509.md); TLS 1.3 itself is [internal.tls](internal-tls.md).)
- Public keys: encrypted PEM keys (PKCS #8 with a password), RSA PKCS #1 v1.5 encryption (broken
  by design; OAEP is here), RSA keys with more than two primes, PSS with an MGF1 hash other than
  the signature's, ECDSA on curves other than the four, Brainpool, Ed448 and X448, DSA and
  finite-field Diffie-Hellman.
- Post-quantum: SLH-DSA (FIPS 205), HQC, composite (hybrid) signatures and certificates; ML-KEM
  in certificates is read (`pqPublicKeyDer`) but nothing uses it yet. (Keys in PKCS #8 / SPKI / PEM
  are [here](#post-quantum-keys-in-files-cryptopqgeneratename-seed-cryptopqprivatekeypem-cryptopqprivatekeyderder-cryptopqpublickeypem-cryptopqpublickeyderder),
  ML-DSA certificates in [internal.x509](internal-x509.md), X25519MLKEM768 and ML-DSA in
  [internal.tls](internal-tls.md).)
- Threads: Argon2's lanes and scrypt's `p` parts are computed one after another.
- Old ciphers (DES, 3DES, RC4, Blowfish on its own, Camellia, ARIA), AES-OCB, AES-CFB1, and
  streaming CFB; Argon2 version 16 strings; scrypt and PBKDF2 password strings.
- Constant-time code and a review by someone who breaks cryptography for a living.

## Speed

Measured on one desktop PC, native code, 4 MB of input (the lower number with a large heap):

| | MB/s |
|---|---|
| SHA-256 | 24 to 70 |
| SHA-512 | 50 to 160 |
| SHA3-256 | 110 to 220 |
| BLAKE2b | 19 to 44 |
| ChaCha20-Poly1305 | 10 to 28 |
| AES-128-GCM | 10 to 19 |

An Ed25519 signature plus its check takes 35 to 75 ms. (The ranges are several runs on a busy
machine.) The interpreter is about 500 times slower
(SHA-256 about 55 KB/s; a signature about 4 s); JS and wasm are in between, slowest on SHA-512,
SHA-3 and BLAKE2b, whose `u64` numbers JS keeps as BigInts. 

The second part, measured the same way  (several runs on a busy machine):

| | native |
|---|---|
| `passwordHash` (Argon2id, 19 MiB, 2 passes) | 0.2 to 0.9 s |
| Argon2id, 64 MiB, 3 passes, 4 lanes | 0.8 to 4.3 s |
| scrypt, N = 2^14, r = 8, p = 1 | 0.2 to 0.6 s |
| bcrypt, cost 10 | 0.3 to 0.5 s |
| XChaCha20-Poly1305, `secretbox` | 4 to 12 MB/s |
| BLAKE3 | 4 to 8 MB/s |
| RIPEMD-160 | 9 to 13 MB/s |

**Password hashing is slow on the interpreter**: Argon2 with the test vectors' 32 KiB takes about
a second there, and the default cost of `passwordHash` minutes; bcrypt's cost 5 takes about 3 s.
Run programs that hash passwords as native code (`--target native`), or on the JS target.

Public keys, native code (`crypto_pk_long.av`, several runs on a busy machine):

| | native |
|---|---|
| RSA-2048 signature (`rsaSign`, `rsaDecrypt`) | 38 to 130 ms |
| RSA-2048 check (`rsaVerify`, `rsaEncrypt`) | 1 to 7 ms |
| RSA-2048 key generation | 1 to 15 s (it depends on how soon primes turn up) |
| RSA-4096 key generation, signature | about 20 s (one run), 280 ms |
| P-256 signature (`ecdsaSign`) | 12 to 55 ms |
| P-256 check (`ecdsaVerify`) | 16 to 80 ms |

The interpreter is about 500 times slower (an RSA-2048 check about 1.5 s, a P-256 check
about 5 s); JS and wasm are in between.

ML-KEM and ML-DSA, milliseconds per operation (median of 50, on a Linux
server; x86-64 code of Aevium's own back end, the C route, and OpenSSL 3.5's `openssl speed` on
the same machine for scale; signing repeats a random number of times, so it varies most):

| | x86-64 | C route | OpenSSL |
|---|---|---|---|
| ML-KEM-512 key pair / encapsulate / decapsulate | 0.26 / 0.30 / 0.41 | 0.24 / 0.25 / 0.30 | 0.06 / 0.05 / 0.07 |
| ML-KEM-768 | 0.40 / 0.46 / 0.60 | 0.37 / 0.39 / 0.46 | 0.09 / 0.06 / 0.10 |
| ML-KEM-1024 | 0.61 / 0.67 / 0.85 | 0.55 / 0.58 / 0.68 | 0.13 / 0.08 / 0.13 |
| ML-DSA-44 key pair / sign / verify | 0.83 / 3.2 / 0.98 | 0.75 / 2.2 / 0.73 | 0.22 / 1.2 / 0.24 |
| ML-DSA-65 | 1.4 / 5.6 / 1.6 | 1.3 / 3.9 / 1.2 | 0.37 / 2.0 / 0.38 |
| ML-DSA-87 | 2.1 / 6.7 / 2.4 | 2.0 / 4.8 / 2.0 | 0.55 / 2.3 / 0.59 |

On the interpreter an ML-KEM-768 operation takes about 0.35 s and an
ML-DSA-65 signature about 3 s.

## How it was checked

The tests hold the published test vectors as
hexadecimal text and run on every target: `crypto.av` (SHA-2, SHA-3, SHAKE, BLAKE2, HMAC, HKDF,
PBKDF2, ChaCha20, Poly1305 with the edge cases of RFC 8439 appendix A.3, ChaCha20-Poly1305, AES,
CBC, CTR, GCM, and messages with a wrong tag that must be refused) and `crypto_ecc.av` (X25519,
Ed25519, and signatures that must be refused). `crypto_long.av` has the slow ones for native code:
a million times "a", PBKDF2 with 4096 and 80000 iterations, X25519 iterated 1000 times.

While the module was written it was also compared with Node's `crypto` module: every hash (keyless)
over every message length from 0 to 419 bytes, whole and in pieces; HMAC, HKDF and PBKDF2 over
every hash with chosen key, salt and output lengths; AES CTR, CBC and GCM and ChaCha20-Poly1305
over chosen message, key and nonce lengths; Ed25519 and X25519 with random keys. Keyed BLAKE2
and Poly1305 on its own were not compared (Node has neither); they rest on the published
vectors, and Poly1305 also on the ChaCha20-Poly1305 comparison.

ML-KEM and ML-DSA: `crypto_pq_acvp.av` runs NIST's ACVP known-answer tests (ACVP-Server
`gen-val/json-files`: ML-KEM-keyGen-FIPS203, ML-KEM-encapDecap-FIPS203, ML-DSA-keyGen-FIPS204,
ML-DSA-sigGen-FIPS204, ML-DSA-sigVer-FIPS204). A trimmed set of 96 cases is in
`crypto_pq_acvp.txt` (every kind and parameter set: key generation, encapsulation,
decapsulation of good and changed ciphertexts, the key checks, deterministic and hedged
signatures, pure, HashML-DSA and external mu, and signatures that must be refused); all 855
cases of the five files passed on native code. `crypto_pq.av` (every target) checks the
division-free Compress against division for every input, SHAKE read as a stream, implicit
rejection against its definition, and the refusals. Compared with OpenSSL 3.5 in both directions
(100 rounds per parameter set, 3600 comparisons): the same keys
from the same seeds, encapsulation on one side and decapsulation on the other, the same
implicit-rejection key for a changed ciphertext, signatures made on one side and checked on the
other (pure with a context, and HashML-DSA with each of the twelve hashes: OpenSSL checks its M'
with `message-encoding:0`), and deterministic signatures byte for byte: no differences.

The second part is in `crypto_sym.av` (every target) and `crypto_sym_long.av` (native code),
with these published vectors: RFC 9106 (Argon2d, Argon2i, Argon2id) and the reference
implementation's PHC string, RFC 7914 (scrypt), the crypt_blowfish test vectors (bcrypt),
libsodium's tests `core1`, `core2`, `stream`, `stream2`, `secretbox` and `box` (HSalsa20,
XSalsa20, Salsa20, `secretbox`, `box`), draft-irtf-cfrg-xchacha-03 (HChaCha20, XChaCha20,
XChaCha20-Poly1305), NIST SP 800-38A (ECB, CFB, OFB), RFC 3610 (CCM), RFC 3394 and 5649 (key
wrap), RFC 4493 (CMAC), RFC 5297 (SIV), all 48 vectors of RFC 8452 (GCM-SIV), IEEE 1619 (XTS),
FIPS 180-4 (SHA-512/224), the RIPEMD-160 page, BLAKE3's `test_vectors.json` (hash, keyed,
derive-key, 131 bytes of output), SipHash's `vectors.h` (64 + 64), NIST SP 800-185's examples
(cSHAKE, KMAC) and NIST's HMAC_DRBG vectors (SHA-256). Sealed boxes have no published vector
(each uses a new key pair): they are checked by a round trip and by opening one as a plain `box`
with the nonce worked out by hand. The streams are checked against the one-call functions, in
pieces of many sizes.

Compared with Node's `crypto` (a version with `argon2Sync`) while it was written: 180
Argon2 hashes (all three types, 1 to 4 lanes, with and without secret and associated data,
outputs of 4 to 153 bytes), 40 scrypt keys, about 2000 AES results (ECB, CFB, CFB8, OFB, CCM with
every nonce and tag length, key wrap with and without padding, XTS with ciphertext stealing,
random keys and lengths), RIPEMD-160, SHA-512/224 and SHA-512/256 over lengths 0 to 299 and
HMAC over them, and 200 streams (`Cipher` and `Decipher` in pieces against Node's
`createCipheriv` in other pieces, for AES CTR, OFB, CBC, GCM and ChaCha20-Poly1305): no
differences. bcrypt, XChaCha20, the NaCl boxes, SIV, GCM-SIV, CMAC, KMAC, cSHAKE, SipHash and
BLAKE3 were not compared (Node's `crypto` module has no such functions): they rest on the
published vectors.

The public keys are tested in `crypto_pk.av` (every target: reading and writing keys in every
format, RSA and ECDSA signatures checked, what must be refused) and `crypto_pk_long.av` (native
code), with the published examples of RFC 6979 (A.2.5: P-256 with SHA-1, SHA-224, SHA-256,
SHA-384 and SHA-512, "sample" and "test", nonces included; A.2.6: P-384) and, for RSA, a key,
signatures and ciphertexts made by Node (the PKCS #1 v1.5 signatures made here must be the same
bytes). While the module was written it was compared with Node's `crypto` in both directions:
RSA keys of 1024, 1536, 2048 and 3072 bits made here and by Node, each read and written in
PKCS #1, PKCS #8, SPKI and JWK (the same bytes as Node's), PKCS #1 v1.5 and PSS signatures over
SHA-1, SHA-224, SHA-256, SHA-384 and SHA-512 made on one side and checked on the other, OAEP
both ways with and without a label (342 comparisons); on the four curves, public keys, SEC 1,
PKCS #8, SPKI and JWK forms (the same bytes), compressed points, ECDSA both ways and ECDH (156
comparisons): no differences. The `Big` numbers underneath were compared with Node's BigInt
([internal.bigint](internal-bigint.md)).
