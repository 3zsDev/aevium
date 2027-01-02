# internal.browser

> **In short.** A web page without a window: `internal.browser` loads an address, reads the HTML, applies
> the style sheets, runs the page's scripts, and gives the result as a tree of `Box`es. A program can
> read a page, click in it and look at what changed, or draw it with the app engine, as
> [examples/browser](../../examples/browser) does.

```aevium
import * as browser from internal.browser

const html = "<title>Hello</title><h1 id=top>Hi</h1><p>A <b>bold</b> word</p>"
const page = browser.fromHtml(html, "http://example.com/")
print(page.title)
print(browser.dumpBoxes(page.root!, false))
```

```text
Hello
div
  div
    h1#top
      "Hi"
    p
      "A"
      b
        "bold"
      "word"
```

Scripts of the page run while it is made, and later when something happens in it:

```aevium
import * as browser from internal.browser

const html = "<p id=out>0</p>"
    + "<button onclick=\"document.getElementById('out').textContent = 'clicked'\">Go</button>"
    + "<script>console.log(1 + 1); missing()</script>"
const page = browser.fromHtml(html, "http://example.com/")
print(browser.pageErrors(page))
browser.pageEval(page, "document.querySelector('button').click()")
print(browser.pageEval(page, "document.getElementById('out').textContent"))
```

```text
2
Uncaught ReferenceError: missing is not defined
["ReferenceError: missing is not defined"]
'clicked'
```

It is built on [internal.html](internal-html.md) (the HTML parser), [internal.cssCascade](internal-cssCascade.md)
(which style wins), [internal.jsEval](internal-jsRuntime.md) (JavaScript), [internal.http](internal-http.md),
[internal.cookies](internal-cookies.md) and [internal.httpCache](internal-httpCache.md). Scripts need
[fibers](internal-fiber.md), so it runs in the interpreter and as native code, not on the JS and wasm targets.

## Loading a page

### `browser.open(url, method?, body?, contentType?, host?, from?)`

