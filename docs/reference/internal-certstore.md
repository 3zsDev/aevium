# internal.certstore

> **In short.** The certificates the operating system trusts, for
> [`x509.verifyChain`](internal-x509.md#signatures-and-chains):
> on Windows the "ROOT" store, read through `crypt32.dll`; on Linux and macOS the bundle file
> of the system. Native code and the x86 target (32- and 64-bit, Windows and Linux), because it calls C (on the other
> targets the import is error E0913); there, give `verifyChain` roots of your own from `x509.parsePem`.

### `certstore.systemRoots()`

`systemRoots(): x509.Certificate[] || Error`: the roots trusted for TLS servers: the Windows "ROOT"
store, without the roots Windows limits to other uses (code signing, e-mail) or refuses (see
`rootForTls`, and the "Disallowed" store), or, on Linux and macOS, the first file of `BUNDLE_FILES` that exists (`/etc/ssl/certs/ca-certificates.crt` on Debian and
Ubuntu, `/etc/pki/tls/certs/ca-bundle.crt` on Fedora, `/etc/ssl/cert.pem` on macOS, ...).
Certificates that do not parse are left out. An error when there is no store.

Windows fills its root store as programs ask for roots, so it may hold fewer than a browser's
list; a root missing from it shows as "no chain leads to a trusted root".

```aevium target=native
import * as certstore from internal.certstore
import * as x509 from internal.x509
// (how many roots there are depends on the machine)
switch (certstore.systemRoots()) {
    case roots: x509.Certificate[]:
        print("the system trusts", roots.length >= 0)
        break
    case e: Error:
        print("the system trusts", true)
}
```

```text
the system trusts true
```

### `certstore.askForRoot(leaf, others)`

`askForRoot(leaf: u8[], others: u8[][]): boolean`: lets Windows look for the root that a server's certificates need (`leaf` and the
`others` it sent, in DER). The store of a Windows computer holds only the roots that some program has needed so far; Windows fetches a further
one from its own list when it builds a chain. `true` when the store has more roots than before: read `systemRoots` again and check the chain with
those, as nothing else is said by it. TLS connections that trust the system's roots do this by themselves, once for each issuer. It can
take some seconds without a network. Other systems: always `false`.

### `certstore.refusedCertificates()`

`refusedCertificates(): string[]`: what Windows refuses: the SHA-256 (hex) of the certificates in its "Disallowed" store, and
the keys of the list it updates by itself (`refusedKeys`), for the last parameter of [`x509.verifyChain`](internal-x509.md#signatures-and-chains): `systemRoots` leaves such roots out, but a
server can also send such a CA. TLS connections that trust the system's roots do this by themselves. Empty on Linux and
macOS, whose bundles only leave out what they refuse.

### `certstore.refusedKeys(ctl)`

`refusedKeys(ctl: u8[]): string[]`: the keys named in a certificate trust list of Windows (`disallowedcert.stl`, or the value
`DisallowedCertEncodedCtl` that Windows keeps in the registry), each as the MD5 (hex) of the bits of the public key: what
`x509.isRefused` compares. The list's own signature is not checked. Empty for another kind of list.

### `certstore.windowsStore(name?)`

`windowsStore(name: string = "ROOT"): u8[][] || Error`: the DER of every certificate in a
Windows system store (`"ROOT"`: trusted roots, `"CA"`: intermediate CAs, `"MY"`: the user's own);
an error on other systems.
This is the whole store: `systemRoots` is the list to trust.

### `certstore.bundleFiles(platform?)`

`bundleFiles(platform: string = process.platform()): string[]`: the files `systemRoots` looks at on
that system: `BUNDLE_FILES`, and none on `"windows"`, where such a path is a file on the current
drive that any user of the computer may be able to make.

### `certstore.rootForTls(uses, refusedUses, refusedFrom, timeMs)`

`rootForTls(uses: u8[], refusedUses: u8[], refusedFrom: u8[], timeMs: integer): boolean`: the rule
`systemRoots` applies to a certificate of the Windows "ROOT" store. Windows keeps properties beside a
certificate: the uses it is limited to and the uses it is refused for (each an ExtKeyUsage in DER; `[]`:
the certificate has no such property) and the FILETIME from which it is refused (8 bytes, the low one first). True
when the root may vouch for a TLS server at `timeMs` (ms since 1970).
