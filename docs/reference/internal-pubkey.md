# internal.pubkey

> **In short.** The engine of the public-key functions of [internal.crypto](internal-crypto.md#public-keys-rsa-ecdsa-ecdh):
> RSA and the elliptic curves P-256, P-384, P-521 and secp256k1, and keys in PKCS #1, SEC 1,
> PKCS #8, SPKI and JWK. Programs use it through `internal.crypto` (`crypto.rsaSign`,
> `crypto.ecdsaVerify`, ...), which passes in its hashes; this page lists what the module
> itself has, for code that needs the parts (a nonce of RFC 6979, a point in projective form).

Why two modules: the hashes live in `internal.crypto`, and a library module cannot import a
module that imports it. So the functions here that hash take a `Hash`: the name of the
algorithm, its result and block sizes in bytes, and the function `f`. The key classes are the
same ones `internal.crypto` names (`crypto.RsaPrivateKey` is `RsaPrivateKey`), and what they
do is described there.

```aevium
import * as pubkey from internal.pubkey
import * as crypto from internal.crypto

const sha256 = pubkey.Hash { name: "sha256", size: 32, block: 64, f: (d: u8[]) => crypto.sha256(d) }
print(crypto.hex(pubkey.hmac(sha256, crypto.utf8("key"), crypto.utf8("The quick brown fox jumps over the lazy dog"))))
print(pubkey.mgf1(sha256, [1, 2, 3], 5).length, pubkey.CURVE_NAMES)
```

```text
f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8
5 ["P-256", "P-384", "P-521", "secp256k1"]
```

## Hashing

### `pubkey.hmac(h, key, data)`, `pubkey.mgf1(h, seed, length)`

`hmac(h: Hash, key: u8[], data: u8[]): u8[]` (RFC 2104) and `mgf1(h: Hash, seed: u8[], length:
integer): u8[]` (the mask generation function of RFC 8017, B.2.1), over the `Hash` given.
`KeyError` is the class of the errors of this module.

## RSA