Loads the page at `url`, decodes it, parses it, loads its style sheets and runs its scripts; gives a
[`Page`](#page). `method` is `"GET"` unless a form is sent with `"POST"`, a `body` and its `contentType`.
`from` is the address of the page that asked for this one (it decides which cookies go along), or `""`
when the user typed the address. A page that cannot be loaded does not throw: `page.error` says why, and
`page.status` is the HTTP status.

### `browser.fromHtml(source, url, status?, error?, encoding?, host?)`

The same for HTML text you already have. `url` is the address it counts as: relative links and the
same-origin rule use it. The page's linked style sheets are still loaded.

### `browser.request(ask)`

Sends one request with a browser's rules: which cookies go along, whether the page may send it there at
all, whether it may read the answer. Takes an [`Ask`](#ask), gives an [`Answer`](#answer).

### `browser.loadPicture(page, url)`

Loads a picture of the page (what `<img>` and `url()` name). Gives an [`Answer`](#answer).

## Addresses

### `browser.schemeOf(url)`

The scheme in small letters: `"http"`, `"file"`, ... or `""` when there is none.

### `browser.fromAddressBar(typed)`

What text typed into an address bar means: an address stays as it is, the path of a file that exists
becomes a `file:///` address, anything else gets `http://` in front.

### `browser.fileUrl(path)`

The `file:///` address of a path on this computer.

### `browser.filePath(url)`

The path of a `file:` address, or `""` when it names another computer.

### `browser.resolveUrl(base, ref)`

The full address of a link `ref` (`a.html`, `../b/`, `/c`, `//host/d`, `?q`, `#top`) on the page at `base`.

### `browser.sameOrigin(a, b)`

Whether two addresses have the same scheme, host and port. For a file, the files of its own folder and
the folders inside it count as the same origin.

### `browser.addressSpace(ip)`

`"local"` for this computer, `"private"` for a home or office network, else `"public"`.

### `browser.blockedFileUrl(pageUrl, target)`

Whether a page must not load `target` because `target` is a file of this computer and the page came from
the web.

### `browser.urlEncodeForm(entries)`

Form data (`[name, value]` pairs) as `application/x-www-form-urlencoded` text.

```aevium
import * as browser from internal.browser

print(browser.resolveUrl("http://example.com/a/b.html", "../c"))
print(browser.sameOrigin("http://example.com/", "https://example.com/"))
print(browser.urlEncodeForm([["name", "Ana & Bo"], ["age", "7"]]))
```

```text
http://example.com/c
false
name=Ana+%26+Bo&age=7
```

## Text encodings

### `browser.sniffEncoding(data, contentType)`

The encoding of a page's bytes: a byte order mark, then the `Content-Type` header, then a `<meta charset>`
in the first 1024 bytes.

### `browser.encodingOf(label)`

The encoding a label such as `"latin1"` names, `"utf-8"` or `"windows-1252"`, or `""` when it is not one
of the two this module reads.

### `browser.decode(data, encoding)`

Bytes to text. A byte that is not valid becomes `U+FFFD`.

## The page's look

### `browser.dumpBoxes(box, styles)`

A box and everything in it as indented text, one line per element or text; with `styles` true also each
element's style. Made for tests and for looking around.

### `browser.pageKeyframes(page)`

The page's `@keyframes`: name and text of each.

### `browser.pageFontFaces(page)`

The page's `@font-face` rules with their loaded files, as [`FontFace`](#fontface)s.

### `browser.fontSize(value, parent, root)`

A CSS `font-size` in pixels, given the parent's size and the root element's.

### `browser.fontWeight(value, parent)`

A CSS `font-weight` as a number (`bold` is 700; `bolder` and `lighter` depend on the parent's).

### `browser.lengthText(value, font, root)`

A CSS value with its font-relative and absolute lengths turned into pixels: `calc(1em + 2%)` gives
`calc(20px + 2%)` for a font size of 20.

### `browser.parseColor(value)`

A CSS color as `[red, green, blue, alpha]` (0 to 255, alpha 0 to 1), or `null`.

### `browser.colorText(color)`

The other way: `rgb(r, g, b)` or `rgba(r, g, b, a)`.

## What the user does

An app that shows a page passes the user's actions on. `uid` is the number of the element
([`Box.uid`](#box)). Functions that give a boolean say whether the page let the action happen; `false`
means a script called `preventDefault()`.

### `browser.pageClick(page, uid, x, y, mods)`

A click at (`x`, `y`). A link that was clicked is found with [`takeNavigation`](#browsertakenavigationpage).

### `browser.pageInput(page, uid, type, value, checked)`

The user changed a form control; `type` is `"input"` or `"change"`.

### `browser.pageKey(page, uid, key, code, mods)`

A key was pressed.

### `browser.pageMouse(page, uid, type, x, y, button, mods)`

`type` is `"mousedown"`, `"mouseup"` or `"mousemove"`.

### `browser.pageListens(page)`

Whether the page wants to hear about mouse moves at all.

### `browser.pageFocus(page, uid)`

The focus moved to an element (0: away from the page).

### `browser.pageSubmit(page, uid, submitterUid)`

The user sent a form with the button `submitterUid` (0: none).

### `browser.pageResize(page)`

The view changed size. Gives `true` when the app must build the page's elements again from `page.root`.

### `browser.pageHistoryGo(page, steps)`

Back (`-1`) or forward (`1`) inside the entries the page made itself. `false`: the step leaves the page.

### `browser.takeNavigation(page)`

The [`Navigation`](#navigation) the page asked for (a link, a form, `location = ...`), once, or `null`.

### `browser.takePatches(page, runQueued?)`

What scripts changed since the last call, as [`Patch`](#patch)es for the app to apply.

### `browser.pageShown(page)`

`pageShown(page: Page)`: tells the page that the app has made its elements from `page.root`. An app whose
[`Host`](#host) has `early` set calls it in `flush`, while the late scripts of the page are still to run: what they
change then comes as patches, and not as a new tree.

## Time

A page has its own clock, which stands still until the program moves it. That makes tests exact: no
waiting.

### `browser.pageAdvance(page, ms)`

Moves the clock on by `ms` milliseconds and runs the timers that fall due.

### `browser.pageNextTimer(page)`

Milliseconds until the next timer, -1 when there is none.

### `browser.pageFrame(page)`

Runs the callbacks of `requestAnimationFrame`.

### `browser.pageWantsFrame(page)`

Whether a script asked for a frame.

### `browser.runTasks(dom)`

Runs the tasks that are waiting. This one and the next four take the page's [`Dom`](#dom).

### `browser.advance(dom, ms)`

As `pageAdvance`.

### `browser.nextTimerIn(dom)`

As `pageNextTimer`.

### `browser.wantsFrame(dom)`

As `pageWantsFrame`.

### `browser.frame(dom)`

As `pageFrame`.

```aevium
import * as browser from internal.browser

const html = "<script>setTimeout(() => console.log('late'), 5000)</script>"
const page = browser.fromHtml(html, "http://example.com/")
print(browser.pageNextTimer(page))
browser.pageAdvance(page, 5000)
print(browser.pageNextTimer(page))
```

```text
5000.0
late
-1.0
```

## Scripts

### `browser.pageEval(page, source)`

Runs JavaScript in the page, as a browser's console does, and gives the result as text.

### `browser.pageErrors(page)`

The errors of the page's scripts that nothing caught, so far. What `console.log` writes is printed.

### `browser.setScriptLimits(page, ms, bytes)`

How long one script may run and how much memory the page's scripts may hold.

### `browser.stopScripts(page, why)`

Turns the page's scripts off.

### `browser.scriptsStopped(page)`

Why the scripts are off, `""` while they run.

### `browser.domOf(page)`

The page's [`Dom`](#dom), made when it is first needed.

### `browser.setHost(page, host)`

Tells the page's scripts about the layout; see [`Host`](#host).

### `browser.noHost()`

The `Host` of a page nobody shows: elements have no boxes, and the view is 800 x 600.

With the environment variable `AEVIUM_BROWSER_DARK=1` pages see a dark color scheme
(`prefers-color-scheme: dark`), with `AEVIUM_BROWSER_REDUCED_MOTION=1` a wish for less motion.

## The profile

Cookies, the HTTP cache and `localStorage` live in a profile folder: the one the environment variable
`AEVIUM_BROWSER_PROFILE` names, else `.aevium-browser` in the home folder.

### `browser.profile()`

The current [`Profile`](#profile).

### `browser.useProfile(dir)`

Starts a new profile kept in `dir`. Use an empty folder in tests.

### `browser.saveProfile()`

Writes the cookies that outlive the session.

### `browser.flushStorage(all?)`

Writes `localStorage` changes that are not on disk yet.

### `browser.keptSites()`

`keptSites(): Kept[]`: the sites that keep something in the profile, by name ([`Kept`](#kept)).

### `browser.forgetSite(site)`

`forgetSite(site: string)`: forgets the cookies and the storage of a site, with `""` those of every site. Pages that are
open may write theirs again.

### `browser.forgetCache()`

Forgets every answer that was kept to load pages faster.

## What pages may do

### `browser.rules()`

The [`Rules`](#rules) in use, for every page. A change counts from the next request or page on; a page that is open keeps the
rules it was made with for its scripts.

```aevium
import * as browser from internal.browser

const r = browser.rules()
r.scripts = false
r.sites.set("scripts example.com", "allow")
print(browser.allows("scripts", "https://www.example.com/news"), browser.allows("scripts", "https://example.org/"))
```

```text
true false
```

### `browser.allows(what, page)`

`allows(what: string, page: string): boolean`: whether the page at this address may use `"scripts"`, `"images"` or
`"cookies"`: the exception for its site, or else the rule for all.

## Types

### `Page`

A loaded page. The fields a program reads: `url`, `status`, `error`, `title`, `encoding`, `root` (the
[`Box`](#box) of the whole page, or `null`), `document` (the parsed HTML, a `Node` of
[internal.html](internal-html.md)), `images`, `canvas` (the color behind the page) and `console` (what went wrong while loading: a file that was refused, a style sheet of the wrong type).

### `Box`

One element or piece of text. `kind` is 1 for an element (`tag`, `names` and `values` of its attributes,
`children`) and 3 for text (`text`). `uid` is its number. `attr(name)` gives an attribute or `null`; the
`style` attribute holds the declarations that won. Form controls also have `value`, `hasValue`, `checked`.

### `Ask`

A request: `url`, `method`, `headers`, `body`, `mode`, `credentials`, `redirect`, `dest` (what it is
for: `"image"`, `"style"`, ...), `from` (the page that asks) and `space` (its address space). `headers`
holds names and values, one after the other.

### `Answer`

`url`, `status`, `reason`, `headers`, `data` (the bytes), `redirected`, `error`, and the getters `ok`,
`contentType` and `readable`.

### `Navigation`

`url`, `method`, `body`, `contentType`, `kind`, `steps` (for `history.go`) and `from`.

### `Patch`

A change for the app that shows the page: `kind`, the element's `uid`, and what goes with that kind
(`names` and `values` of attributes, new `boxes`, a `value`, drawing calls `ops`, `removed`).

### `CanvasOp`

A drawing call of a script on a `<canvas>`: `op`, `nums` and `text`.

### `FontFace`

`family`, `data` (the font file's bytes) and `descriptors`.

### `Host`

What scripts ask about the layout, as functions the app fills in: `box(uid)` (an element's rectangle),
`view()` (the size of the view), `measure(font, text)` (the width of a text) and `flush(page)` (apply the
patches now). With `early` set, `flush` is also called once before the scripts that a page loads last, so that the app can
show the page sooner ([`pageShown`](#browserpageshownpage)).

### `Rules`

What the user allows pages: `scripts`, `images`, `cookies` (`"all"`, `"own"`: none to or from other sites than the page's, or
`"none"`), `sites` (exceptions, such as `"scripts example.com"` to `"allow"` or `"block"`), `blocked` (hosts from which pages
load nothing, with everything under them), `refused` (how many requests of each site `blocked` has stopped), `httpsOnly`,
`privacySignal` (tells sites not to sell or share what they learn), `referrer` (whether a site learns from which page a request
came), `languages` (the best first), `scheme` (`"light"`, `"dark"` or `""`: as the environment says), `isCalm` (a wish for less
motion), and for text `fontSize`, `font` and `leastFont`.

### `Kept`

What a site keeps here: `site` (its name), `cookies` (how many) and `stored` (characters in its storage).

### `Dom`

Everything the scripts of one page share. Programs pass it on; its fields belong to the module.

### `Profile`

`dir`, `jar` (a [`CookieJar`](internal-cookies.md)), `caches` and the storage areas.

### `browser.UA_SHEET`

The style sheet every page starts with (`h1` is big and bold, `p` has margins, ...), as CSS text.
