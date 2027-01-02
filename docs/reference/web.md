# The web side: pages, styles and web scripts

A web site in Aevium is made of three kinds of files:

| File | What it is | Becomes |
|---|---|---|
| `.avp`, a **page** | an HTML file, as it is | a `.html` file |
| `.avs`, a **style** | a CSS file, as it is | a `.css` file |
| `.avw`, a **web script** | Aevium code that runs in the page, with the browser at hand | a `.js` file (an ES module) |

Pages and styles have no syntax of their own: they are HTML and CSS, and everything you know
about HTML and CSS applies to them. The extension only tells Aevium which files belong to the
site. Web scripts are where Aevium comes in: everything a `.av` file can do, plus `document`,
`window`, `fetch`, timers and storage.

`examples/web/shop/` is a complete small site. `av new name --web` makes a new one.

The same three files can also become an **app**: `av run --app index.avp` and
`av build --app index.avp` compile the page, its styles and its web scripts into an ordinary
program that shows the page with Aevium's own engine, with no browser. Web scripts keep the
names described here. See [apps](apps.md).

```text
av build index.avp        the page, and every style, script, page and picture it names, in dist/
av build                  the same for the project's `entry` (a .avp file)
av build --web            the site, also when `config.avc` says `kind = "app"`
av check index.avp        report mistakes in all of them, write nothing
av serve [folder|page]    build, then show it at http://localhost:8080 (--port 8081);
                          a request after a change builds it again
```

In the examples on this page, the HTML or CSS shown after a page or style is exactly what it
becomes.