`RsaPublicKey` and `RsaPrivateKey` (see [internal.crypto](internal-crypto.md#rsa-keys)).

### `pubkey.rsaGenerate(bits?, e?)`, `pubkey.rsaGenerateInsecure(bits, e?)`

A new key (1024 to 16384 bits); the `insecure` one also makes 512-bit keys, for tests only.

### `pubkey.rsaSignPkcs1(h, key, msg)`, `pubkey.rsaVerifyPkcs1(h, key, msg, sig)`

RSASSA-PKCS1-v1_5 (RFC 8017, 8.2).

### `pubkey.rsaSignPss(h, key, msg, salt)`, `pubkey.rsaVerifyPss(h, key, msg, sig, saltLen?)`

RSASSA-PSS (RFC 8017, 8.1) with MGF1 over the same hash and the given salt (`crypto.rsaSignPss`
passes random bytes); `saltLen` -1 accepts any length.

### `pubkey.rsaEncryptOaep(h, key, msg, label, seed)`, `pubkey.rsaDecryptOaep(h, key, ciphertext, label)`

RSAES-OAEP (RFC 8017, 7.1) with the given seed (hash-size random bytes).

### `pubkey.rsaPrivateOp(key, c, below?)`

`rsaPrivateOp(key: RsaPrivateKey, c: Big, below: (bound: Big) => Big = random.bigBelow): u8[]`: c^d mod n
as `key.size` bytes, the step inside signing and decryption. The powers never see `c` or the key's exponents
themselves: each call hides them with fresh random numbers, so the time it takes says nothing about them.
`below` gives those numbers; only a test passes its own.

### `pubkey.rsaPublicKey(s)`, `pubkey.rsaPrivateKey(s)`, `pubkey.rsaPublicKeyDer(der)`, `pubkey.rsaPrivateKeyDer(der)`

Keys from PEM or JWK text, and from DER.

## Elliptic curves

A `Curve` holds the numbers of a curve (`name`, `oid`, `prime`, `a`, `b`, `gx`, `gy`, `n`,
`bits`, `size`, `scalarSize`) and its field arithmetic (`f`, a [`bi.Mont`](internal-bigint.md#new-bimontm));
`onCurve(x, y)` says whether a point is on it. A `Projective` is a point in projective coordinates
(X / Z, Y / Z, in Montgomery form; (0, 1, 0) is the point at infinity). `CURVE_NAMES` lists the
curves. `EcPublicKey` and `EcPrivateKey` are described in
[internal.crypto](internal-crypto.md#elliptic-curves).

### `pubkey.curve(name)`

`curve(name: string): Curve`: `"P-256"` (also `"secp256r1"`, `"prime256v1"`), `"P-384"`
(`"secp384r1"`), `"P-521"` (`"secp521r1"`) or `"secp256k1"`, made the first time it is asked for.

### `pubkey.ecGenerate(c)`, `pubkey.ecPrivateKeyFromBytes(c, bytes)`, `pubkey.ecPublicKeyFromBytes(c, bytes)`

A new key, and keys from their bytes (a public point is checked to be on the curve; compressed
points are expanded).

### `pubkey.ecPublicKey(s)`, `pubkey.ecPrivateKey(s)`, `pubkey.ecPublicKeyDer(der)`, `pubkey.ecPrivateKeyDer(der)`

Keys from PEM or JWK text, and from DER (SPKI; PKCS #8 or SEC 1).

### `pubkey.ecdsaSign(h, key, msg)`, `pubkey.ecdsaVerify(h, key, msg, r, s)`

ECDSA (FIPS 186-5) with the deterministic nonce of RFC 6979; the signature is the pair (r, s)
of [`Big`](internal-bigint.md)s.

### `pubkey.rfc6979Nonce(h, c, x, h1, retry?)`

`rfc6979Nonce(h: Hash, c: Curve, x: Big, h1: u8[], retry: integer = 0): Big`: the nonce k of
RFC 6979 (3.2) for the private number `x` and the message hash `h1`.

### `pubkey.ecdsaSignWithNonce(key, h1, k)`

`ecdsaSignWithNonce(key: EcPrivateKey, h1: u8[], k: u8[]): (Big, Big)`: the signature of the message hash
`h1` with the nonce `k` (`scalarSize` bytes, from 1 to n - 1).

> **For published test vectors only.** A nonce used twice, or one that can be guessed, gives the private
> key away. `ecdsaSign` chooses it.

### `pubkey.signatureDer(r, s)`, `pubkey.signatureRaw(c, r, s)`, `pubkey.parseSignatureDer(sig)`, `pubkey.parseSignatureRaw(c, sig)`

(r, s) written as DER or as raw r || s, and read back (strictly; `null` when the bytes are not
exactly that).

### `pubkey.ecdh(key, other)`

ECDH (SEC 1, 3.3.1): the x coordinate of d * Q, an error for keys on different curves.

## Points

For protocols that work on curve points themselves (WPA3 SAE, PAKEs), not on keys.

### `pubkey.Point`

A point in affine coordinates: `x`, `y` (`Big`) and `infinity` (`true` for the point at infinity, whose `x` and `y`
are then 0).

### `pubkey.pointAdd(c, p, q)`, `pubkey.pointNegate(c, p)`, `pubkey.pointMul(c, k, p)`

P + Q (also P + P and with the point at infinity), -P = (x, p - y), and k * P with k taken modulo the group order.
`pointMul`, `ecdh` and `ecdsaSign` take the same steps for every k: the same additions, and every entry of
their tables is read. Turning a result into a `Big` is the one part that depends on its value.

### `pubkey.curveRhs(c, x)`, `pubkey.isSquare(c, v)`, `pubkey.sqrtMod(c, v)`

x^3 + a*x + b modulo p (y^2 for a point with this x); whether `v` is a square modulo p (Euler's criterion, 0 counts
as one); a square root of `v` modulo p, or `null` when there is none. `sqrtMod` works for p = 3 mod 4, as on the NIST
curves, and throws on another curve.
