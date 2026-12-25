# internal.cookies

> **In short.** A cookie jar for web clients, after RFC 6265 and RFC 6265bis, in pure Aevium with no
> input or output of its own: read `Set-Cookie` lines into a `CookieJar`, ask it for the `Cookie`
> header of a request, keep it within limits, and write it to a file. The public suffix list
> (Mozilla, MPL-2.0) is built in.

```aevium
import * as cookies from internal.cookies

const jar = new cookies.CookieJar()
const here = cookies.contextForUrl("https://www.example.com/shop/cart")!
jar.store("id=42; Path=/; Domain=example.com; Secure; HttpOnly; Max-Age=3600", here)
print(jar.cookieHeader(cookies.contextForUrl("https://example.com/shop/x")!))
```

```text
id=42
```

## Contexts

### `CookieContext(host, path, secure)`

What the jar needs to know about a request, with fields `httpApi`
(true: a header, false: a script's `document.cookie`), `sameSite` (true: the page and the request are the
same site), `topLevel` (a top-level navigation), `method`, `topSite` (registrable domain of the top-level
page, the key of `Partitioned` cookies).

### `cookies.contextForUrl(url)`

The `CookieContext` of an `http://` or `https://` address, or `null` when it is not one.

### `cookies.urlParts(url)`

An address taken apart: a `UrlParts` with `scheme`, `host` (lower case), `port`, `path` (`/` when empty)
and `query`, or `null` for text without `scheme://host`.

## `CookieJar`

- `store(line, context, now?)`: reads one `Set-Cookie` value; true when the jar changed. Refuses by RFC 6265bis:
  control characters, no name and value, over 4096 bytes, `Domain` not matching the host or a public suffix,
  `Secure` from an insecure origin, `HttpOnly` from a script, `__Secure-` / `__Host-` rules, `SameSite` from another
  site (only `None`, which needs `Secure`), `Partitioned` without `Secure`, an insecure origin replacing a Secure
  cookie, a script replacing an `HttpOnly` one. `Max-Age` beats `Expires`; both are capped at `maxLifetimeMs` (400 days);
  a time in the past deletes the cookie.
- `storeResponse(lines, context, now?)`: `store` for each line; how many changed the jar.
- `cookieHeader(context, now?)`: the `Cookie` header value (longest path first, then earliest created, then arrival order);
  `matching(context, now?)` gives the `Cookie` objects and sets their last-access time.
- `save(session?, now?)` / `load(text, now?)`, `saveFile(path, ...)` / `loadFile(path, now?)`: a tab separated text file, one
  cookie per line (session cookies only when asked; expired and malformed lines skipped on load; written via a temp file + rename).