- [Pages and styles](#pages-and-styles)
- [Web scripts](#web-scripts-avw)
- [Commands](#commands)
- [Mistakes and their codes](#mistakes-and-their-codes)
- [What is not there yet](#what-is-not-there-yet)

## Pages and styles

A page names its styles, scripts and other pages by their source files: `shop.avs`, `shop.avw`,
`about.avp`. Building copies the page byte for byte and changes only those addresses:

- in a page, an address in a `src` or `href` attribute (in any case: `SRC`, `Href`; in double,
  single or no quotes) that names a `.avp`, `.avs` or `.avw` file gets the extension of what that
  file becomes: `.html`, `.css`, `.js`. What follows the path (`?v=2`, `#team`) stays;
- a `<script>` whose `src` names a web script, and that has no `type`, gets `type="module"`
  (a web script becomes a JavaScript module);
- in a style, and in a page's `<style>` blocks, the address after `@import` and inside `url(...)`
  is changed the same way.

Since language 0.7 two more rules hold:

- **Source names only.** A page or style never names a file by its built name: `shop.css`,
  `shop.js`, `shop.mjs` or `about.html` is error `E0652` when the source file (`shop.avs`,
  `shop.avw`, `about.avp`) is beside it, and the message gives the name to write.
  `av fix --step 0.7 <folder>` rewrites them. A plain `.css` or `.js` with no source file is a
  file like a picture and is copied.
- **Page code lives in the `.avw`.** A page is markup: a `<script>` with code inside it and
  `on...=` attributes (`onclick="..."`) are error `E0651`. Write the code in the `.avw` and attach
  events with `element.addEventListener("click", handler)`. Data blocks (`<script type="application/json">`)
  and `<script src="...">` are fine.

Nothing else changes: not the text, not other attributes (`data-src`), not comments, not the
code inside `<script>` blocks, not CSS strings (`content: "a.avs"`), and not addresses
elsewhere (`https://...`, `//cdn...`, `data:...`). An address that starts with `/` starts at
the site's folder.

```avs name=shop.avs
@import "colors.avs";

body { margin: 0; font: 16px/1.5 system-ui, sans-serif; }
.hero { background: url(sky.png) center / cover; }
```

```avs name=colors.avs
:root { --accent: #7C5CD6; }
```

```avw name=shop.avw
document.querySelector("h1")?.classList.add("ready")
```

```avp name=index.avp
<!doctype html>
<html lang="en">
  <head>
    <meta charset="utf-8">
    <title>Corner Shop</title>
    <link rel="stylesheet" href="shop.avs">
    <script src="shop.avw"></script>
  </head>
  <body>
    <h1 class="hero">Corner Shop</h1>
    <a href="about.avp#hours">Opening hours</a>
    <a href="https://example.com/about.avp">Not ours</a>
  </body>
</html>
```

```html
<!doctype html>
<html lang="en">
  <head>
    <meta charset="utf-8">
    <title>Corner Shop</title>
    <link rel="stylesheet" href="shop.css">
    <script type="module" src="shop.js"></script>
  </head>
  <body>
    <h1 class="hero">Corner Shop</h1>
    <a href="about.html#hours">Opening hours</a>
    <a href="https://example.com/about.avp">Not ours</a>
  </body>
</html>
```

```avp name=about.avp
<!doctype html>
<title>About</title>
<h2 id="hours">Opening hours</h2>
<a href="index.avp">Back</a>
```

And the style:

```avs name=shop.avs
@import "colors.avs";

body { margin: 0; font: 16px/1.5 system-ui, sans-serif; }
.hero { background: url(sky.png) center / cover; }
```

```css
@import "colors.css";

body { margin: 0; font: 16px/1.5 system-ui, sans-serif; }
.hero { background: url(sky.png) center / cover; }
```

### What gets built

The build starts at one page (or style, or script) and follows the addresses:

- every page, style and web script named is built too (each once), so a whole site is built
  from its first page;
- other files that are named (in `src`, `href` and `poster`, `@import` and `url(...)`) and exist
  (pictures, icons, fonts, plain `.css` and `.js` files) are copied as they are (`srcset` is not
  read: name each picture in a `src` too, or put it in the output folder yourself); a missing one is not reported (the address may be one the server
  answers, such as `/cart`);
- each web script is written with its source map and the two runtime files it imports,
  `aevium_rt.mjs` and `aevium_web.mjs`.

Every file keeps its place relative to the **site's folder**: the folder of the project's
entry page (`src/` in a project made with `av new --web`), or of the page given to `av build`.
`src/blog/post.avp` becomes `dist/blog/post.html`, so addresses that worked between the source
files work between the built ones. A page, style or web script outside the site's folder is
E0650; another file outside it (`../shared/logo.svg`) is left alone and not copied.

A file that only a web script asks for (`fetch("/data.json")`, a picture set in code) is not
named by a page, so it is not copied: name it in the page (for example
`<link rel="preload" href="data.json" as="fetch">`), or put it where the server can find it.

## Web scripts (`.avw`)

A web script is ordinary Aevium code (everything a `.av` file can do) that runs in the page.
It is compiled to JavaScript (an ES module; see [targets](targets.md)), and it has the page
itself without an import: `document`, `window`, `fetch`, `storage`, `after`, `every`,
`console`, the types `Element`, `Event`, `Response`, ..., and `json` (as `internal.json`).
Other files do not have these: they only exist in a page.

- **Statements at the top of the file** run when the page has loaded; no `main` is needed.
- **Imports**: from `.av` files, from other web scripts (`import { Panel } from "./panel.avw"`: a large page
  is written in parts, and its HTML names only the first one), and from the built-in library modules that work in a browser
  (`json`, `text`, `math`, `time`, `random`, `regex`, `path`, `date`, `csv`, ...).
  `internal.fs`, `internal.process`, `internal.http` and `internal.mem` are E0640; npm packages
  and Python modules are E0641. A JavaScript module is imported by its address:
  `import { thing } from js "./lib.mjs"` (its values are `any`); `av build` and `av serve` copy
  such a module into the built site next to the page.
- A name the script declares itself (its own `storage`, `Event`, ...) is used instead of the
  browser's.

```avw
// Count the clicks on a button.
const button = document.querySelector("#more")
const shown = document.querySelector("#count")
let clicks = 0
button?.addEventListener("click", event => {
    clicks += 1
    shown?.textContent = `${clicks}`
    button?.classList.toggle("busy")
})
```

### `document`

| | |
|---|---|
| `document.querySelector(selector)` | the first element that matches a CSS selector, or `null` |
| `document.querySelectorAll(selector)` | every element that matches, in page order (`Element[]`) |
| `document.createElement(tag)` | a new element (put it into the page with `append`) |
| `document.template(id)` | the first element inside `<template id="...">`, to copy with `clone()` (see [components](#components)); throws when there is none |
| `document.title` | the page's title (can be set) |
| `document.documentElement` | the `<html>` element |
| `document.body` | the `<body>` element |
| `document.addEventListener(event, handler)` / `removeEventListener` | an event anywhere in the page (also `"visibilitychange"`) |
| `document.visibilityState`, `document.hidden` | `"hidden"` (`true`) while the tab or window is hidden or minimized, else `"visible"` |
| `document.addKeyframes(name, frames)` | adds `@keyframes name { frames }` while the page runs (the same name again replaces it, the same text changes nothing) |
| `document.addFontFace(family, data, descriptors)` | adds a font from its bytes (TrueType, OpenType, WOFF, WOFF2) with `@font-face` descriptors as text (`"font-weight: 700; font-style: italic"`); `false` for the same face again or bytes that are not a font |
| `document.createRange()` | a `Range`: a stretch of text from a character of one element's `textContent` to one of another's (`setStart(el, offset)`, `setEnd`, `setStartBefore`, `setStartAfter`, `setEndBefore`, `setEndAfter`, `selectNode`, `selectNodeContents`, `collapse`, `cloneRange`, `intersectsNode`, `toString()`, `rect()`, `rects()`); it edits too: `html` (what it covers, as text), `deleteContents()`, `insertNode(el)` at its start, `surroundContents(el)` |
| `getElementById(id)` | the element with this `id`, or `null` |
| `document.elementFromPoint(x, y)`, `elementsFromPoint(x, y)` | the element painted on top at that place of the window (or `null`); every element there, the top one first |
| `document.caretPositionFromPoint(x, y)` | the place between two characters nearest to a point of the window, as an empty `Range`; `null` outside the window |
| `document.startViewTransition(change, types = [])` | runs `change()`, which changes the page, and moves what is seen there (`view-transition-name`); gives a `ViewTransition`: `skipTransition()`, `types`, and the events `"updateCallbackDone"` (the page is changed), `"ready"` (it starts to move; not when it is skipped) and `"finished"` |
| `document.activeViewTransition` | the one under way, or `null` |
| <a id="highlights"></a>`CSS.highlights.set(name, new Highlight(range, ...))` | draws the ranges in the look of `::highlight(name)`, without elements around the text. A range is `new StaticRange(startElement, startOffset, endElement, endOffset)` (offsets count the characters of the element's `textContent`). A `Highlight` has `add(range)`, `delete(range)`, `has(range)`, `clear()`, `size`, `values()`, `forEach`, `priority` (the larger number is on top) and `type`; `CSS.highlights` has `get`, `has`, `delete`, `clear`, `size`, `keys()`, `values()`, `forEach` |
| `document.dispatchEvent(kind, data = "")`, `document.getAnimations()` | see [events of your own](#events-of-your-own) and [animations](#animations) |
| `getSelection()` (also `window.getSelection()`) | the page's selection: `toString()`, `removeAllRanges()`, `selectAllChildren(el)`, `setBaseAndExtent(anchor, anchorOffset, focus, focusOffset)`, `collapse(el, offset)`, `getRangeAt(0)`, `addRange(range)`, `removeRange(range)`, `collapseToStart()`, `collapseToEnd()`, `extend(el, offset)`, `containsNode(el, partly = false)`, `isCollapsed`, `rangeCount`, `anchorNode` / `anchorOffset`, `focusNode` / `focusOffset`; its nodes are elements and its offsets count the characters of their `textContent` (in an app and in a browser alike) |
| `execCommand(command, showUi = false, value = "")`, `queryCommandState(command)`, `queryCommandValue(command)`, `queryCommandEnabled(command)`, `queryCommandSupported(command)` | in the element that is edited (`contenteditable`): `"bold"`, `"italic"`, `"underline"`, `"strikeThrough"`, `"superscript"`, `"subscript"`, `"removeFormat"`, `"createLink"` (`value` the address), `"unlink"`, `"insertOrderedList"`, `"insertUnorderedList"`, `"indent"`, `"outdent"`, `"formatBlock"` (`value` `"h1"`, `"p"`, ...), `"justifyLeft"`, `"justifyCenter"`, `"justifyRight"`, `"justifyFull"`, `"insertText"`, `"insertHTML"`, `"insertParagraph"`, `"insertLineBreak"`, `"insertHorizontalRule"`, `"insertImage"`, `"delete"`, `"forwardDelete"`, `"selectAll"`, `"undo"`, `"redo"`; whether what is selected has the formatting, is in a list, is aligned so; the block's tag (`formatBlock`); whether a command can run now; whether it is known |

### `Element`

| Member | |
|---|---|
| `textContent`, `innerHTML`, `value` | the text inside, the HTML inside (never set it to text from a user), what is typed into a field; all can be set |
| `outerHTML`, `insertAdjacentHTML(where, html)`, `before(el)`, `after(el)` | the HTML of the element itself; put HTML next to it or inside it (`"beforebegin"`, `"afterbegin"`, `"beforeend"`, `"afterend"`); put an element before or after it |
| `contentEditable`, `isContentEditable` | `"true"`, `"false"`, `"plaintext-only"` or `"inherit"` (can be set); whether it can be edited (its own or from around it) |
| `hidden`, `disabled`, `checked`, `id` | can be set |
| `selected`, `selectedIndex`, `options` | an `<option>` picked; the place of a `<select>`'s picked option (-1: none; can be set); its options |
| `name`, `type`, `readOnly`, `required` | of a form field (`type` reads only: `"text"`, `"checkbox"`, `"select-one"`, `"textarea"`, ...) |
| `form`, `elements` | the form a field is in; a form's fields, in page order |
| `values(by = null)` | what a form sends: (name, value) pairs (`FormData`; unticked boxes and disabled fields left out), of its buttons only `by`, the one that sends it (`e.submitter`) |
| `valueAsNumber`, `stepUp(count = 1)`, `stepDown(count = 1)` | the value of a number, range, date or time field as a number (dates: milliseconds since 1970, `month`: months since then, `time`: milliseconds since midnight; NaN: none), can be set; the value some steps up or down |
| `indeterminate` | whether a checkbox shows that it is neither ticked nor not (can be set) |
| `files` | the `File`s chosen in an `<input type="file">` (`name`, `size`, `bytes()`, `text()`; `path` is the name, a page cannot see where a file is) |
| `reset()`, `requestSubmit(by = null)` | put a form back as the page had it; send it as its submit button (or `by`) does (fields checked first) |
| `checkValidity()`, `reportValidity()` | whether a field or form keeps `required`, `min`, `max`, `pattern`, ... (`invalid` events otherwise); the same, and the first wrong field gets the focus and says what it needs |
| `validity`, `validationMessage`, `willValidate`, `setCustomValidity(message)` | what is wrong with a field (`valid`, `valueMissing`, `typeMismatch`, `patternMismatch`, `tooLong`, `tooShort`, `rangeUnderflow`, `rangeOverflow`, `stepMismatch`, `badInput`, `customError`); what it says to its user; whether it is looked at when its form is sent; makes it wrong with a sentence of your own (`""`: right again) |
| `show()`, `showModal()`, `close(value)`, `requestClose(value)`, `open`, `returnValue` | of a `<dialog>`: in the page, or on top of everything; closed; closed as Escape does (`cancel` first) |
| `showPopover(source = null)`, `hidePopover()`, `togglePopover(force = null, source = null)`, `popoverOpen`, `showPopoverAt(x, y)` | of an element with `popover`; `source` is the element it belongs to (CSS anchors it there); `togglePopover` gives whether it is shown now; `showPopoverAt` shows it with its top left corner at that place of the window, moved as far as needed to lie in it (a menu at `event.x`, `event.y`) |
| `tagName` | the name in small letters: `"button"` (by design: a browser gives an HTML element's in capitals) |
| `classList` | `add(name)`, `remove(name)`, `toggle(name)` (gives whether it is there now), `has(name)` |
| `style` | `get(name)`, `set(name, value)`, `set(name, value, "important")`, `remove(name)`, `priority(name)`, `names`, with CSS names: `style.set("background-color", "red")`; an empty value removes, an invalid value or priority changes nothing; `get` also gives a part of a shorthand, `names` lists a shorthand's parts |
| `getAttribute(name)` / `setAttribute` / `removeAttribute` / `hasAttribute` | any attribute (`null` when missing); for `id`, `class`, `style` and `hidden` written as a literal name, use the property instead (warning `W0016`) |
| `data(name)` / `setData` | a `data-...` attribute: `data("price")` is `data-price` |
| `addEventListener(event, handler)` / `removeEventListener(event, handler)` | run `handler` each time the event happens: `"click"`, `"input"`, `"change"`, `"submit"`, `"reset"`, `"invalid"`, `"keydown"`, ... |
| `append(child)`, `prepend(child)`, `appendText(text)`, `remove()` | change the page |
| `clone()`, `fill(pairs)` | a copy of the element and what is inside it (not its handlers; not in the page until appended); set the text of the elements inside marked `data-slot="name"`: `fill([("name", "Apples")])` |
| `closest(selector)`, `querySelector(selector)`, `querySelectorAll(selector)`, `parentElement`, `children` | other elements |
| `focus(preventScroll = false)`, `blur()`, `click()` | |
| `capturePointer()`, `releasePointer()` | until the button or finger is let go (or `releasePointer`), every event of the pointer goes to this element, wherever the pointer is: for a thing that follows it |
| `previousElementSibling`, `nextElementSibling`, `replaceChildren(list)`, `isConnected` | the elements beside this one; all inside replaced; whether it is in the page |
| `getAttributeNames()`, `toggleAttribute(name, force = null)` | the attributes it has; give or take one |
| `checkVisibility()`, `currentCSSZoom` | whether it has a box; the `zoom` in force here |
| `cells`, `rowIndex`, `cellIndex`, `insertRow(index = -1)`, `deleteRow(index)`, `insertCell(index = -1)`, `deleteCell(index)` | of a table, its row groups and rows (its rows: `querySelectorAll("tr")`) |
| `valueAsDate` | a date, month, week or time field as an `internal.date` `DateTime` (UTC), or null |
| `getBBox()`, `getTotalLength()`, `getPointAtLength(distance)` | of a shape in an `<svg>`, in its own units: its box, the length of its outline, a point `[x, y]` on it |
| `toDataURL(type, quality)`, `toBlob(type, quality)` | a `<canvas>` as a picture file: a `data:` address, or its bytes; a PNG without a `type` (an app writes only PNG, a browser also `"image/jpeg"`) |
| `matches(selector)`, `contains(other)`, `replaceWith(other)` | whether the element matches a CSS selector; whether `other` is it or inside it; put `other` where it is and take it out |
| `rects()` | one `[x, y, width, height]` per line for an element inside a line of text, else its one box (`getClientRects()`) |
| `clientWidth`, `clientHeight`, `scrollWidth`, `scrollHeight` | the size inside the border, and of all that can be scrolled to, in whole pixels (an app's scrollbars take no room unless the page styles them; a browser's may) |
| `dispatchEvent(kind, data = "")`, `animate(frames, ms, ...)`, `getAnimations()` | see [events of your own](#events-of-your-own) and [animations](#animations) |
| `selectionStart`, `selectionEnd`, `selectionDirection`, `setSelectionRange(start, end, direction = "forward")`, `select()` | for a text field: where what is selected in it starts and ends, in characters (the caret's place, twice, when nothing is; -1 for other elements, and in a browser for fields of numbers and e-mail addresses; both can be set), and `"backward"` when the caret is at its start; select a part (the same number twice: put the caret there); give it the focus and select all |
| `setRangeText(text, start, end, mode = "preserve")` | puts text in the place of a part of a text field (without `start` and `end`: of what is selected); then selected: the new text (`"select"`), nothing (`"start"`, `"end"`), or what was |
| `scrollTop`, `scrollLeft`, `scrollTo(x, y, behavior = "auto")`, `scrollIntoView()` | how far the inside of an element that scrolls (`overflow: auto`) is scrolled down or to the left (setting it scrolls); scrolling it there (`behavior` `"smooth"`: gliding); scroll the page and the elements around this one until it is in view |
| `rect()` | where the element's box is now: `[x, y, width, height]`, x and y from the top-left corner of the view (`getBoundingClientRect()`) |
| `engineNode` | the element's box as the app engine keeps it: `x`, `y` (from the top-left corner of the page), `w`, `h`, and `id`, `kind` (1: element, 3: text), `tag`, `text`, `children`; in app mode the engine's own node |
| `width`, `height` | of a `<canvas>` (its pixels; setting one empties it) or of an `<img>` as it is laid out |
| `naturalWidth`, `naturalHeight`, `currentSrc` | of an `<img>`: the size of its picture, and the address of the one shown (from `src`, `srcset` or a `<source>`; in a browser the whole address) |
| `getContext("2d")` / `getContext` | the drawing context of a `<canvas>` (see [canvas](#canvas-frames-keys-and-the-mouse)) |
| `raw` | the browser's own object, for JavaScript code |
| `Element.of(raw)`, `Element.orNull(raw)` | the `Element` for a browser object that JavaScript code gave; `orNull` gives `null` when it is `null` |

The same element is always the same `Element`, so `a == b` asks whether they are the same one.

### `Event`

A handler given to `addEventListener` gets an `Event`: `kind` (`"click"`), `target` (the element, or `null`),
`key` (`"Enter"`, `"a"`; empty for other events), `x` and `y` (the mouse, in pixels), `ctrl`,
`shift`, `alt`, `preventDefault()` (do not follow the link, do not send the form), `defaultPrevented`, `repeat` (a held key told again), `isComposing` (an input method is composing: its Enter does not send),
`movementX` and `movementY` (mouse moves), `timeStamp` (milliseconds since the start), `stop()`
(do not tell the elements around), `files` (for `drop`: the files dropped; for `paste`: the files copied, or the picture as `image.png`), `name` (for
`animationend`: the animation; for `transitionend`: the property), `inputType` and `data` (for
`beforeinput` and `input` of a text field or an element that is edited: `"insertText"`,
`"insertLineBreak"`, `"deleteContentBackward"`, `"insertFromPaste"`, `"historyUndo"`, ... and the text put in;
`preventDefault()` in `beforeinput` stops the change; `data` is also the text of the composition
events and of a drag inside the page, and for `paste` the text on the clipboard), `html` (for
`paste`: the HTML on the clipboard, "" when it has only text; for dragging what is selected: its
HTML), `submitter` (for `submit`: the button that sends the form), `oldState` and `newState` (for `toggle`
and `beforetoggle`: `"open"` or `"closed"`), `command` and `source` (for `command`: the button's `command`,
and the button), `raw`. A pointer event also says `pointer` (`"mouse"`, `"touch"`, `"pen"`), `pointerId`,
`pressure` (0 to 1) and, for a pen, `tiltX` and `tiltY` (degrees). For the animation and transition
events also `elapsedTime` and `pseudoElement`; for `scrollsnapchange` and `scrollsnapchanging` (what a
`scroll-snap-type` box stops at changed, or will when it is let go) `snapTargetBlock` and
`snapTargetInline`. `scrollend` comes when a scrolling is over.

```avw
const form = document.querySelector("form")
form?.addEventListener("submit", event => {
    event.preventDefault()
    const field = document.querySelector("#name")
    if (field != null && field.value.trim() == "") {
        field.classList.add("missing")
        field.focus()
    }
})
document.addEventListener("keydown", event => {
    if (event.key == "Escape") { document.querySelector("dialog")?.remove() }
})
```

### Events of your own

`element.dispatchEvent(kind, data = "")` (also on `document`; on `window` only its own handlers run) runs the handlers for
`kind` on the element, then on the elements around it, the document and the window; each gets
the text as `event.data` (use `json.stringify` for more than text). It returns `false` when a
handler called `preventDefault()`.

`addEventListener(event, handler, once: true)` runs the handler one time; `capture: true` runs
it on the way in (from the window to the element), before the other handlers.

```avw
const cart = document.querySelector("#cart")
cart?.addEventListener("added", event => print("added", event.data), once: true)
cart?.dispatchEvent("added", "Apples")
```

`queueMicrotask(action)` runs `action` right after the handler or timer that is running.

### Observers

Each takes the function it calls; `observe(element)` starts it, `disconnect()` ends it. The
calls are batched: changes in a microtask, sizes and visibility after layout, before the page is
drawn. In an app, `--wait` and `--frames` tell them too.

| | |
|---|---|
| `new ResizeObserver(entries => ...)` | `observe` / `unobserve`; a `ResizeEntry` has `target`, `width`, `height` (inside the padding), `borderWidth`, `borderHeight`; also told once when it starts |
| `new IntersectionObserver(entries => ..., threshold, rootMargin, root)` | `observe` / `unobserve`; `threshold` a list of ratios (`[0.0]`), `rootMargin` in pixels on all sides, `root` an element (else the window); an `IntersectionEntry` has `target`, `isIntersecting`, `intersectionRatio`, `rect` |
| `new MutationObserver(records => ...)` | `observe(element, childList: true, attributes: true, subtree: true, attributeFilter: [...])`, `takeRecords()`; a `MutationRecord` has `kind` (`"childList"`, `"attributes"`), `target`, `attributeName`, `oldValue` (of the attribute, `null` when it was new), `addedNodes`, `removedNodes` (elements only; an app gives one record per node) |

### Animations

`element.animate(frames, ms, delay = 0.0, easing = "linear", iterations = 1.0, direction =
"normal", fill = "none")` runs keyframes given as lists of declarations; `offset: 0.3` in one
places it, else they are spread evenly. `Math.INFINITY` iterations go on for ever.

```avw
const box = document.querySelector("#box")!
const fade = box.animate(["opacity: 0", "opacity: 1"], 300.0, easing: "ease-out", fill: "forwards")
fade.addEventListener("finish", event => print("shown"))
```

An `Animation` has `play()`, `pause()`, `reverse()`, `finish()`, `cancel()`, `currentTime`,
`playbackRate`, `playState` (`"idle"`, `"running"`, `"paused"`, `"finished"`), `target` and the
events `"finish"` and `"cancel"`. With `timeline: new ScrollTimeline(source, axis)` or
`new ViewTimeline(subject, axis, inset)` it goes by scrolling instead of the clock, from `rangeStart` to
`rangeEnd` (`"entry 20%"`); `ms` can be left out, `currentTime` is in percent, and an `offset` can be a
place too (`offset: entry 0%`). `pseudoElement: "::before"` moves that part of the element.
`getAnimations()` gives those that `animate` made and that
still show (CSS animations and transitions are not among them).

### Components

One piece of page used many times, each with its own text, is written once in a
`<template>` (HTML's own element: the browser does not show what it holds) and copied by the
web script. `fill` puts text into the copy's elements marked `data-slot`; anything else is set
with the usual names. The shop example makes its three product cards this way:

```avp
<section id="cards"></section>
<template id="card">
  <article class="card"><h2 data-slot="title"></h2><p data-slot="text"></p><button>More</button></article>
</template>
```

```avw
class Card {
    declare {
        title: string
        text: string
    }
}
const list = document.querySelector("#cards")
for (const c of [Card { title: "Apples", text: "Fresh" }, Card { title: "Bread", text: "Baked today" }]) {
    const card = document.template("card").clone()
    card.fill([("title", c.title), ("text", c.text)])
    card.setData("title", c.title)
    list?.append(card)
}
```

The copies exist once the script has run (in an app as in a browser). A picture that only a
script names (`setAttribute("src", "bread.png")`) must be named in the page too, so that it
is built with it: `<link rel="preload" href="bread.png" as="image">`.

### `window`

`window.width`, `window.height` (the inside of the window), `scrollX`, `scrollY`,
`scrollTo(x, y, behavior = "auto")` (`"smooth"`: gliding there), `location` (`href`, which can be set to go elsewhere, `path`, `hash`,
`search`, `host`, `origin`, `reload()`), `on(event, handler)` / `off` (`"resize"`, `"scroll"`,
`"drop"`, `"message"`), `alert(message)`, `confirm(question)`, `prompt(question, fallback = "")` (the text
typed, or `null` when cancelled). `open(url)` opens another page of the app in a window of its
own and gives an `OpenedWindow` (`postMessage(text)`, `close()`, `closed`), or null when it did not
open; `opener` is the window that opened this one (or null), `close()` closes this one; a message
comes as a `"message"` event with the text in `data` ([several windows](apps.md#several-windows)).

`window` also has:

| | |
|---|---|
| `window.devicePixelRatio`, `window.scrollBy(x, y, behavior = "auto")` | device pixels to a CSS pixel; scroll from where the page is |
| `window.matchMedia(query)` | a `MediaQuery`: `media`, `matches`, and a `"change"` event |
| `window.history` | `pushState(state, url)`, `replaceState(state, url)` (`state` is text), `back()`, `forward()`, `go(delta)`, `state`, `length`; going back or forward is a `"popstate"` event with the state in `data` |
| `window.navigator` | `language`, `languages`, `onLine` (an app: always `true`), `clipboard.readText()` / `writeText(text)`, `clipboard.readImage()` / `writeImage(png)` (a picture as the bytes of a PNG file, `[]` when there is none, as `canvas.toBlob()` gives them); a browser asks first and may give `""` or `[]` |
| `window.print()` | the browser's print dialog; an app only says it cannot |
| `"DOMContentLoaded"` (also on `document`), `"load"` | the page is there; its pictures are too. A page's scripts run before both, with the page already read |
| `"beforeunload"`, `"pagehide"` | before the window closes: `preventDefault()` in the first keeps it open (an app may ask with `confirm` there; a browser asks itself); the second comes when it does close |
| `"focus"`, `"blur"`, `document.hasFocus()` | whether the window has the keyboard |
| `window.screen` | `width`, `height`, `availWidth`, `availHeight` (without the taskbar) of the screen the window is on |
| `window.screenX`, `screenY`, `outerWidth`, `outerHeight`, `moveTo(x, y)`, `resizeTo(width, height)` | where the window is and its size with its frame; moving and sizing it (in a browser only a window that `open` opened) |

An element can fill the screen: `element.requestFullscreen()` until `document.exitFullscreen()` or Escape
(`document.fullscreenElement`, the event `"fullscreenchange"`, `:fullscreen` in styles). It can also hold the
mouse, as a game that turns the view does: after `element.requestPointerLock()` the mouse is hidden and its
moves come as `movementX` and `movementY` only, until `document.exitPointerLock()` or Escape
(`document.pointerLockElement`, `"pointerlockchange"`). A browser does both only after a click or a key.

```avw
document.querySelector("#play")?.addEventListener("click", event => document.querySelector("canvas")?.requestFullscreen())
let saved = true
window.addEventListener("beforeunload", event => { if (!saved) { event.preventDefault() } })
```

A link to `#id` scrolls to that element, which then matches `:target`, and is a `"hashchange"`
event; so is setting `window.location.hash`. An app keeps its addresses itself (`app://app/...`,
for this run only), and `location.href` takes only addresses of the app.

`new URL(url, base = "")` takes an address apart (`href`, `protocol`, `username`, `password`,
`host`, `hostname`, `port`, `origin`, `path`, `search`, `hash`, `searchParams`) and throws for
text that is none. `new URLSearchParams(query = "")` has `get`, `getAll`, `has`, `set`, `append`,
`delete`, `entries()`, `size` and `toString()`.

```avw
const url = new URL("/find?q=apples", window.location.href)
print(url.path, url.searchParams.get("q"))
window.history.pushState("list", "?page=2")
window.addEventListener("popstate", event => print("back to", window.location.search))
```

### Names of the browser

Where Aevium has its own name, the compiler's error says it: `setTimeout` is `after`,
`setInterval` is `every`, `localStorage` is `storage`, `getBoundingClientRect()` is `rect()`,
`innerWidth` is `window.width`, `innerText` is `textContent`, `className` is `classList`,
`dataset` is `data()`, `insertBefore` is `before()` / `after()`, `event.type` is `kind`,
`stopPropagation()` is `stop()`, `detail` is `data`, `pathname` is `path`.

### `app`

The program's own pieces of the system. In an [app](apps.md#dialogs-menus-and-the-system) they
are the system's; in a browser only some exist, and the others do nothing:

| | In an app | In a browser |
|---|---|---|
| `app.openFile(title = "", filters = [])` | the system's open dialog: the path chosen, or `null`; `filters` are (name, patterns) pairs: `[("Pictures", "*.png;*.jpg")]` | `null` (a page cannot see paths: use `<input type="file">`) |
| `app.saveFile(title = "", name = "", filters = [])` | the save dialog (`name` proposed): the path, or `null` | `null` |
| `app.open(target)` | opens a file or an address with its program (the browser, the mail program, ...): whether it worked. A file that is a program is started: for an address that comes from someone else, check first that it starts with `https://` | the address in a new tab: `true` when the tab opened, `false` when the browser blocked it |
| `app.menu(items, onPick)` | the window's menu bar: `MenuItem { label, id, items }` (`label: "-"` is a line); `onPick(id)` runs for the item picked | nothing |
| `app.notify(title, text)` | a notification of the system | a notification, when the site may show them (the browser asks once) |
| `app.tray(tooltip, onClick)` | an icon in the notification area; a click on it runs `onClick` | nothing |
| `app.minimize()`, `app.maximize()`, `app.restore()`, `app.maximized` | the window as an icon in the taskbar, as large as the screen, as it was before; whether it is that large | nothing; `false` |
| `app.stayOnTop(on)` | keeps the window above those of other programs | nothing |
| `app.keepAwake(on)` | keeps the screen from going dark | the same, while the page is seen |

A sound: `new Audio("ding.wav")` (the browser's `Audio`; in an app a WAV file built into
the program), `play()` (it does not wait for the end), `pause()`, `src`, `volume`, `muted`, `loop`, `currentTime`,
`duration`, `paused`, `ended`, `addEventListener` (`"ended"`, `"play"`, `"pause"`, `"volumechange"`, `"error"`).

Files dropped on the page are a `"drop"` event (on the element under them, then the elements
around it, the document and the window) with `files`: their `name`, `path` (in a browser the name
again), `bytes()` and `text()`. The browser does not open them where a page listens for `drop`.

```avw
app.menu([
    MenuItem { label: "File", items: [MenuItem { label: "Open...", id: "open" }, MenuItem { label: "-" }, MenuItem { label: "Help", id: "help" }] },
], (id: string) => {
    if (id == "open") {
        const path = app.openFile("Open a picture", [("Pictures", "*.png;*.jpg")])
        if (path != null) { print(path) }
    }
    if (id == "help") { app.open("https://example.com/help") }
})
document.body.addEventListener("drop", event => print(event.files.map(file => file.name).join(", ")))
```

### Addresses for bytes

A script that holds the bytes of a file (a picture, a font) can give them an address, for
`<img src>` and `url()`:

| | |
|---|---|
| `objectUrl(data, type)` | an address for the bytes (`u8[]`); `type` is the kind, such as `"image/png"` |
| `objectSize(url)` | `[width, height]` of the picture behind such an address, in an app; `[0, 0]` in a browser, or when it is not a picture |
| `revokeObjectUrl(url)` | the address is no longer used: an app forgets the bytes; in a browser the address holds the bytes itself, so nothing happens |

```avw
const answer = fetch("/logo.png")
const url = objectUrl(answer.bytes(), "image/png")
document.querySelector("img")?.setAttribute("src", url)
```

### `fetch`

`fetch(url)` asks a server and waits for the answer without stopping the page; the function
that calls it waits too (Aevium works that out, so a web script writes no `async` or `await`:
since language 0.7 they are refused, E0131). Options are a `FetchOptions`: `method` (default `"GET"`), `headers` as (name,
value) pairs, `body`. It throws only when no answer came at all; look at `ok` and `status` for
the rest. A `Response` has `ok`, `status`, `url`, `header(name)`, `text()` and `json()` (an
`any`; for typed data, `const items: Item[] = json.parse(answer.text())`).

```avw
class Item {
    declare {
        name: string
        price: number
    }
}

function load(): Item[] {
    const answer = fetch("/api/items")
    if (!answer.ok) { return [] }
    const items: Item[] = json.parse(answer.text())
    return items
}

function send(item: Item): integer {
    const answer = fetch("/api/items", FetchOptions {
        method: "POST",
        headers: [("Content-Type", "application/json")],
        body: json.stringify(item),
    })
    return answer.status
}

const list = document.querySelector("#items")
for (const item of load()) {
    const li = document.createElement("li")
    li.textContent = `${item.name}: ${item.price}`
    list?.append(li)
}
```

### `storage`, timers and `console`

- `storage.get(key)` (text or `null`), `storage.set(key, text)`, `storage.remove(key)`,
  `storage.clear()`: text the browser keeps for the site between visits (`localStorage`).
- `after(ms, action)` runs `action` once, later; `every(ms, action)` again and again. Both give a
  `Timer` with `stop()`. A repeating timer does not make up for the times it missed (the computer
  slept, `action` takes longer than `ms`): it runs once and keeps its rhythm.
- `print(...)`, `warn(...)`, `error(...)`: the browser's developer tools. (`console.log` and its
  family are error E0131.)

```avw
const saved = storage.get("visits")
const visits = if (saved == null) { 1 } else { integer(saved) + 1 }
storage.set("visits", `${visits}`)
print("visit", visits)
let seconds = 0
const clock = every(1000, () => { seconds += 1 })
after(10000, () => clock.stop())
```

An error nobody catches is shown in the browser's console with the Aevium message.

### Canvas, frames, keys and the mouse

For drawing and games. `canvas.getContext("2d")` gives a `CanvasContext` with the browser's
names, as the browser spells them (`fillRect`); the same
script draws in a browser and in an [app](apps.md#canvas-and-games).

| `CanvasContext` | |
|---|---|
| `canvas.getContext("2d", { alpha: false })` | nothing shows through the canvas: its clear pixels are black |
| `fillStyle`, `strokeStyle` | CSS colors (`"#e63946"`, `"rgba(0, 0, 0, 0.5)"`), or a gradient or pattern (reading gives back what was set) |
| `createLinearGradient(x0, y0, x1, y1)`, `createRadialGradient(x0, y0, r0, x1, y1, r1)`, `createConicGradient(from, x, y)` | a `CanvasGradient`; `addColorStop(offset, color)` puts a color at 0 to 1 of it (another offset, or no color: an error) |
| `createPattern(img, repetition)` | a `CanvasPattern`: an `<img>` or `<canvas>` repeated (`"repeat"`, `"repeat-x"`, `"repeat-y"`, `"no-repeat"`), null when the picture is missing; `setTransform([a, b, c, d, e, f])` moves, turns and sizes it |
| `lineWidth`, `lineCap`, `lineJoin`, `miterLimit`, `setLineDash(lengths)`, `getLineDash()`, `lineDashOffset` | lines and their ends and corners; dashes: drawn and empty lengths in turn |
| `globalAlpha`, `globalCompositeOperation` | how much of it shows, and how it is mixed with what is there (`"multiply"`, `"destination-out"`, all 26 of them) |
| `shadowColor`, `shadowBlur`, `shadowOffsetX`, `shadowOffsetY` | a shadow under everything drawn |
| `filter` | the functions of CSS `filter`: `"blur(3px) saturate(2)"` |
| `fillRect`, `strokeRect`, `clearRect` `(x, y, w, h)` | |
| `beginPath()`, `moveTo`, `lineTo`, `quadraticCurveTo`, `bezierCurveTo`, `arc(x, y, r, from, to, counter = false)`, `arcTo`, `ellipse(x, y, rx, ry, turn, from, to, counter = false)`, `rect`, `roundRect(x, y, w, h, radii)`, `closePath()` | paths; angles in radians; `radii`: one, or up to four in a list, from the top left clockwise |
| `fill()`, `stroke()`, `clip()` | the path, or a `Path2D` given to them; `fill` and `clip` also take `"evenodd"` |
| `isPointInPath(x, y)`, `isPointInStroke(x, y)` | whether a canvas pixel is inside the path or on its lines; also with a `Path2D` first |
| `new Path2D()`, `new Path2D(path)`, `new Path2D("M0 0 L9 9")` | a path to draw again and again, with the path names above and `addPath(path, transform)` |
| `font` (`"italic bold 14px Georgia, serif"`), `textAlign`, `textBaseline`, `direction`, `lang`, `letterSpacing`, `wordSpacing`, `fontKerning`, `fontStretch`, `fontVariantCaps`, `textRendering` | how text looks |
| `fillText(text, x, y, maxWidth)`, `strokeText(text, x, y, maxWidth)` | a line of text, or the lines around its letters; narrower letters when it is wider than `maxWidth` (may be left out) |
| `measureText(text)` | a `TextMetrics`: `width`, the box around the letters (`actualBoundingBoxLeft`, ...`Right`, ...`Ascent`, ...`Descent`), the font's (`fontBoundingBoxAscent`, ...`Descent`) and `hangingBaseline`, `alphabeticBaseline`, `ideographicBaseline` |
| `drawImage(img, x, y)`, `(img, x, y, w, h)`, `(img, sx, sy, sw, sh, dx, dy, dw, dh)` | an `<img>` (it may be `hidden`) or `<canvas>` of the page: whole, sized, or a part of it (a sprite sheet) |
| `imageSmoothingEnabled`, `imageSmoothingQuality` | whether pictures are smoothed when they are sized (they are; `false`: the nearest pixel) and how well |
| `save()`, `restore()`, `translate`, `rotate`, `scale`, `transform(a, b, c, d, e, f)`, `setTransform(a, b, c, d, e, f)`, `resetTransform()`, `getTransform()` | `getTransform` gives `[a, b, c, d, e, f]` |
| `reset()`, `isContextLost()`, `getContextAttributes()` | starts over with an empty canvas; whether it can be drawn on; what `getContext` was told |
| `createImageData(w, h)`, `getImageData(x, y, w, h)`, `putImageData(data, x, y)` | pixels as an `ImageData` (`width`, `height`, `data`: red, green, blue, alpha); four more numbers put only a part of them |
| `drawFocusIfNeeded(element)` | the ring around the path while `element` has the focus |

- `canvas.getContext("webgl2")` (or `"webgl"`): the GPU. The context is then a `gpu.Context`
  with WebGL 2's calls, as WebGL writes them (`gl.bufferData`), and the numbers as `gpu.ARRAY_BUFFER`, ... (`import * as gpu from
  internal.gpu`): see [internal.gpu](internal-gpu.md). In a browser it is the browser's WebGL 2
  (its drawing buffer kept between frames); in an [app](apps.md#the-gpu-getcontextwebgl2),
  OpenGL drawing into the canvas's pixels. A canvas has one kind of context: the 2D calls of a
  `"webgl2"` context, and the GPU calls of a `"2d"` one, are errors. `examples/web/cube` is a
  lit, textured cube that runs both ways from the same files.
- WebGPU: `import * as webgpu from internal.webgpu` and `canvas.getContext("webgpu")`
  ([internal.webgpu](internal-webgpu.md)). `webgpuErrors()` gives the browser's messages about
  GPU mistakes since the last call, `""` when there were none.
- `requestAnimationFrame(callback)`: `callback(time)` runs before the next
  frame is drawn (time in milliseconds), once; a game asks again from inside it.
  `cancelAnimationFrame(id)` forgets one.
- `keys.down("ArrowLeft")`: whether a key is held now (`"a"` in any case, `" "` for Space).
- `mouse.x`, `mouse.y` (in the window), `mouse.down`, `mouse.buttons`.
- `gamepads`: up to four pads (the browser's Gamepad API with the standard layout; in an app,
  XInput on Windows, `/dev/input` on Linux, GameController on macOS). `gamepads.count()` (one more than
  the last connected slot; 0 for none), `gamepads.connected(i)`, `gamepads.button(i, name)`
  (`"a"`, `"b"`, `"x"`, `"y"`, `"left_shoulder"`, `"right_shoulder"`, `"back"`, `"start"`,
  `"left_stick"`, `"right_stick"`, `"up"`, `"down"`, `"left"`, `"right"`),
  `gamepads.axis(i, name)` (`"left_x"`, `"left_y"`, `"right_x"`, `"right_y"` from -1.0 to 1.0,
  left and up negative, values within 0.15 of the middle read 0.0; `"left_trigger"`,
  `"right_trigger"` from 0.0 to 1.0) and `gamepads.vibrate(i, low, high)` (0.0 to 1.0, 200 ms).
  A missing pad or an unknown name gives false / 0.0. `--pad` and `--pad-axis` drive it in
  tests (see the options in [apps](apps.md)). Like `keys.down("ArrowLeft")`:
  `if (gamepads.axis(0, "left_x") < 0.0 || gamepads.button(0, "left")) { x -= 4.0 }`.

```avw
const board = document.querySelector("#board")
let x = 0.0
function step(time: number) {
    if (keys.down("ArrowRight")) { x += 4.0 }
    if (board != null) {
        const g = board.getContext("2d")
        g.clearRect(0.0, 0.0, board.width, board.height)
        g.fillStyle = "#fca311"
        g.fillRect(x, 100.0, 40.0, 10.0)
    }
    requestAnimationFrame(step)
}
requestAnimationFrame(step)
```

#### The GPU drivers underneath

A `gpu.Context` and the objects of `internal.webgpu` do their work through a driver object; in a
web script it calls the browser. A script normally uses the WebGL and WebGPU names on the left.
The driver's own methods are there for code that works with `gl.rawDriver` (a `gpu.Driver`) or
writes a driver of its own. They take objects as plain numbers.

| `gpu.Context` | `gpu.Driver` method |
|---|---|
| `getShaderParameter`, `getShaderInfoLog` | `shaderParameter(shader, name)`, `shaderInfoLog(shader)` |
| `getProgramParameter`, `getProgramInfoLog` | `programParameter(program, name)`, `programInfoLog(program)` |
| `getAttribLocation` | `attribLocation(program, name)` |
| `getUniformLocation`, `getUniformBlockIndex` | `uniformLocation(program, name)`, `uniformBlockIndex(program, name)` |
| `uniform1i` ... `uniform4i`, `uniform1f` ... `uniform4f` | `uniformI(location, count, a, b, c, d)`, `uniformF(location, count, a, b, c, d)` |
| `uniform1iv`, `uniform1fv` ... `uniform4fv` | `uniformIv(location, size, data)`, `uniformFv(location, size, data)` |
| `uniformMatrix2fv` ... `uniformMatrix4fv` | `uniformMatrix(location, n, data)` |
| `bufferData`, `bufferDataU8`, `bufferDataU32`, `bufferSubData` | `bufferDataF32`, `bufferDataU8`, `bufferDataU32`, `bufferSubDataF32` |
| `pixelStorei` | `pixelStoreI(name, value)` |
| `stencilMask` | `stencilMaskSeparate(face, mask)` |

| `internal.webgpu` | `webgpu.Backend` method |
|---|---|
| `adapter.info` | `adapterInfo()` |
| `device.queue.writeBuffer` | `writeBufferF32(buffer, offset, data)` (also `U8`, `U32`, `I32`) |
| `buffer.getMappedRange()`, `getMappedRangeF32()`, `getMappedRangeU32()` | `mappedU8`, `mappedF32`, `mappedU32` |
| `buffer.destroy()`, `texture.destroy()` | `destroyBuffer(buffer)`, `destroyTexture(texture)` |
| `pipeline.getBindGroupLayout(index)` | `bindGroupLayout(pipeline, index)` |
| `webgpu.preferredCanvasFormat()` | `preferredFormat()` |

## Commands

- `av build page.avp` / `av build` (in a project whose `entry` is a page): the site in `dist/`.
  If the project's `control/config.avc` says `kind = "app"` (see [apps](apps.md)), plain `av build`
  makes a native program instead, and `av build --web` makes the site.
  `av build x.avs` and `av build x.avw` build one style or script. `--out folder` writes
  elsewhere. Web files are always built for the browser (`--target` is refused).
- `av check` does the same without writing anything: the web scripts are compiled and checked,
  and the addresses in pages and styles are checked as described above. It also warns about names no browser
  reads: a CSS property, value or pseudo-class (`W0662`), an element or attribute (`W0663`).
- `av serve [folder|page] [--port 8080]`: builds, then serves the built site on
  `http://localhost:8080` (this computer only) with a small server, until Ctrl+C. It looks at
  the site's files four times a second and builds again when one changed (a request that comes
  first also builds). Open pages follow by themselves (live reload): after a build they reload,
  or, when only styles changed, swap their stylesheets without reloading. For that the server adds
  a small script to every page it sends (the built files in the output folder do not have it); it
  listens to `/__av/events` (Server-Sent Events) and reloads too when it connects again to a
  server that has built since. A page that cannot be built is shown as an error page, which comes
  back as the page once the mistake is fixed. `--port 0` lets the system choose a free port (the
  `Serving` line says which). The server only sends files (`GET`); other requests get 405.
- `av new name --web` makes a project with `src/index.avp`, `src/style.avs` and `src/app.avw`;
  `av init --web` adds them to a folder.
- `av fmt` formats web scripts like other code and leaves pages and styles as they are.
- `av run page.avp` explains that a page runs in a browser: use `av serve`.

## Mistakes and their codes

| Code | |
|---|---|
| `E0610` | a page or style names a page, style or web script that does not exist |
| `E0650` | a page or style names a page, style or web script outside the site's folder |
| `E0651` | a page has code inside it (`<script>` with code, `onclick=...`): write it in the `.avw` and attach events with `element.addEventListener(...)` (language 0.7) |
| `E0652` | a page or style names a built file (`app.js`, `shop.css`, `page.html`) where the source file exists: write `app.avw`, `shop.avs`, `page.avp`; `av fix --step 0.7` rewrites them (language 0.7) |
| `W0016` | `setAttribute` with `"id"`, `"class"`, `"style"` or `"hidden"` as a literal name: use `id`, `classList`, `style`, `hidden` |
| `E0640` | a web script imports a library module that needs what a page has not (files, processes) |
| `E0641` | a web script imports an npm package or a Python module |
| `W0662` | (`av check` only) a style has a property, value, pseudo-class or pseudo-element that CSS does not have |
| `W0663` | (`av check` only) a page has an element or attribute that HTML does not have. A name with a dash, `:` or `@` in it (`hx-get`) is taken for a script library's |

Neither warning changes the build: the browser reads the HTML and the CSS as they are written.
Mistakes in web scripts have the compiler's usual codes.

```avp fails name=broken.avp
<!doctype html>
<link rel="stylesheet" href="look.avs">
<script src="./app.avw"></script>
```

```text
error[E0610]: `look.avs` does not exist
  --> broken.avp:2:30
   |
 2 | <link rel="stylesheet" href="look.avs">
   |                              ^^^^^^^^ the page names this file
   |
   = note: looked for `look.avs`

error[E0610]: `./app.avw` does not exist
  --> broken.avp:3:14
   |
 3 | <script src="./app.avw"></script>
   |              ^^^^^^^^^ the page names this file
   |
   = note: looked for `app.avw`
```

## What is not there yet

- `json<T>()` on a `Response`: `json.parse<T>(answer.text())` instead.
- Only the browser's most used parts are typed; anything else is reached with `raw` and
  `import ... from js "./file.mjs"`.
- `av serve` serves files only (no server code); live reload cannot be turned off yet. It answers requests for `localhost`
  and `127.0.0.1` only (403 for another host name), so that no page of another site can read yours.
- Editors: pages and styles are edited as HTML and CSS (with the editor's own HTML and CSS
  support); the Aevium extension adds the messages above.