- `maxTotal` (3000), `maxPerSite` (180 per registrable domain), `maxLifetimeMs`, `noneNeedsSecure` (true), `privateRules` (true),
  `laxAllowingUnsafeMs` (120000: [below](#same-site-and-the-two-minute-rule));
  past a limit the least recently used cookie goes, an insecure one before a Secure one.
- `size`, `clear()`, `removeExpired(now?)`, `cookies` (the stored `Cookie` objects).

### `Cookie`

A stored cookie: `name`, `value`, `domain` (without a leading dot), `hostOnly` (it goes to exactly that
host), `path`, `secure`, `httpOnly`, `sameSite`, `partitioned`, `persistent`, `expires` (milliseconds since
1970, only for a `persistent` one), `creation` and `lastAccess`.

## Reading cookie headers

### `cookies.parseSetCookie(line)`

One `Set-Cookie` value taken apart, before the jar decides anything: a `SetCookie` with `name`, `value` and
every attribute as written (`hasExpires` and `hasMaxAge` say whether `expires` and `maxAge` were given), or
`null` for a line that must be ignored.

### `cookies.parseCookieDate(text)`

Reads any of the dates real servers write, as milliseconds since 1970, or `null` (RFC 6265 section 5.1.1).

### `cookies.formatHttpDate(ms)`

The other way: `Wed, 09 Jun 2021 10:18:14 GMT`.

```aevium
import * as cookies from internal.cookies

const c = cookies.parseSetCookie("id=42; Path=/shop; Max-Age=60; SameSite=Lax")!
print(c.name, c.value, c.path, c.maxAge, c.sameSite)
print(cookies.formatHttpDate(cookies.parseCookieDate("Wednesday, 09-Jun-21 10:18:14 GMT")!))
```

```text
id 42 /shop 60 lax
Wed, 09 Jun 2021 10:18:14 GMT
```

## Matching

### `cookies.domainMatch(host, domain)`

Whether a cookie for `domain` goes to `host`: they are the same, or `host` ends with `.` and the domain.

### `cookies.pathMatch(requestPath, cookiePath)`

Whether a cookie for `cookiePath` goes with a request for `requestPath`.

### `cookies.defaultPath(requestPath)`

The path of a cookie that names none: the request path up to its last `/`.

### `cookies.isIpAddress(host)`

Whether a host is an address such as `192.168.0.1` or `::1`.

## Public suffixes

A public suffix is a name under which anyone can register: `com`, `co.uk`. No cookie may be set for one.
Names may be in any case; an internationalised name is compared, and answered, in its `xn--` form.

### `cookies.publicSuffix(host, privateRules?)`

The public suffix of a host. `privateRules` (true) also counts suffixes that companies offer, such as
`github.io`.

### `cookies.isPublicSuffix(host, privateRules?)`

Whether the host is itself a public suffix.

### `cookies.registrableDomain(host, privateRules?)`

The public suffix and one label more, or `null` for a suffix or an address.

### `cookies.suffixListVersion()`

The version of the built-in list.

```aevium
import * as cookies from internal.cookies

print(cookies.publicSuffix("www.example.co.uk"), cookies.registrableDomain("www.example.co.uk"))
print(cookies.isPublicSuffix("com"), cookies.registrableDomain("com"))
```

```text
co.uk example.co.uk
true null
```

## Host names with other than ASCII

The jar compares host names in their `xn--` form: `store`, `cookieHeader`, `matching`, `publicSuffix` and
`registrableDomain` all convert the host first, so a cookie stored for `Bücher.Example` is sent to
`xn--bcher-kva.example` and the other way round.

### `cookies.hostToAscii(host)`

IDNA ToASCII as the URL standard does it for a browser's addresses: `idnaToAscii` with the
default `IdnaOptions` (below), so underscores, a `-` at either end, empty and long labels are kept; then none
of the code points the URL standard forbids in a domain (a space, `/`, `:`, `@`, `%`, ...).
`Bücher.Example` and `Bu\u{308}cher.example` give `xn--bcher-kva.example`, `ｂüｃｈｅｒ．de` gives
`xn--bcher-kva.de`, `faß.de` `xn--fa-hia.de`. An IP address and a name all in ASCII without an `xn--` label
stay as they are, in lower case. `null` when the name cannot be one (any UTS 46 error, or a forbidden code
point). A host that gives `null` matches nothing that was converted (the jar then uses its lower-case text).

### `cookies.idnaToAscii(domain, options?)`, `cookies.idnaToUnicode(domain, options?)`

Both give `string || Error`: UTS 46 (Unicode IDNA
Compatibility Processing) in full, nontransitional: the mapping table (case folding, full-width forms, the
ideographic full stop, what IDNA ignores such as the soft hyphen), Unicode normalisation (NFC), `xn--` labels
decoded and checked, and the validity criteria: no leading combining mark, only code points UTS 46 calls
valid, CheckJoiners (ZERO WIDTH JOINER and NON-JOINER only where RFC 5892 appendix A allows them) and
CheckBidi (RFC 5893: a name with right-to-left text keeps each label in one direction). `idnaToAscii` then
writes each label with other than ASCII as `xn--` and its Punycode. The error names the failed checks with
UTS 46's codes (`idna: \`àא.de\` is not a valid domain name (UTS 46: B5, B6)`).

### `IdnaOptions { checkHyphens, checkBidi, checkJoiners, useStd3AsciiRules, verifyDnsLength }`

The flags of UTS 46. The defaults are the URL standard's: `checkBidi` and `checkJoiners` true, the others false.
`IdnaOptions { checkHyphens: true, useStd3AsciiRules: true, verifyDnsLength: true }` is the strict form of
DNS (no `-` at a label's ends or in its 3rd and 4th place, in ASCII only letters, digits and `-`, labels of
1 to 63 bytes, names of 1 to 253). Transitional processing (`ß` as `ss`) is not offered: UTS 46 deprecates it.

### `cookies.hostToUnicode(host)`

The other way (IDNA ToUnicode): `xn--bcher-kva.example` gives `bücher.example`; a label
that does not decode stays as it is.

### `cookies.punycodeEncode(label)`, `cookies.punycodeDecode(s)`

Punycode (RFC 3492) of one label, without the `xn--` prefix
(`bücher` and `bcher-kva`). Each gives `null` for a label over 256 code points, and `punycodeDecode` also
for input that is not valid Punycode (a character outside the alphabet, a code point out of range or a
surrogate, a form cut short).

### The rest

A `Domain` attribute with other than ASCII is ignored together with its cookie (RFC 6265bis 5.7): write an
internationalised domain in its `xn--` form.

The UTS 46 tables (the status and mapping of every code point, the combining marks, the viramas) are
[internal.idna](internal-idna.md)'s, generated from Unicode 18.0.0's IdnaMappingTable.txt and UnicodeData.txt by
`av run tools/genIdnaData.av -- <IdnaMappingTable.txt> <UnicodeData.txt>`; the Bidi_Class and Joining_Type come
from [internal.bidi](internal-bidi.md), NFC from [internal.unicodeNorm](internal-unicodeNorm.md).

Every task may work host names out: the tables are constant strings, read where they are. One
difference from node's `url.domainToASCII`: CheckBidi refuses a left-to-right label with right-to-left text
beside it (`àא.de`), as UTS 46 and its test file say; node takes it.

## Same site and the two-minute rule

A cookie with `SameSite=Strict` goes only with same-site requests, and one with `Lax` also with a cross-site
top-level request that uses a safe method. A cookie written without `SameSite` counts as Lax, and goes in
addition with a cross-site top-level `POST` (or another unsafe method) while it is younger than
`laxAllowingUnsafeMs` (default 120000, two minutes; 0 turns the rule off): "Lax-allowing-unsafe" of RFC
6265bis, which browsers do so that a sign-in that posts back to the site keeps working. The age counts from the
cookie's first creation, which a replacement keeps. A cookie that says `SameSite=Lax` itself never gets it.

The public suffix list is `lib/net/publicSuffixData.av`, regenerated by `av run tools/genPublicSuffix.av -- <list.dat> lib/net/publicSuffixData.av`.

## What it does not do yet

No cookie `Priority`, no size limit per domain beyond the counts above.
