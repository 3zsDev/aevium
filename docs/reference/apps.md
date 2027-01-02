# Apps: a page as a program

A page (`.avp`, HTML), its styles (`.avs`, CSS) and its web scripts (`.avw`) can become a
web site for a browser ([the web side](web.md)) or an **app**: an ordinary Aevium program that
shows the page with Aevium's own engine. No browser and no system web view is involved: the
page is read when the program is compiled, and the engine that styles, lays out and draws it is
Aevium code compiled into the program, like the rest of it. The same three files make both;
`--app` chooses.

```text
av build --app index.avp [--out folder]         a native program in dist/ (index.exe)
dist/index.exe                                  open the page in a window
av run --app index.avp                          build it and open the window
av run --app index.avp -- --render page.png     the interpreter: run the app, draw the page
dist/index.exe --render page.png                the built program does the same
av check --app index.avp                        check it (and list the CSS it does not draw)
```

In a project whose `entry` is a page (`av new name --web`), the page can be left out:
`av run --app -- --render page.png`. `av build --app` builds native code with Aevium's own x86 backend
(Windows and Linux on x86-64; no C compiler; elsewhere the C route) unless `--target`
says otherwise (`-t native` is the C route); the native program needs no `av`, no HTML file and no CSS file next to it.
A project whose page is meant to be an app can say so once, in `control/config.avc`:

```text
[build]
kind = "app"        // `av run`, `av build`, `av check` make the app; `--web` makes the site
```

The first build compiles the engine too and takes about 40 seconds. `av run --app` keeps the program until its code
(`.avw`, `.av`, files built in) changes: until then it starts at once, also after a change to a page or a style; after a
change to the code the build takes as long as the first. While the window is open, a saved style sheet shows in it at once, and a saved
page starts the program again. After a change to the code, close the window and run it again.

The program opens a window titled with the page's title. It draws text with the system's fonts, and it also draws
the page into a picture and takes clicks, keys and mouse moves from its command line, which is how tests drive it.

- [What happens](#what-happens)
- [The window](#the-window)
- [The command line of an app](#the-command-line-of-an-app)
- [Web scripts in an app](#web-scripts-in-an-app) ([dialogs, menus and the system](#dialogs-menus-and-the-system), [canvas and games](#canvas-and-games))
- [The CSS an app understands](#the-css-an-app-understands)
- [Text and pictures](#text-and-pictures) ([files built in](#files-built-in))
- [Mistakes](#mistakes)
- [What is not there yet](#what-is-not-there-yet)

## What happens

1. **At compile time** `av` reads the page into a tree of elements and text, and its styles
   (`<link rel="stylesheet" href="...">` and `<style>` blocks, in the order of the page, after
   the engine's own defaults) into rules. Both go into the program as data. The sizes of the
   page's pictures (PNG, JPEG, BMP, GIF, WebP) are read too and built into the program.
2. **When the program starts** the tree is made, then the page's web scripts run their
   statements at the top of the file (as in a browser when the page has loaded).
3. **When the page is shown** (`--render`, `--dump`, `--pixel`, a click at a point) the engine
   works out the style of every element (the cascade), lays out the page (a box for every
   element), and paints it into a picture of RGB pixels.

The engine is written in Aevium: `lib/ui/page/dom.av` (the tree and CSS selectors), `style/css.av` (the
cascade), `layout/layout.av`, `paint/paint.av` (the bitmap font, drawing, PNG), and `page/web.av` (the names
web scripts use). The engine modules use no `any` values, interfaces or `internal.json`, so
they can move to every target (only `web.av` has the few `any` of the browser's names: `raw`,
`json()`).

## The window

On Windows (and on Linux and macOS, see below) a native app with no action on its command line opens a window (only the settings
`--size`, `--storage`, `--scale`, `--bitmap-font` may be given; `--window` opens it after
actions). Its inside is 800 x 600
pixels (or `--size`), its title is `document.title` and follows it. It is drawn with the
system's C libraries (user32, gdi32: `lib/ui/desktop/windowWindows.av`), the page as one picture.

- **Scale**: on a screen scaled by Windows (125 %, 150 %, 200 % ...) the page keeps its size in
  CSS pixels and is drawn with the screen's own pixels (`1px` is 1.5 of them at 150 %), so text
  and corners stay sharp; moved to a screen of another scale, the window follows it (`window.width`
  and the mouse stay in CSS pixels).
- **Size**: when the window changes size, the page is laid out again at the new width (and
  `@media` follows); `window.addEventListener("resize", ...)` runs.
- **Mouse**: the element under the pointer matches `:hover` (and every element around it), the
  one the button is held on `:active`; a press and release on the same element is a `click`
  (`mousedown`, `mouseup` and `mousemove` reach handlers too). The pointer is a hand over links
  and buttons, a text cursor over fields. The wheel scrolls the element under the pointer that scrolls (`overflow: auto`), else the page when it is taller than the
  window (`window.scrollY`, `window.addEventListener("scroll", ...)`); the scrollbar of such an element
  (a thin bar over its right edge) can be dragged, or pressed beside its thumb.
- **Keyboard**: a click on a field, link or button, or Tab and Shift+Tab, move the focus
  (`:focus`, `:focus-visible`, `:focus-within`; `focus` and `blur` events on the element,
  `focusout` and `focusin` that go to the elements around it); keyboard focus shows a ring, text
  fields always do, and a page that sets the element's `outline` (`:focus-visible { outline: ... }`,
  or `outline: none`) gets that instead of the ring. Tab visits elements with a positive `tabindex`
  first (by its value), then links, buttons, fields, the `<summary>` of a `<details>`,
  `contenteditable` elements and `tabindex="0"` in page order, and goes round at the ends;
  `tabindex="-1"` is for `focus()` and clicks only; disabled, `display: none`, `visibility:
  hidden`, `inert` elements and what a closed `<details>` holds are skipped. The focused element
  is scrolled into view. Alt and a character go to the element whose `accesskey` is that one
  character, and click it (the last such element, a label's control, not a `<textarea>`), as Chrome does. The first element marked
  `autofocus` has the focus when the page appears. An element's `title` (or that of the nearest element around it) shows as a
  tooltip when the mouse rests on it.
  Typing goes into `<input>` (text, email, number: digits and signs only, password: shown as
  dots, search, tel, url) and `<textarea>`, at a caret (the field scrolls to keep it in view; Page
  Up / Down move through a `<textarea>`). A search field gets a `search` event on Enter, and with
  `incremental` a moment after typing stops. At a caret: Backspace, Delete, the arrows, Home, End;
  Enter in an `<input>` sends its form (`submit`), in a `<textarea>` starts a new line. Text in a
  field is selected by dragging the mouse over it, Shift with a click or with the arrows, Home
  and End, or Ctrl+A (all of it), and drawn on light blue; typing, Backspace or Delete replace
  it. Ctrl+C, Ctrl+X and Ctrl+V copy, cut and paste through the system's clipboard (in the
  window; without one, on the command line, the app keeps its own); a password is not copied,
  and a pasted line break becomes a space in an `<input>`. Every key
  is a `keydown` and a `keyup` event (`key` is `"a"`, `"Enter"`, `"ArrowLeft"`, ...; `shift`,
  `ctrl`, `alt`). Each change of the text is a `beforeinput` event (`preventDefault()` stops it)
  and an `input` event, with `inputType` and `data` as in an element that is edited (below), also
  while an IME composes; a field that lost the focus with another value than it had gets a
  `change` event. `selectionStart`, `selectionEnd`, `setSelectionRange(start, end)` and `select()`
  read and set what is selected in a field, and `document.execCommand` works in the field that has
  the focus (`insertText`, `insertLineBreak`, `delete`, `forwardDelete`, `selectAll`, `undo`,
  `redo`). Enter on a button, link or `<summary>` clicks it;
  Space presses a button, box or `<summary>` (`:active`) and clicks it when it comes up, as in
  browsers; a click on a `<summary>` opens or closes its `<details>` (`toggle`); elsewhere the
  arrows, Page Up / Down, Home, End and Space scroll the page.
- **Selecting the page's text**: outside fields, text is selected as in a browser. Dragging the
  mouse from a press over text selects the words between, across lines and elements in page
  order (drawn on the same light blue as a field's selection); a double click selects a word
  (two presses within 500 ms and 4 pixels), a triple click the block (paragraph, list item,
  ...); Shift with a click extends the selection from where it started; a click elsewhere
  clears it; Escape does not. Ctrl+A with the focus outside a text field selects all the text
  of the page, and Ctrl+C copies the selection to the system's clipboard (a `copy` event
  first, which `preventDefault()` cancels), a line break between blocks and at a `<br>`.
  `user-select: none` (also `-webkit-user-select`, and inherited by what is inside) keeps text
  out; buttons, fields, `<select>` lists and their text are never selected by the mouse, and a
  press on one leaves the selection as it is. The pointer is a text cursor over selectable
  text (not over links and buttons). `window.getSelection()` and `document.getSelection()` give
  a `Selection`: `toString()`, `removeAllRanges()`, `selectAllChildren(el)`, `isCollapsed`,
  `rangeCount`, `anchorNode` / `anchorOffset`, `focusNode` / `focusOffset` (the nodes are the
  elements around the text, not text nodes; offsets count the characters of the element's
  `textContent`), `setBaseAndExtent(anchor, anchorOffset, focus, focusOffset)` and `collapse(el, offset)` (the
  same: elements, and characters of their `textContent`); `selectionchange` runs on the document when the selection changes. `::selection` rules colour it (`color`,
  `background-color` / `background`: plain colours, `text-shadow`, `text-decoration`; a colour alone leaves out the usual background); after a double or triple click a drag
  goes on by words or blocks; dragging past the top or bottom of the window scrolls the page.
  Not done: selecting inside a text field and the page at once, a context menu.
- **Editing**: an element with `contenteditable` (`""` or `true`; `plaintext-only` for text
  only; `false` inside keeps a part as it is) is edited as in Chrome: a click or the keys put
  the caret (arrows, Ctrl with the arrows by words, Home, End, Ctrl+Home, Ctrl+End, Page Up and
  Down; Shift or the mouse select), typing, Backspace and Delete (Ctrl: a word), Enter (a new
  paragraph or list item, a `<div>` in bare text, out of an empty item; Shift+Enter a `<br>`;
  a line break character in `plaintext-only` and `<pre>`), Ctrl+B, Ctrl+I, Ctrl+U, Ctrl+A, C, X
  and V (copying puts the HTML of the selection beside its text, on the system's clipboard too;
  pasting puts in the clipboard's HTML made safe: the elements editing knows,
  links to `http`/`https`/`mailto`, pictures from `http`/`https`/`data:`, bold, italic,
  underline and strike by `style` as `<b>`, `<i>`, `<u>`, `<s>`, no scripts, styles, classes or
  ids; the first paragraph joins the text before the caret, the last the text after it; in
  `plaintext-only`, or with no HTML, the text line by line; `paste` comes first, with `data` the
  text and `html` the HTML, and `preventDefault()` stops it), Ctrl+Z and Ctrl+Y (typing until the caret moves is one
  step), and an IME (the text composed in place, underlined; what it gives is one step). The
  element gets `beforeinput` (`preventDefault()` stops the change) and `input` with `inputType`
  (`insertText`, `insertParagraph`, `insertLineBreak`, `deleteContentBackward`, `formatBold`,
  `historyUndo`, `insertFromPaste`, `insertCompositionText`, ...) and `data`, and
  `compositionstart`, `compositionupdate`, `compositionend`. `document.execCommand`, from a
  toolbar button too, each one step of undo: formatting (`bold`, `italic`, `underline`,
  `strikeThrough`, `superscript`, `subscript`, `removeFormat`), links (`createLink` with the
  address, `unlink`), lines (`insertOrderedList`, `insertUnorderedList`: the lines become items,
  or leave the list when all of them are in one; `indent`, `outdent`: an item goes into the list
  of the item before it or out, other lines into a `<blockquote>` and out; `formatBlock` with
  `"h1"`, `"p"`, `"pre"`, `"blockquote"`, ...; `justifyLeft`, `justifyCenter`, `justifyRight`,
  `justifyFull`), putting in (`insertText`, `insertHTML` as pasting puts HTML in, as it is,
  `insertParagraph`, `insertLineBreak`, `insertHorizontalRule`, `insertImage`), `delete`, `forwardDelete`, `selectAll`, `undo`, `redo`;
  in `plaintext-only` only the commands of text. `queryCommandState` (formatting, lists,
  alignment), `queryCommandValue` (`formatBlock`: the block's tag), `queryCommandEnabled`,
  `queryCommandSupported`; `isContentEditable`, `contentEditable`. What a key or a command does
  to the HTML is checked against Chrome, in both modes; what differs
  on purpose: a key never joins or deletes table cells or
  a whole table, an `id` is not copied to the new paragraph, no inline `style` spans; lists and
  blocks stay valid HTML: a list takes a paragraph's place and never goes inside one, a nested
  list goes into an item; strike-through is `<s>`. What is selected (on the page, in an element
  that is edited, in a text field) can be dragged: a press on it and a move start
  `dragstart` (on the element the selection starts in, or the field; `data` the text, `html` the
  HTML; `preventDefault()` stops it, and the press acts as a click); a caret shows where it would
  go; a drop in an element that is edited or a text field puts it there (`plaintext-only` and
  fields: the text) and selects it, unless `drop` calls `preventDefault()`. From an element that is
  edited or a field it moves (`beforeinput`/`input` `deleteByDrag` there, then `insertFromDrop`;
  inside one element one step of undo), with Ctrl (Option on a Mac) it is copied; a copy of words
  gets a space against the words it lands next to, as in Chrome. Nothing drops onto the selection
  itself or onto text that is not edited; Escape stops the drag. Checked against Chrome; on purpose otherwise: a move from one element to another is a
  step of undo in each, a move across paragraphs puts the text in (Chrome loses it), and what is
  dropped is made safe as a paste is (`id`, `class` and `style` go, so a copy never repeats an
  `id`). Not done:
  dragging text to or from other programs.
- **Forms**: a click ticks a checkbox (Space too) and picks a radio button (the arrows move
  in its group, which Tab stops at once); a click on a `<label>` acts on its control (`for`, or
  the control inside it). A `<select>` opens a list under it (above when there is no room): the
  mouse lights and picks an option; closed, the arrows, Home, End and a letter pick another
  option at once, Space, F4 or Alt+Down open the list; open, Enter or Space picks, Escape
  closes. A slider (`<input type="range">`) follows the mouse while the button is held, and
  the arrows, Page Up / Down, Home and End move it by `step` within `min` and `max`; a number
  field has step arrows at its right (and the up and down keys), and with `min` and `max` it is as
  wide as its longest value. A `<textarea>` wraps its
  lines at its width (`wrap="off"`: it does not, and scrolls sideways) and scrolls (to the caret, and with the wheel). `readonly` fields take
  no typing (their text can still be selected and copied), `maxlength` stops typing, and a
  `disabled` control takes nothing (nor does what is in a `<fieldset disabled>`, but for its first
  `<legend>`). A reset button puts the form back as the page had it. Each change is an `input` and a
  `change` event (a text field's `change` comes when it loses the focus).
- **Checking a form**: a submit button, Enter in a field or `requestSubmit(button)` first checks the
  form: `required`, `type="email"` (`multiple`) and `"url"`, `pattern`, `minlength` and `maxlength` (of
  what was typed), `min`, `max` and `step` of numbers, dates and times, a number or date that is not
  complete, and `setCustomValidity(message)`. Each wrong field gets `invalid`; the first one gets the focus
  and says what it needs in a bubble (the words of Chrome; `preventDefault()` on `invalid` leaves it out),
  and the form is not sent (`novalidate` on the form or `formnovalidate` on the button skips the check).
  `checkValidity()`, `reportValidity()`, `validity`, `validationMessage`, `willValidate` and the selectors
  `:valid`, `:invalid`, `:user-valid`, `:user-invalid`, `:in-range`, `:out-of-range`, `:required`,
  `:optional`, `:default`, `:indeterminate`, `:placeholder-shown`, `:read-only`, `:read-write` as in a browser.
  A field belongs to the form around it or the one its `form="id"` names. What a form sends is the script's to
  take in `submit`: `form.values(e.submitter)` gives it as the browser's `FormData` does (with `dirname`, the button and the point
  of an `<input type="image">`); an app sends nothing by itself, so `action`, `method`, `enctype`, `target` and the
  `form...` attributes of a button do nothing, but for `method="dialog"`.
- **Dates and times**: `date`, `time`, `month`, `week` and `datetime-local` fields are typed in part by part as in
  Chrome: digits fill a part and go on to the next, the arrows change it and move between the parts, Backspace
  empties it, Tab goes through the parts to the picture that opens the calendar or the list of times (Alt+Down or
  F4 too). `valueAsNumber`, `stepUp()`, `stepDown()` and `showPicker()` work on them, and on number fields and sliders.
- **Suggestions**: `<input list="id">` shows the options of the `<datalist>` that fit what is typed (a click or an arrow
  key opens it; the arrows, Enter and Tab take one; an option's label stands beside its value); a slider with a list shows marks and
  stops at them; a color field offers its list's colors as swatches and a date or time field its values as rows, each with "Other"
  for the whole panel.
- **Files**: a click on `<input type="file">` opens the system's file dialog, for the kinds in `accept`, for several files
  with `multiple` (one on Linux); `files` gives them, `cancel` says that none was chosen. With `webkitdirectory` the system's folder
  dialog opens and `files` are all the files in the folder, each with its `webkitRelativePath`.
- **Opening and closing**: `<details>` of one `name` open one at a time; `<dialog closedby="any">` closes at a press
  beside it, `closedby="none"` not at Escape either; `popover` (`auto`, `hint`, `manual`) with `popovertarget` and
  `popovertargetaction`, or `commandfor` and `command` (`show-modal`, `close`, `request-close`, `show-popover`,
  `hide-popover`, `toggle-popover`, or your own `--name`, which only sends `command` to the element). `beforetoggle` comes
  before (`preventDefault()` keeps a popover or dialog closed), `toggle` after, with `oldState` and `newState`.
- **Time**: `after` and `every` run on the real clock, between events. The page is drawn again
  only when something changed (an event, a timer that ran, the size), and only **where** it
  changed: after styles and layout the engine compares every element with how it was painted
  (its computed style, box, text, caret, scrolling, attributes, a canvas's pixels) and paints
  again only the rectangles of those that changed (their shadow, outline and what is inside
  them included; at most 8 rectangles, more become one around them). The window then copies
  and shows only those rectangles (Windows: `InvalidateRect` per rectangle; X11: `XPutImage`
  per rectangle). A box that moved or changed size paints where it was and where it is now
  (with what is inside it). When the page scrolls, the picture is moved and only
  the strip it uncovered is painted (with `fixed` and `sticky` elements where they were and
  are). The whole page is painted when the window changed size, the page scrolled further than
  a window, a modal `<dialog>` opened or closed (its backdrop covers the window), or the
  rectangles cover most of it (a line added high in a page that grows).
- **Scrolling**: the page and the elements that scroll always stand on whole pixels of the
  screen, at every scale (at 150 % `scrollY` is a multiple of 2/3), so that their picture can be
  moved. Scrolling works out no styles and no layout; what follows the window (`fixed`, `sticky`,
  an open list) is moved along. In the window a notch of the wheel, the arrow keys, Page Up, Page
  Down, Home, End and the space bar **glide**: 130 ms, fast at first, one picture per refresh of the
  screen. Further notches add to where it goes, one the other way turns round at once. A dragged scroll
  bar, a touchpad's small steps and `scrollTo` move at once (`scrollTo(x, y, "smooth")` glides).
  How far a notch goes is the system's setting (Windows: lines per notch, or a page; characters for
  the sideways wheel). Nothing glides when the system asks for less motion (Windows: "Animation
  effects" off; Linux: the desktop's `Gtk/EnableAnimations` is 0; macOS: "Reduce motion"), and then
  `@media (prefers-reduced-motion: reduce)` applies. A window in which nothing moves does nothing until the
  next event or timer.
- **Closing** the window ends the program (exit code 0).

**Packaging.** A native app for Windows is a window program: started from the desktop or
Explorer it opens no console window. What it prints still goes to a pipe or a file
(`index.exe --dump > tree.txt`) and to the terminal of `av run --app`; to see `print` when
starting the program itself from a terminal, build it with `av build --app --console` (or
`console = true` below). The page's `<link rel="icon" href="logo.png">` (a PNG, JPEG or BMP of
the site) is the window's icon in its title bar and the taskbar. What the page prints is flushed
each time the window is about to wait, so a pipe or the terminal of `av run --app` sees it while
the window is open, not when the program ends. With the environment variable `AEVIUM_APP_TRACE`
set, the window code also writes what the system's calls answered (`app: ...` lines, such as the
fonts registered) to the error output; the tests that drive a live window use it.
The environment variable `AEVIUM_REDRAW` shows the drawing at work (words joined with commas,
both in the window and on the command line): `show` prints what each painting did
(`redraw full size`, `redraw full most`, `redraw none`, `redraw 61,433 177x61`: the
rectangles in device pixels; `redraw scroll 40 0,560 800x40` when the picture moved 40 rows), `check` paints the page a second time from scratch after each
painting (and works out styles and layout again when they were skipped) and stops the program with an error when one pixel differs (with `show`:
`redraw check same`), `time` prints how long styles, layout and painting took (painting: looking for what changed, moving
the picture, drawing), `full` paints
every frame whole (to compare). Styles and layout are worked out again only after a change
that could alter them (the tree, an attribute, the hover when a rule reads `:hover`, the
focus, the size, a transition under way); a mouse move over a page whose rules do not read
`:hover`, a timer or a frame that touched nothing, and a canvas drawing only look at the painting
(`check` works the styles out anyway and stops the program when that changes the picture).
When the page scrolled (the page, or the inside of an element with one opaque background color
and nothing painted over it) the engine moves the rows of its picture and paints the rows that came
in; the window moves what it shows the same way (`ScrollWindowEx`, `XCopyArea`) and shows only
those rows. `AEVIUM_WINDOW_VERIFY=1` with `--window-test` scrolls with the wheel, reads the
screen back and prints `window verify: same` (Windows; on X11 `AEVIUM_X11_TEST_SCROLL=1`); with the
value `glide` the notches glide.

The program is **one file**: `dist/index.exe` holds the page, its styles, scripts, pictures,
fonts, sounds and the other files it names (see [files built in](#files-built-in)); it needs
no `av`, no runtime to install and nothing next to it, so it can be copied anywhere and started (`index.S` and
`index.o` beside it are left from building).
On Windows `av build --app` also writes into the `.exe` what Explorer shows: its **version
information** (the file and product version from `[package] version` of
`control/package.avm`, the page's title as its description and product name) and its **icon**,
when the icon is a PNG file (put into the resource section after linking, with the system's
`UpdateResourceW`: no resource compiler is needed). An installer (MSI, an entry under
"Apps") is not made: copy the program, or build one with the usual tools. The window's
settings live in `control/config.avc`:

```text
[app]
width = 480          // the inside, in CSS pixels (default 800 x 600; `--size` wins)
height = 640
min_width = 320      // the window cannot be made smaller than this
min_height = 400
resizable = false    // a frame that does not change size (default true)
title = "Catcher"    // when the page has no <title>
console = false      // true: a console program (print shows in its console)
server = "http://localhost:8080"   // where fetch("/...") goes
```

**On Linux** an app opens its window on the X server (`DISPLAY`; on a
Wayland desktop through XWayland) with Xlib's C calls (`libX11.so.6`, loaded when the window
opens: `lib/ui/desktop/windowX11.av`). The same things work as on Windows: the title (UTF-8, following
`document.title`), the icon, `[app]` sizes and `resizable = false` (as hints to the window
manager), the scale of `Xft.dpi` (a desktop at 144 dpi is 150 %), resizing, the mouse and its
wheel, the keyboard (keys by their keysyms; typed characters of the keyboard's layout, Latin-1
and Unicode keysyms), the pointer shapes of `cursor` (the X cursor font), copy and paste through
the CLIPBOARD selection (text), timers on the real clock, and `requestAnimationFrame` (60 a second on
the clock). Text is drawn with the system's font files (see Text and pictures). Without an X server the window
does not open and the program says why, with exit code 1 (`app: no X display: set DISPLAY to
the X server's display ...`); `--render` and the other actions need no display. Linux programs of
the `x86` target open it (built anywhere, 32- and 64-bit), and so do those of the C route built on Linux
without `--os`. A program built with `-t native --os linux` or `-t arm64 --os linux` has no window; it can still
draw the page with `--render`.

**On macOS** an app (made by the C route, the default for macOS, or with `-t arm64`, which needs no C compiler) opens an AppKit
window through the Objective-C runtime's C functions (`lib/ui/desktop/windowCocoa.av`; AppKit, Core
Graphics and libobjc are loaded when the window opens): the title, the page's icon in the Dock,
`[app]` sizes and `resizable = false`, Retina screens (the picture has the window's size in
device pixels), resizing (also drawn while the edge is dragged), the mouse, the trackpad's and
the wheel's scrolling, the keyboard (Command is Control: Command-C copies; Option with a key
types its character), the pointer shapes of `cursor` (NSCursor), copy and paste (the general
pasteboard, text), the menu bar (an application menu with Hide and Quit, then the page's),
the status-bar item for a tray icon, `alert` / `confirm` / `prompt` (NSAlert), the open and
save dialogs (NSOpenPanel / NSSavePanel), opening a file or address (NSWorkspace), timers and
`requestAnimationFrame`, typed text through the system's text input (dead keys, and input
methods composing in the field: the composition events), gamepads (GameController), and files
dropped from Finder (`drop`), and text in the system's font files (see Text and pictures). Not yet: notifications. The macOS
window is built and checked from Windows and Linux; it has not been tried on a Mac yet. The interpreter cannot call C, so it cannot open a window: `av run
--app page.avp` with no action builds the app as native code and starts it (on Windows); with
`-t interp` it says how to get the window.

## The command line of an app

An app does what its command line says, in order. Points `x,y` are in the window, from its top
left, whatever the scrolling (without scrolling: on the page).

| Option | |
|---|---|
| `--size 800x600` | the size of the window; default 800 wide and as high as the page (800 x 600 for a real window); given again after other actions, the window changes size (`resize`) |
| `--dump-exact` | as `--dump`, with fractions of a pixel and the boxes inside fields |
| `--render page.png` | draw the page into a PNG file |
| `--click "#more"` | click an element: a CSS selector (the first match), or `x,y` (the element drawn there); it gets the focus, its `click` handlers run, and a button in a form sends the form (`submit`); `x,y` on a slider, on a number field or in an open `<select>` list is a press and a release of the mouse there (the thumb goes there, the step arrows step, the option is picked) |
| `--type "#email" text` | type text into a field (it gets the focus; the text is added to `value`) and send one `input` event |
| `--key Enter` | press a key on the focused element (or the body): `keydown`, what the key does, `keyup`; `Tab`, `Shift+Tab`, `Backspace`, `ArrowLeft`, `a`, `Space`, `Ctrl+a` ... |
| `--keys text` | type text one key at a time on the focused element (as `--key` for each character) |
| `--move x,y` | move the mouse there (`:hover`, `mousemove`) |
| `--down x,y` / `--up x,y` | press / let go of the mouse button there (`:active`, the focus, `mousedown`, `mouseup`, and a `click` when both are on the same element) |
| `--shift-down x,y` | press the mouse button with Shift held (extends a selection of the page's text) |
| `--selected` / `--clipboard` | print the page's selected text / the text on the clipboard (the app's own on the command line), line breaks as `\n`: `selected Alpha beta` |
| `--scroll 120` | turn the mouse wheel: scroll the page down by 120 pixels (up if negative), as far as it goes; at once, unless `--smooth` is before it |
| `--scroll-fine 3` | the same as a touchpad's small step (never glides) |
| `--smooth` | from here on the wheel and the keys glide as in a window, over the time of `--frames` (1/60 s each); `scrollTo(x, y, "smooth")` always does |
| `--reduced-motion` | as on a system that asks for less motion: nothing glides, `prefers-reduced-motion` is `reduce` |
| `--nodes` | print how many nodes the engine holds and how many were ever made: `nodes held 12 made 40012`. A node that leaves the page (and that no script still holds) is let go once many were made, with its listeners, canvas and undo steps |
| `--scrolled` | print how far the page, and each element that is, are scrolled, in pixels of the screen: `scrolled page 180 div#box 0,90 (1 gliding)` |
| `--wait 1000` | let 1000 ms pass: the timers of `after` and `every` that come due run, in order |
| `--wait-windows 5000` | wait (real time, at most 5 s) until a [window this one opened](#several-windows), or its opener, sends a message or closes; prints a line when nothing came |
| `--opened KEY` | (given by `window.open`) this window was opened by another: messages come on standard input, and its end closes the window; `KEY` is random and starts every message, so nothing that a window prints passes for one |
| `--until-closed` | run without a window, in real time, until the page closes it (`window.close()`, or its opener ended); `window.open` gives it to the windows it starts when the opener has no window |
| `--hide`, `--show` | the window is minimized, then shown again: `visibilitychange`, `document.visibilityState`; animated pictures (GIF, WebP) stand still while it is hidden and go on from the same frame |
| `--dump` | print the laid-out page: a line per element (`tag#id.class x,y widthxheight`) and per text (`"text" x,y`), in page positions; an open `<select>` list after it (`list select#size x,y wxh`, then `option "Large" x,y`, `*` after the lit one) |
| `--pixel 10,20` | print the color drawn at a point of the window: `pixel 10,20 #1e1b2e` (`outside` beyond the picture) |
| `--a11y` | print the accessibility tree, a line per node, indented: `a11y   button "Send" focused 16,384 368x24` (role, name, `level` of a heading, `value` of a field, states: `focused`, `checked`, `mixed` (`aria-checked="mixed"`), `disabled`, `expanded`, `collapsed`, `selected`, `required`, `readonly`; the box in page positions). The same list is `accessibilityTree()` of `lib/ui/page/web.av` (`A11yNode`, with the page node's `node` id), which the screen reader bridges read |
| `--uia` | print the tree as Windows' UI Automation is told it (what Narrator, NVDA and Inspect.exe see in a native Windows app): `uia     CheckBox "Gift" id=gift Toggle=off focusable 274,338 13x13` (control type, name, `AutomationId`, landmark, heading level, the patterns with their state: `Invoke`, `Toggle` (`on`, `off`, `mixed`), `SelectionItem`, `Value`, `ExpandCollapse`, `Text` (text fields; the selection when focused), `Selection` (list boxes, whose options are their children), `RangeValue` (sliders and progress bars: `=4[0..10]`); `focusable`, `focused`, `disabled`, `required`, `offscreen`; the box in the window) |
| `--atspi` | print the tree as Linux's AT-SPI2 is told it (what Orca reads from a native Linux app; the X11 window serves it on the accessibility bus when a screen reader is on): `atspi   check box "Tick" id=tick [enabled focusable sensitive showing visible checkable] toggle Action 64,75 13x13` (role name, name, `AccessibleId`, the states, the actions: `click`, `toggle`, `select`, `expand`, `collapse`; the other interfaces: `Action`, `Text` (text fields: `=length:selection`), `EditableText`, `Value` (`=4[0..10]`), `Selection` (list boxes); `level` of a heading, `xml-roles` of a landmark; the box in the window) |
| `--uia-do "#gift" toggle` | do what a screen reader asks of an element, as a click or typing would (the page's handlers run): `focus`, `invoke`, `toggle`, `select`, `expand`, `collapse`, `value=text`, `select-text=4,7` (characters of a text field), `range=7` (a slider); prints `uia-do toggle done: checked gift, focus gift` (or `refused`) with the changes the screen reader is told |
| `--uia-text "#name"` | print a text field as a screen reader reads it by unit: `uia-text name "Ada Lovelace" selection 12..12 char 0,1,... word 0,4 line 0 paragraph 0 boxes 72,130 144x16 caret 216,130` (where each character, word, shown line and paragraph starts; the boxes of its shown lines and of the caret, in the window) |
| `--title` | print the page's title (`document.title`) |
| `--text "#count"` | print an element's text (a field: its value), line breaks as `\n`: `text 3` |
| `--drive` | after the options before it, read more actions from standard input, one line at a time written as here (`--click "#more" --wait 100`), and print `--drive done` after each line (and once when the page is ready); an action that fails prints `--drive error <message>` and the app goes on; `--quit` or the end of the input ends it. [`internal.appTest`](internal-appTest.md) drives apps this way |
| `--state` | print what has the focus, the caret, what is under the mouse and held, the scrolling and the pointer: `state focus input#email caret 3 hover button.add active - scroll 0 cursor pointer`, and `selection 2-5` when characters 2 to 5 of the focused field are selected, `open 1` when a `<select>` list is open (its lit option) |
| `--storage file` | where `storage` keeps its text (default: `<page>.storage` in the current folder) |
| `--window` | open the window after the actions |
| `--window-test 300` | (for tests) open the window, paint, after 300 ms move the mouse, press Tab and pick the first item of the menu bar, then close it; prints what it did; dialogs do not open |
| `--answer yes` | the next answer of a dialog (`confirm`, `prompt`, the file dialogs; `-` cancels): see [dialogs](#dialogs-menus-and-the-system) |
| `--menu open` / `--tray` / `--drop x,y "a.txt\|b.png"` | pick the menu item with that `id`; click the tray icon; drop files at a point |
| `--clipboard-image picture.png` / `--clipboard-files "a.txt\|b.png"` | puts a picture, or files as a file manager copies them, on the clipboard (`paste` with `event.files`) |
| `--close` | ask the window to close, as its close button does (`beforeunload` may keep it) |
| `--focus-window` / `--blur-window` | the window gets or loses the keyboard |
| `--move-by 3,-2` | the mouse moves by that much while an element holds it (`requestPointerLock`) |
| `--touch down:10,20` | a finger (`down:`, `move:`, `up:`, `cancel:`; `#1` after the point: a second one) |
| `--pen 0.5,10,-20` | the `--touch` that follow are a pen: pressure, tilt to the right, tilt towards the hand |
| `--bitmap-font` | draw text with the built-in bitmap font, not the system's fonts (wherever it is on the line): the same boxes and pixels on every machine, for tests |
| `--scale 1.5` | draw as on a screen scaled to 150 %: the picture (and `--pixel`) has 1.5 pixels per CSS pixel; points of the other options stay in CSS pixels |
| `--frames 20` | 20 frames of 1/60 s: time passes (timers run), the callbacks of `requestAnimationFrame` run, and the page is styled and laid out again and painted where it changed; prints the time a frame took: `frames 20: 3.2 ms each` |
| `--gpu` | the page is drawn by the GPU (Vulkan, native apps on Windows and Linux): on the window through a swapchain, for `--render` and `--pixel` read back; `--frames` then waits for each frame. Without a Vulkan device it prints `gpu: no Vulkan device (...); the page is drawn by the CPU` once and the CPU draws as without it. A `presentToWindow` canvas covers the window instead |
| `--compare-gpu` | draws the page with the CPU and with the GPU and compares them: `gpu compare 600x480 (GPU): N pixels differ (max D), M over 8` (colors a step or two of 255 apart are rounding) |
| `--hold ArrowLeft` / `--release ArrowLeft` | hold a key down across the next actions (`keydown` now, `keys.down` is true) / let it go (`keyup`): for games, with `--frames` |
| `--pad 0:a` / `--pad-release 0:a` | hold a gamepad button (pad 0 to 3; names as `gamepads.button`) / let it go; the first `--pad` or `--pad-axis` for a pad connects it: for tests without hardware |
| `--pad-axis 0:left_x=0.5` | set a gamepad axis (`left_x`, `left_y`, `right_x`, `right_y` from -1.0 to 1.0, `left_trigger`, `right_trigger` from 0.0 to 1.0); `gamepads.axis` applies the dead zone |

Without actions a native program on Windows, Linux (with X11) or macOS opens its window; elsewhere it says that it has none. The shop example
(`examples/web/shop`), its first "Add to cart" button clicked:

```text
av run --app examples/web/shop/src/index.avp -- --storage shop.storage --render before.png --click ".product .add" --render after.png
rendered before.png (800x917)
rendered after.png (800x917)
```

`after.png` shows the first button as "Added" and the menu as "Cart (1)" (on a first run: the
storage file keeps the cart, so a second run starts with it; use a new `--storage` file). A test would rather
look at the tree and a few pixels:

```text
av run --app examples/web/shop/src/index.avp -- --storage shop.storage --size 800x600 --click ".product .add" --dump --pixel 5,5
html 0,0 800x916
  body 0,0 800x900
    header 0,0 800x68
      h1 16,16 198x36
        "Corner Shop" 16,22
...
          button.add 103,439 92x48
            "Added" 119,455
...
pixel 5,5 #1e1b2e
```

On the command line time does not pass by itself: `--wait` moves the engine's clock, so a page
with `every(1000, ...)` gives the same output every time. In the window the real clock moves it.

`av profile page.avp -- --click "#more"` builds the app, runs it with those actions and shows where
the time went ([`av profile`](tools.md#av-profile)).

### Tests in Aevium

[`internal.appTest`](internal-appTest.md) drives an app from `test` functions (`av test`) with the
same actions, one at a time, and gives back what the app shows:

```aevium file=counter_test.av
import * as appTest from internal.appTest
import { assertEq } from internal.test

function testMoreCounts() {
    const app = appTest.open("src/index.avp", ["--size", "320x200"])
    app.click("#more")
    assertEq(app.text("#count"), "1")
    assertEq(app.pixel(5, 5), "#1e1b2e")
    app.close()
}
```

The app runs as a program of its own (`av run --app <page> -- --bitmap-font --drive`), so a test
sees what the command line shows and cannot reach into the app's state; `appTest.start` drives a
built app (`dist/index.exe`) the same way.

## Web scripts in an app

A web script in an app has the same names as in a browser (`document`, `window`, `fetch`,
`storage`, `after`, `every`, `console`, `Element`, `Event`, ...; see
[web scripts](web.md#web-scripts-avw)), with the engine behind them instead of a browser. The
same file works in both.

| | In an app |
|---|---|
| `document.querySelector`, `querySelectorAll`, `createElement`, `title`, `body`, `addEventListener` | as in a browser (selectors: see below) |
| `document.visibilityState`, `document.hidden` | `"hidden"` (`true`) while the window is minimized (Windows, X11 when the window manager unmaps the window or marks it `_NET_WM_STATE_HIDDEN`, macOS also when the app is hidden), else `"visible"`; `visibilitychange` runs on the document, then the window, when it changes; animated pictures pause meanwhile |
| `document.addKeyframes(name, frames)`, `document.addFontFace(family, data, descriptors)` | for pages styled at run time (the web browser of examples/browser feeds a page's rules through them): `@keyframes name { frames }` (the text inside the braces; the same name again replaces it), and a font from its bytes (TrueType, OpenType, WOFF, WOFF2) with `@font-face` descriptors as text (`"font-weight: 100 900; font-stretch: 75% 100%; font-style: normal"`); `addFontFace` gives `false` for a file that cannot be read or was added already |
| `textContent`, `value`, `hidden`, `disabled`, `checked`, `id`, `tagName` (small letters), `classList`, `style`, `data`, attributes | as in a browser; a change shows at the next render (`checked`, `selected` and `value` are the state; their attributes are what `reset()` goes back to) |
| `selected`, `selectedIndex`, `options`, `name`, `type`, `readOnly`, `required`, `form`, `elements`, `values(by)`, `reset()`, `requestSubmit(by)`, `checkValidity()`, `reportValidity()`, `validity`, `valueAsNumber`, `stepUp()`, `setRangeText()`, `naturalWidth`, `currentSrc`, ... | as in a browser (see [web scripts](web.md#element)) |
| `append`, `prepend`, `appendText`, `remove`, `closest`, `querySelector`, `parentElement`, `children` | as in a browser |
| `document.template(id)`, `clone()`, `fill(pairs)` | [components](web.md#components): what a `<template>` holds is not in the page (`querySelector` does not see it) until a copy is appended |
| `addEventListener` / `removeEventListener`, `click()`, `focus()`, `blur()`, `document.activeElement` | handlers run on the element, then on each element around it, then the document (`stop()` ends that; `focus`, `blur` and `toggle` stay on the element); a click on a button in a form sends `submit` unless `preventDefault()`; `focus()` does nothing on an element that cannot have the focus; events: `click`, `mousedown`, `mouseup`, `mousemove`, `keydown`, `keyup`, `beforeinput`, `input`, `change`, `submit`, `focus`, `blur`, `focusin`, `focusout`, `toggle`, and `resize`, `scroll` on `window` |
| `<dialog>`: `show()`, `showModal()`, `close(value)`, `open`, `returnValue`; events `close` and `cancel` | closed (no `open`) a dialog is not drawn and not in the Tab order; `show()` draws it in the flow (centred across), `showModal()` in the top layer: above any `z-index`, centred in the window, over its `::backdrop` (`dialog::backdrop { background: rgba(0, 0, 0, 0.5) }`), the page under it inert (no mouse, no Tab, no `focus()`; Tab goes round inside), the focus on its `autofocus` element or its first field and back where it was on close; Escape sends `cancel` (`preventDefault()` keeps it open), then closes it; a `<form method="dialog">` inside closes it with the sending button's `value` as `returnValue` |
| `innerHTML`, `outerHTML`, `insertAdjacentHTML(where, html)`, `before(el)`, `after(el)` | as in a browser: setting HTML reads it as a browser does (`<script>` in it is not run) |
| `after`, `every`, `Timer.stop` | run by the real clock in the window, by `--wait` on the command line |
| `storage` | a text file (`--storage`); kept between runs |
| `fetch` | HTTP (`http://...`) and HTTPS (`https://...`, with [internal.tls](internal-tls.md): the server's certificate must lead to the roots of `tls.defaultRoots()`: in a native app, the system's trusted roots, on Windows too), the app waiting for the answer; an address starting with `/` goes to the server named by `[app] server` in control/config.avc (none named: it throws, as with no connection); `ok`, `status`, `text()`, `bytes()` (the body exactly as it came, as `u8[]`: pictures, sounds, data files), `header(name)`; `json()` gives null (use `json.parse<T>(answer.text())`) |
| `window.width` / `height` | the size of the window (or `--size`) |
| `window.scrollY`, `scrollTo(x, y, behavior = "auto")` | how far the page is scrolled; scrolling it (`"smooth"`: gliding there) |
| `scrollTop`, `scrollLeft`, `scrollTo(x, y, behavior = "auto")`, `scrollIntoView()`, `rect()` of an element | how far an element that scrolls is scrolled (setting it scrolls it); scrolling it there (`"smooth"`: gliding); bringing an element into view (the elements around it, then the page); `addEventListener("scroll", ...)` on the element; where its box is in the window (`[x, y, width, height]`); `engineNode`: the engine's node (`x`, `y`, `w`, `h` in the page) |
| `window.open(url)`, `window.opener`, `window.close()`, `postMessage`, the `message` event | see [several windows](#several-windows) |
| `alert`, `confirm`, `prompt`, `app` | see [dialogs, menus and the system](#dialogs-menus-and-the-system); `print` writes to the program's output |
| `getContext("2d")`, `getContext("webgl2")`, `requestAnimationFrame`, `keys`, `mouse`, `gamepads` | see [canvas and games](#canvas-and-games) and [the GPU](#the-gpu-getcontextwebgl2) |
| `raw` | the engine's number for the node (there is no browser object) |

As in a browser, a web script writes no `await`: a call that takes time waits by itself.

### Dialogs, menus and the system

In a window started by a person (no actions on the command line), these are the system's own
([the names](web.md#app)):

| | Windows | Linux | macOS |
|---|---|---|---|
| `window.alert`, `confirm`, `prompt` (the app waits for the answer) | a message box; `prompt`: a small window with the question and a field | a dialog drawn by the engine | `NSAlert` |
| `app.openFile`, `app.saveFile`, with the filters given | the system's dialogs (comdlg32); the current folder stays as it was | a dialog drawn by the engine | `NSOpenPanel`, `NSSavePanel` |
| `app.open(target)`: a file or address opened with its program | `ShellExecuteW` | `xdg-open` | `NSWorkspace` |
| `app.menu(items, onPick)`: a menu bar; a pick runs `onPick(id)` | on the window (the page keeps its size) | on the window | in the screen's menu bar |
| `app.notify(title, text)` | from the app's icon in the notification area (put there for it) | through the session bus | not yet |
| `app.tray(tooltip, onClick)`: the page's icon in the notification area; `app.tray("", ...)` takes it away, and so does the end of the app | yes | yes (a StatusNotifierItem) | in the status bar |
| `app.trayMenu(items, onPick)`: the menu of a right click on the tray icon, items as in `app.menu`; `app.trayMenu([], ...)` takes it away | not yet | yes (the panel draws it) | not yet |
| `"drop"`: files dragged onto the window while the page listens for it, in `event.files` | yes | not yet | yes |

On the command line, under `--window-test` and on the interpreter no dialog ever opens: each
one prints a line (`[confirm] Go on? -> yes`) and takes the next **scripted answer**, given with
`--answer` (in order; `yes` / `no` for `confirm`, the text for `prompt`, a path for the file
dialogs, `-` to cancel); with none left, `confirm` is no and the others are cancelled. `app.open`, `notify` and
`tray` print (`[open] https://...`) instead of acting. `--menu id` picks a menu item, `--tray`
clicks the tray icon, `--drop x,y "a.txt|b.png"` drops files there.

```text
app.exe --answer yes --answer Bo --click "#ask" --menu open --drop 20,60 "C:\a.txt"
[tray] System test
[confirm] Go on? -> yes
[prompt] Your name? -> Bo
name Bo
[notify] Hello: Bo
menu open
[open file] Pick a picture -> cancel
opened nothing
dropped on drop: C:\a.txt
```

### The app's own screen and keys

What a browser does not have, for apps that are a desktop, a recorder of steps or a keyboard of their own:

| | |
|---|---|
| `window.picture(x, y, width, height)` | what the app's window shows now, as the bytes of a PNG in the screen's pixels: a part of it in CSS pixels, or all without arguments; `[]` when nothing of the part is in the window |
| `window.zoom = 1.25` | shows the whole page larger or smaller, on top of the screen's own scale; `window.width` and `height` follow |
| `document.typeKey("a")` | does what that key of the keyboard does, in this app and for what has the focus: a sign, `"Enter"`, `"Backspace"`, `"Space"`, with others held `"Shift+Tab"`, `"Ctrl+z"` |

They reach only the app itself, never another window or program.

### Canvas and games

A `<canvas width="320" height="240">` has its own pixels (300 x 150 without the attributes),
drawn by a web script through `getContext("2d")` with the browser's names
([the list](web.md#canvas-frames-keys-and-the-mouse)); the element shows them stretched over
its box (a width from the style keeps the proportions). In the app:

| | In an app |
|---|---|
| shapes, lines, text and pictures | drawn as Microsoft Edge draws them, edges smoothed the same way; text in the page's fonts, also those of `@font-face` (or the bitmap font with `--bitmap-font`), turned, slanted and sized by the transform |
| shadows, `filter`, `globalCompositeOperation` | as in a browser; each shape with a shadow or a filter is drawn on a layer of its own, so many of them in a frame are slow, as in a browser |
| `drawImage`, `createPattern` | an `<img>` of the page (built into the program; it may be `hidden`; of a moving picture its first frame, an SVG one as large as it is drawn) or another `<canvas>`; without the picture nothing is drawn |
| `canvas.toDataURL()`, `canvas.toBlob()` | a PNG, also when another type is asked for |
| `requestAnimationFrame(callback)` | in the window: once per refresh of the display (`DwmFlush`; a 60 Hz clock if that fails; on Linux a 60 Hz clock); on the command line: `--frames N` |
| `keys.down(key)`, `mouse.x`, `mouse.y`, `mouse.down` | the keys held (let go when the window loses the keyboard), the mouse in the window |
| `gamepads.count()`, `connected(i)`, `button(i, name)`, `axis(i, name)`, `vibrate(i, low, high)` | up to four pads, through XInput on Windows, the kernel's evdev files on Linux (`/dev/input/event*`: the user needs the right to read them) and GameController on macOS; read once per turn of the window loop, and only once the page has asked for one. Without a pad `count()` is 0 and the other calls give false / 0.0, never an error. `vibrate` shakes for 200 ms (Windows only) |

The example `examples/web/game` (Catcher: a basket catches falling gems) is one page, one style
and one web script that run as an app (`av run examples/web/game/src/index.avp`, its settings
make it an app) and as a web site (`av build --web`). A test steps it:

```text
index.exe --bitmap-font --hold ArrowRight --frames 40 --release ArrowRight --frames 130 --dump
frames 40: 2.0 ms each
frames 130: 2.1 ms each
...
        span#score 218,12 12x16
          "1" 218,12
```

A frame of the game (styles, layout and painting of the page with its 320 x 240 canvas, from
scratch) takes 3 to 4 ms at 360 x 360 with the system's fonts, 5 to 7 ms on a screen scaled to
150 % (native code); the window runs it at the display's rate. A page with JavaScript (a `.js` script, or code inside `<script>`) cannot be
an app: E0660.

#### The GPU: `getContext("webgl2")`

`canvas.getContext("webgl2")` (or `"webgl"`) gives a context that draws with the GPU: a
`gpu.Context` with WebGL 2's calls ([internal.gpu](internal-gpu.md)), the same as in a browser.
In an app it is an OpenGL 3.3 context of its own ([internal.gpuGl](internal-gpuGl.md): WGL on
Windows, EGL on Linux) whose drawing buffer has the canvas's size and is never shown by itself:
each time the page is drawn (after the callbacks of `requestAnimationFrame`, a click, ...), its pixels
are read back (`glReadPixels`, top row first) into the canvas's pixels, which the engine draws
like a 2D canvas's: over the page, under what is positioned over it, scaled to the element's
box. So `--render`, `--pixel` and `--frames` see what the GPU drew, and it works without a
display (Mesa's llvmpipe is enough). A new `width` or `height` gives the
drawing buffer that size. On the interpreter, which cannot call C, `getContext("webgl2")`
throws a `GpuError` the page can catch.

The cost is the read-back: about 1.1 ms a frame for a 480 x 360 canvas on an Intel GPU (Windows),
0.65 ms on llvmpipe; the cube example (`examples/web/cube`: a lit, textured cube that turns,
dragged with the mouse, zoomed with + and -) takes 3.6 ms a frame in all with its page at
520 x 468 on Windows, 6.2 ms on llvmpipe (`--frames`, native code). It is also a web site:
`av build --web examples/web/cube/src/index.avp`.

```text
index.exe --bitmap-font --frames 3 --pixel 260,222 --hold ArrowUp --frames 30 --render cube.png
frames 3: 3.7 ms each
pixel 260,222 #7f582b
frames 30: 3.6 ms each
rendered cube.png (520x468)
```

## The CSS an app understands

Rules are matched and ordered as in a browser: `!important` first, then the specificity of the
selector (ids, then classes, attributes and pseudo-classes, then element names), then the order
of writing; `style="..."` on an element wins over the rules. Text properties are inherited.

| | |
|---|---|
| Selectors | All of Selectors 4 and CSS Nesting that a page can use: names, classes, ids, `*`, `[attr]` with every operator and the `i` / `s` flags, the four combinators, lists, nested rules with `&`, `:is()`, `:where()`, `:not()`, `:has()`, `:nth-child(2n+1 of .a)` and the other counting ones, `:root`, `:scope`, `:empty`, `:lang()`, `:dir()`, `:defined`, the link, form and user-action ones (`:checked`, `:invalid`, `:user-invalid`, `:in-range`, `:focus-visible`, ...), `:modal`, `:open`, `:popover-open`, `:fullscreen`; `::before`, `::after`, and the [other pseudo-elements](#pseudo-elements). `:visited` never matches. Escapes (`.a\:b`) are read; one wrong selector drops its rule, as in a browser |
| Positioning | `position: relative` (moved by `top` / `left` / `bottom` / `right`), `absolute` (in the padding box of the nearest positioned or transformed element around it, else the window; as wide as its content unless both sides or a width are given; where it would have been when no side is given: on its line, or aligned as the only item of its flex or grid container; between two given sides `justify-self` and `align-self` place it), `fixed` (in the window; stays when the page scrolls), `sticky` (`top`: stays in view while its parent is), `inset`; `z-index` orders positioned elements in painting and for the mouse (each positioned element is a stacking context of its own; `auto` is 0) |
| Transforms | `transform`: `translate(x, y)` (also `%` of the element), `translateX` / `Y`, `scale(x, y)`, `scaleX` / `Y`, `rotate(45deg)` (`turn`, `rad`), applied around the element's middle, or its `transform-origin` (keywords, lengths, `%`), as translate, rotate, scale; the element is painted and then resampled (smoothly) where the transform takes it; the mouse finds it there |
| Transitions | `transition: opacity 0.3s ease, transform 200ms ease-in-out 50ms` (`all`; or `transition-property`, `-duration`, `-delay`, `-timing-function`): every property with values in between (lengths, numbers, colors, `transform`, `filter`, shadows, `clip-path`, grid tracks, `visibility`, ...) moves from where it is shown to a new value (others only with `transition-behavior: allow-discrete`; `@starting-style` gives the value to start from) with `linear`, `ease`, `ease-in`, `ease-out`, `ease-in-out`, `cubic-bezier(...)`, `steps(4, jump-start)` (`jump-end`, `jump-both`, `jump-none`, `start`, `end`), `step-start`, `step-end` and `linear(0, 0.25 75%, 1)`; children that inherit the value move with it; in the window the page is drawn every frame while one runs; on the command line `--wait` and `--frames` move the clock; events `transitionrun`, `transitionstart`, `transitionend` and `transitioncancel` (when the value changes again on the way, or the element is hidden), with `event.name` (the property) and `event.elapsedTime` (seconds), in the order of their times; sizes also move to and from `auto`, `min-content`, `max-content` and `fit-content` with `interpolate-size: allow-keywords` or `calc-size(auto, size * 0.5)`; `overlay 1s allow-discrete` (with `display`) keeps a popover or dialog that closes above the page until it is gone |
| Animations | `@keyframes name { from { ... } 50% { ... } to { ... } }` and `animation: name 1s ease-in-out 200ms infinite alternate both` (or `animation-name`, `-duration`, `-delay`, `-timing-function`, `-iteration-count`, `-direction`, `-fill-mode`, `-play-state`; several separated by commas): the same values as transitions move between the frames (a missing first or last frame is the element's own value; the timing function eases each step between two frames, and a frame's own `animation-timing-function` the step that starts there; other properties of a frame take its value halfway); events `animationstart`, `animationiteration`, `animationend` and `animationcancel` (the animation is taken away or the element hidden), with `event.name` (the animation) and `event.elapsedTime`; starting when the element first has the animation |
| Triggers | `timeline-trigger: --t view() entry 10% exit 90%` (or its longhands; `scroll()` and named timelines too) is on while the scrolling is in that range; `animation-trigger: --t play-forwards play-backwards` (also `play`, `play-once`, `pause`, `reset`, `replay`, `none`) says what an animation does when it goes on and off; `trigger-scope` keeps a name inside an element |
| View transitions | `document.startViewTransition(change)` moves what is seen from how the page was before `change` to how it is then: the page fades over, and each element with a `view-transition-name` (a name, or `match-element`) moves by itself; `::view-transition-group()`, `-image-pair()`, `-old()` and `-new()` (`(hero)`, `(*)`, `(.card)` with `view-transition-class: card`) and `::view-transition` can be styled and animated, `:active-view-transition` and `:active-view-transition-type(slide)` hold meanwhile. `view-transition-group: contain` (`nearest`, a name) puts the groups of what is inside into `::view-transition-group-children()` of the element, which can cut them (`overflow: clip`). An app is one page: `@view-transition` does nothing in it, and a transition is always one of the whole page (no `view-transition-scope`) |
| Math | In every property: `calc()` (nested, mixing lengths and `%`), `min()`, `max()`, `clamp()`, `round()`, `mod()`, `rem()`, `abs()`, `sign()`, `sin()` ... `atan2()`, `pow()`, `sqrt()`, `hypot()`, `log()`, `exp()`, `e`, `pi`, `infinity`, `progress()`, `random()` (new numbers each start), `sibling-index()`, `sibling-count()`; units multiply and cancel out as in `calc(1px * (2em / 1px))` |
| Custom properties | `--name: value`, inherited; `var(--name)` and `var(--name, fallback)`, `env()`, `attr(name type(<length>), fallback)`, `--name(…)` of an `@function` (typed parameters, defaults, local values, `@media` inside), `if(media(...): ...; supports(...): ...; style(...): ...; else: ...)`. A value that is wrong once filled in counts as `unset` |
| Units | `px`, `cm`, `mm`, `Q`, `in`, `pt`, `pc`; `em`, `rem`, `ex`, `rex`, `cap`, `rcap`, `ch`, `rch`, `ic`, `ric`, `lh`, `rlh`; `vw`, `vh`, `vi`, `vb`, `vmin`, `vmax` and their `s`, `l`, `d` forms; `cqw`, `cqh`, `cqi`, `cqb`, `cqmin`, `cqmax`; `%`; `deg`, `grad`, `rad`, `turn`; `s`, `ms`; `dpi`, `dpcm`, `dppx`, `x` |
| At-rules | `@media` (Media Queries 5: comparisons such as `400px <= width < 900px`, `and`, `or`, `not`, `,`; `prefers-color-scheme` and `prefers-reduced-motion` are what the system asks for, `--dark`: as if it were dark), `@supports` (also `selector()`), `@container` (sizes, `style()` and `scroll-state()`: `stuck`, `snapped`, `scrollable`, `scrolled`), `@property`, `@function`, `@font-palette-values`, `@font-feature-values`, `@layer`, `@scope`, `@import`, `@keyframes`, `@font-face`, `@counter-style`; `@page` is read and has no meaning in a window |
| `display` | Every value: one word (`block`, `inline`, `inline-block`, `flex`, `grid`, `list-item`, `flow-root`, `contents`, `none`, the table ones, ...) or two (`inline flex`, `block flow-root`), the old `-webkit-box` and `-webkit-inline-box` with `-webkit-box-orient`, `-pack`, `-align`, `-direction`, `-flex`. A block inside an inline element, such as a `<div>` in an `<a>`, splits it as in a browser. A table part that is floated or positioned is a block |
| Tables | CSS 2.1 tables: `<table>`, `<caption>`, `<colgroup>`, `<col>`, `<thead>`, `<tbody>`, `<tfoot>`, `<tr>`, `<td>`, `<th>` with the browsers' own styles (rows written straight in a `<table>` get a `<tbody>`, cells outside a row a `<tr>`, and an open cell, row or group ends at the next one, as browsers read HTML), and the same `display` values on any element (parts without a table around them get an anonymous table, row or cell, as CSS says); `colspan`, `rowspan` (`0`: to the end of its group), the header first and the footer last; `table-layout: auto` (columns from their cells' narrowest and widest content, widths in pixels and `%`, spanning cells shared out) and `fixed` (the first row and `<col>` widths); `border-collapse: separate` with `border-spacing` (one or two lengths) or `collapse` (the borders between cells: the wider wins, then the stronger style, then the cell over the row, group, column, table); `caption-side`; `empty-cells`; `vertical-align` in cells (`baseline`, `top`, `middle`, `bottom`); backgrounds of columns, column groups, row groups and rows drawn under each cell; the old attributes `border`, `cellspacing`, `cellpadding`, `width`, `height`, `bgcolor`, `align`, `valign`, `nowrap`; a table's `<caption>` names it for screen readers, `<th scope="row">` is a row header. A table's box (`getBoundingClientRect`, `--dump`) holds its captions; `visibility: collapse` takes rows, row groups, columns and column groups out of the table and leaves the widths of the other columns |
| Generated content | `::before` and `::after` with `content`: strings (with `\41 ` escapes), `attr(name)`, `counter(name)` and `counters(name, ".")` with a list style (`disclosure-open` and `disclosure-closed` draw the triangle), `open-quote` / `close-quote` (`quotes`, nested) and `no-open-quote` / `no-close-quote`; `none` and `normal` make no box. `content: url()` on an ordinary element shows the picture in place of what is in it; other values change nothing there, as in browsers. The boxes take their own styles (a block `::after` with `clear: both` is the clearfix), are laid out, painted and read by screen readers with their element; the mouse over one is over its element, and their text is not selected. Counters: `counter-reset`, `counter-increment`, `counter-set` (scoped as CSS scopes them), and `list-item` that lists count by themselves (`<ol start reversed>`, `<li value>`). Pictures: `url()`, `image-set()` and gradients, also as the whole `content` of an element or an `<img>`, which then shows that picture in its own size |
| <a id="pseudo-elements"></a>Pseudo-elements | Boxes: `::before`, `::after`, `::marker`, `::first-line`, `::first-letter`, `::backdrop` (its own size, place, border, transitions; of modal dialogs and open popovers), `::details-content` (what is in a `<details>` without its `<summary>`: a `height` or `opacity` that moves as it opens, with `transition: ..., content-visibility 1s allow-discrete`), `::placeholder`, `::file-selector-button`, the `-webkit-` parts of controls and scrollbars (see Scrollbars). Looks of text: `::selection`, `::target-text` (what `#:~:text=start,end` of a link or of `location.hash` finds; it comes into view) and `::highlight(name)` ([`CSS.highlights`](web.md#highlights)) take `color`, `background-color`, `text-shadow` and `text-decoration`; the text loses its `-webkit-text-stroke` there, as in browsers. `::spelling-error` and `::grammar-error` are read and never drawn: nothing checks spelling. `getComputedStyle(el, "::marker")` works for each of them |
| <a id="selects"></a>Selects of your own | `select, ::picker(select) { appearance: base-select; }` makes a `<select>` of boxes that CSS styles fully: `::picker(select)` (the list; it opens under the select, or above), `::picker-icon`, `::checkmark` of each option, `:open`. A `<button>` as its first child holds what it shows, `<selectedcontent>` in it a copy of what is in the selected option; options hold any elements, and may be in groups, `<div>`s and between `<hr>`s |
| <a id="carousels"></a>Carousels | On an element that scrolls: `::scroll-button(left)`, `right`, `up`, `down`, the directions of text (`inline-end`) or `*` with a `content` make buttons after it that scroll by 7/8 of what it shows (`:disabled` at the end); `scroll-marker-group: after` (or `before`) with `::scroll-marker { content: ... }` on what is in it makes a marker for each, in the box `::scroll-marker-group`; a click brings its element into view. `:target-current`, `:target-before` and `:target-after` tell the marker of what is shown. `scroll-target-group: auto` does the same for the links (`<a href="#part">`) of an element, such as a table of contents. With `scroll-marker-group: after tabs` the markers work as tabs: Tab comes to the current one, the arrow keys go to the next. Not yet: `::column` |
| Floats | `float: left` or `right` (taken out of the flow, at the left or right edge, below earlier floats when there is no room; lines of text shorten beside them; placed at the top of the lines they are written among), `clear: left`, `right` or `both` on blocks and `<br>`; a block holds its floats only when it is `display: flow-root`, has `overflow` other than `visible`, or is a float, inline block, flex or grid item; such a block sits beside the floats around it |
| Flex | `flex-direction` (`row`, `column`), `flex-wrap` (`balance` with `flex-line-count` too), `flex-flow`, `gap`, `row-gap`, `column-gap`, `justify-content` (`flex-start`, `center`, `flex-end`, `space-between`, `space-around`, `space-evenly`), `align-items`, `align-self` and `align-content` (`stretch`, `center`, `flex-start` / `flex-end`, `start` / `end`, `left` / `right`, `self-start` / `self-end`, `baseline`, `last baseline`, each with `safe` or `unsafe`), `flex` (`1`, `auto`, `none`, `1 1 200px`), `flex-grow`, `flex-shrink`, `flex-basis`, `order` (layout, painting and hit testing; not the Tab order: `reading-flow` and `reading-order` change that and the order a screen reader reads in), `auto` margins (along a row they take the free room before `justify-content`; across a row or a column they push or centre the item), gaps in `%` (a row gap only when the height is given in pixels); a single line in a container with a `height` in pixels is as tall as the container. |
| Columns | `column-count`, `column-width`, `columns`, `column-height`, `column-wrap`, `column-fill`, `column-span: all`, `break-before` / `-after` / `-inside`, `orphans`, `widows` |
| Gap lines | `column-rule` and `row-rule` (width, style, color, `-inset`, `rule-break`, `rule-overlap`, `rule-visibility-items`) in the gaps of columns, grids and flex boxes |
| Grid | CSS Grid 1: `grid-template-columns` / `-rows` (px, %, em, `fr`, `auto`, `min-content`, `max-content`, `minmax()`, `fit-content()`, `repeat()` with a number, `auto-fill` or `auto-fit`, `[line names]`), `grid-template-areas`, `grid-template`, `grid`; `grid-row` / `grid-column` / `grid-area` and their `-start` / `-end` (numbers, negative numbers, names, `span`); auto-placement (`grid-auto-flow: row \| column`, `dense`), implicit tracks (`grid-auto-rows` / `-columns`), `gap`; the track sizing algorithm; `justify-items` / `-self` / `-content`, `align-items` / `-self` / `-content`, `place-*`; `order`; `align-items` / `align-self: baseline` (items in one row); `auto` margins on items (they win over the alignment in their axis); gaps in `%`; an absolutely positioned child of a positioned grid placed in the area of its grid lines (`auto` lines are the padding edges; with no insets it sits at its area's start); `subgrid` for columns and rows (the parent's track sizes and gap; its own items do not size the parent's tracks, and line names are not passed down). In right-to-left text the columns go from the right. `fr` and `%` rows count as `auto` in a grid whose height comes from its content, as in browsers |
| Boxes | `margin` (with `auto` to center), `padding`, `border` and `border-top` ... (`solid`, `dashed`, `dotted`, `double`, `groove`, `ridge`, `inset`, `outset`, `none`, `hidden`; also `border-style` and `border-top-style` ...; `inset`, `outset`, `groove` and `ridge` make their two colors from the one given, as Chrome does, and the corners are cut slantwise; on rounded corners the lines, dots and halves are drawn solid), `border-width`, `border-color`, `border-radius` and `border-top-left-radius` ... (smoothed corners that also cut the background, the borders and a picture; `%` too, and the radii down after `/`), `corner-shape` and its longhands (`scoop`, `bevel`, `notch`, `squircle`, `square`, `superellipse()`), `width`, `height`, `min-width`, `max-width`, `min-height`, `max-height`, `box-sizing`; sizes by content (`min-content`, `max-content`, `fit-content`, `stretch`, `-webkit-fill-available`); `justify-self` and `align-content` on blocks; `margin-inline`, `margin-inline-start` / `-end`, `padding-inline` ..., `margin-block` ..., `padding-block` ... (start is the left in left-to-right text, the right in right-to-left) |
| Scrolling | `overflow`, `overflow-x` and `overflow-y`: `hidden` cuts what is inside to the padding box, `clip` too but without being a box that can scroll (`overflow-clip-margin` leaves room around it), `auto` and `scroll` also scroll it, with a thin scrollbar drawn over the right edge (`auto`: when the inside is taller). A page with `direction: rtl` starts at its right edge and scrolls to the left |
| Scroll snapping | `scroll-snap-type`, `scroll-snap-align`, `scroll-snap-stop`, `scroll-padding`, `scroll-margin` |
| Scroll anchoring | what is in view stays in place when something above it changes size (`overflow-anchor: none` turns it off) |
| Where scrolling starts | a box begins scrolled to its child with `scroll-initial-target: nearest` |
| Resizing | the corner of a `<textarea>`, or of a box with `resize: both` / `horizontal` / `vertical` whose `overflow` is not `visible`, is dragged larger within `min-` and `max-` sizes (left corner in right-to-left); `preventDefault()` on `mousedown` stops it |
| `zoom` | scales an element's lengths, text, pictures and controls, and is inherited; `rect()` gives the zoomed box |
| Motion paths | `offset-path` (`path()`, `ray()`, basic shapes, boxes), `offset-distance`, `offset-rotate`, `offset-anchor`, `offset-position` |
| SVG shapes | `rect()` of a shape in an `<svg>` is its box on the page; the mouse hits the shape, not the box |
| Anchor positioning | `anchor-name`, `position-anchor`, `position-area`, `anchor()`, `anchor-size()`, `anchor-center`, `anchor-scope`, `position-try` with `-fallbacks` and `-order`, `position-visibility` |
| Scroll and view timelines | `animation-timeline` (`scroll()`, `view()` or a name), `scroll-timeline`, `view-timeline` with `view-timeline-inset`, `timeline-scope`, `animation-range` |
| Pseudo-elements | `::before`, `::after`, `::marker`, `::first-letter`, `::first-line`, `::placeholder`, `::selection`, `::backdrop`, `::file-selector-button`, `::details-content` (what a `<details>` shows below its `<summary>`, with its own size, borders and transitions) |
| Parts of controls | `::-webkit-slider-runnable-track` / `-thumb`, `::-webkit-meter-bar`, `::-webkit-color-swatch`, `::-webkit-search-cancel-button`, `::-webkit-inner-spin-button` and the other `::-webkit-` parts of these |
| Scrollbars | `scrollbar-width` and `scrollbar-color` for the thin ones. `::-webkit-scrollbar` with a `width` or `height` makes the page's own, which take room from the content as in Edge, also for the window (`html::-webkit-scrollbar`, or without an element); `-thumb`, `-track`, `-track-piece`, `-button`, `-corner` and `::-webkit-resizer` with their states (`:hover`, `:active`, `:horizontal`, `:vertical`, `:start`, `:end`, `:increment`, `:decrement`, `:single-button`, `:corner-present`, `:enabled`, `:disabled`, ...); `scrollbar-gutter` keeps their room. With `scrollbar-width` or `scrollbar-color` the thin ones are back |
| Looks | `opacity` (the element with what is inside, as one), `filter` (the element with what is inside, as one; `blur()`, `brightness()`, `contrast()`, `grayscale()`, `invert()`, `opacity()`, `saturate()`, `hue-rotate()`, `sepia()`, `drop-shadow(x y blur color)`, `url(#id)` of an svg `<filter>` in the page, several in order; a function it does not know drops the whole value), `box-shadow` (a list: offsets, blur, spread, color, `inset`; the first on top; outer ones outside the box, inset ones inside the padding box), `outline`, `outline-width`, `outline-color`, `outline-style` (the border styles; solid on rounded corners), `outline-offset` (following the rounded corners), `cursor` (the system's pointers: `pointer`, `text`, `wait`, `progress`, `crosshair`, `not-allowed`, `move`, `grab`, `help`, the `*-resize` ones; others are the arrow) |
| Colors | Every color of CSS Color 5: names, `#rgb` to `#rrggbbaa`, `rgb()`, `hsl()`, `hwb()`, `lab()`, `lch()`, `oklab()`, `oklch()`, `color()` with every color space, `color-mix()`, relative colors (`oklch(from red l c h)`), `light-dark()` (also of two background pictures), `contrast-color()`, the system colors, `transparent`, `currentcolor`; colors outside what the screen shows are brought in as Chrome does |
| Backgrounds | `background` with all its longhands, any number of layers, the first on top: `background-image` (`url()`, also `data:` addresses; `image-set()`, also as `-webkit-image-set()`: the picture for the screen's scale; `linear-gradient()`, `radial-gradient()`, `conic-gradient()` and `repeating-` each of them), `background-position` (`-x`, `-y`; one to four values), `background-size`, `background-repeat` (`space` and `round` too), `background-attachment` (`fixed`, `local`), `background-origin`, `background-clip` (`text` too), `background-blend-mode`. The background of `<html>` or `<body>` covers the window |
| Mouse and typing | `-webkit-user-drag` (`element`: can be dragged, `none`: not), `-webkit-user-modify` (what can be typed into), `app-region: drag` (moves the window, on Windows; `no-drag` for the buttons in it), `scroll-axis-lock` (read; the mouse and the wheel never lock to an axis) |
| Pictures in a style | wherever a picture can be: `url()` of a file of the site, a `data:` address or an address on the network, the gradients, `image-set()` (the one that suits the screen), `-webkit-cross-fade()`, `image()` with a color; `image-orientation` (a photo is turned as its EXIF data says; `none`: as stored); `-webkit-box-reflect` (a mirrored copy beside the element) |
| Shapes | `shape-outside` (every shape, `margin-box` ..., a picture or gradient with `shape-image-threshold`) and `shape-margin`: lines follow the shape of a float; `border-shape` (one shape, or an outer and an inner one); `initial-letter` on `::first-letter`; `margin-trim` |
| Masks | `mask` and its longhands, as for backgrounds, with `mask-mode` and `mask-composite`; `-webkit-mask-box-image` and its longhands; `clip-path` with every shape (`inset()`, `circle()`, `ellipse()`, `polygon()`, `path()`, `rect()`, `xywh()`, `shape()`); `clip` |
| Picture borders | `border-image` with `-source`, `-slice` (`fill`), `-width`, `-outset`, `-repeat`; `box-decoration-break: clone` |
| Fonts | `font` and all its longhands: `font-family` (a list; `system-ui`, `sans-serif`, `serif`, `monospace`, `cursive`, `fantasy`), `font-size`, `font-weight` (1 to 1000), `font-style`, `font-stretch` (the family's nearest width, a variable font's `wdth`), `font-variation-settings`, `font-optical-sizing`, `font-variant` with its longhands (small capitals are made from capitals when the font has none), `font-feature-settings`, `font-kerning`, `font-size-adjust`, `font-synthesis` |
| Fonts of the page | For the fonts of `@font-face` only, as in Chrome: `font-palette` (`light`, `dark`, a palette of `@font-palette-values`; not `palette-mix()`), `font-language-override`, `stylistic()`, `styleset()`, `character-variant()`, `swash()`, `ornaments()` and `annotation()` with names from `@font-feature-values`. `@font-face` takes all its descriptors: `src` lists with `local()`, `format()` and `tech()`, `unicode-range`, `size-adjust`, `ascent-override`, `descent-override`, `line-gap-override`, ranges of weight, width and slant, feature and variation settings (`font-display` has no meaning: the fonts are in the program) |
| Trimmed lines | `text-box`, `text-box-trim`, `text-box-edge`; `baseline-source`; `text-autospace` (also between elements); `text-transform: math-auto`. `alignment-baseline`, `baseline-shift` and `dominant-baseline` do nothing to HTML text |
| Custom properties | `@property` (`syntax`, `inherits`, `initial-value`): the computed value, what a wrong value falls back to and what is inherited are as in Chrome. In transitions and animations they move by their type |
| Languages | `lang` picks the quotation marks of `<q>` and `quotes: auto`, the capital letters of Turkish, Azerbaijani, Greek, Lithuanian and Dutch, the fonts of Chinese, Japanese, Korean, Cyrillic, Arabic and Hindi text, and the forms of letters a font has for a language |
| Text | `line-height`, `letter-spacing`, `word-spacing`, `text-align`, `text-align-last`, `text-justify`, `text-indent` (with `hanging` and `each-line`), `text-transform`, `white-space` with its longhands, `text-wrap` (`balance`, `pretty`), `tab-size`, `overflow-wrap`, `word-break`, `line-break`, `hyphens` (a soft hyphen `&#xAD;` may cut a word; words are not cut by a dictionary), `hyphenate-character`, `vertical-align`, `-webkit-text-security`, `visibility`. Lines break where Chrome breaks them |
| Lines and marks on text | `text-decoration` with its longhands (`solid`, `double`, `dotted`, `dashed`, `wavy`), `text-underline-offset`, `text-underline-position`, `text-decoration-skip-ink` (a line leaves room around the letters it would cross), `text-decoration-inset`, `text-fit`, `text-emphasis` with its longhands, `text-shadow`, `-webkit-text-stroke`, `-webkit-text-fill-color`, `paint-order`; drawn as Chrome does |
| Lists | `list-style`, `list-style-type` (every counter style of CSS Counter Styles 3, a string, `symbols()`, and your own from `@counter-style`), `list-style-position`, `list-style-image` (a picture or a gradient) |
| Right-to-left text | Arabic and Hebrew are laid out by the Unicode bidi algorithm, line by line (lines break in logical order, then each line is put in order); `direction` (`ltr`, `rtl`; inherited), `unicode-bidi` (`normal`, `embed`, `isolate`, `bidi-override`, `isolate-override`, `plaintext`), the `dir` attribute (`ltr`, `rtl`, `auto`: from the first strong letter, or a field's value), `<bdi>`, `<bdo>`; brackets mirrored; Arabic letters joined (the font's own forms, `لا` as one glyph); a right-to-left block sits at the right of its parent; fields and text areas take the direction too (caret, clicks and selection by where the characters are drawn; the arrow keys move through the text in logical order, `ArrowLeft` going back in a left-to-right field and forward in a right-to-left one). Flex rows and grid columns go from the right |
| Vertical text | `writing-mode` (`vertical-rl`, `vertical-lr`, `sideways-rl`, `sideways-lr`) on any element or the whole page: lines go down (up in `sideways-lr`) and blocks beside each other, and with them margins, floats, tables, flex and grid containers, `inline-size`, `margin-block`, `inset-inline` and the other logical properties; `text-orientation`, `text-combine-upright: all`; the caret, selection and arrow keys follow the lines. Sliders, `<progress>`, `<meter>` and buttons stand too. Not done: text fields, `<textarea>` and `<select>` stay horizontal |
| Ruby | `<ruby>` with `<rt>`, `<rp>` and `<rb>`, `display: ruby` and `ruby-text`: an annotation over its text, several levels by nesting; `ruby-position` (`over`, `under`), `ruby-align`, `ruby-overhang`. A text and its annotation stay on one line |
| Attributes | `hidden`, `<input type="hidden">` |

Some properties mean nothing in a window and are accepted without a warning: `page`, `size`,
`page-orientation`, `math-depth`, `math-shift`, `math-style`, `print-color-adjust`,
`forced-color-adjust`, `dynamic-range-limit`, `speak`, `hyphenate-limit-chars` (words are not cut
by a dictionary), `interest-delay` and its longhands (read only), and `text-spacing-trim: normal`
and `space-all` (East Asian punctuation is not trimmed).

The compiler knows every property of CSS and what each one takes. A name or value that CSS does
not have is dropped, as browsers drop it, and `av check` says so (`W0662`, with the name
that was probably meant); so are rules with a pseudo-element or pseudo-class that no browser has (`::befor`, `:hoverr`). A property the app does not draw yet is read, kept and ignored, so the
same style works in a browser; `av check --app` lists it once per style file (`W0661`):

```text
warning[W0662]: there is no CSS property `colr`; did you mean `color`?
  --> look.avs:2:3
warning[W0661]: an app does not draw `mask-border` yet
  --> look.avs:3:3
```

`av run` and `av build` say nothing about either. Margins collapse as in a browser: between blocks
one under the other into the larger one, and a block's top margin with its first child's (its
bottom margin with its last child's) when no border, padding or height is between them; a flex
or grid container, an inline block and a clipped block (`overflow` other than `visible`) keep
their children's margins inside.

## Text and pictures

- **Text** is drawn with **the system's fonts** in a native program on Windows (in the window,
  and also with `--render`, `--dump` and the other actions of the built program): GDI opens the
  font of `font-family` (the first one of the list the system has; `system-ui` is Segoe UI,
  `sans-serif` Arial, `serif` Times New Roman, `monospace` Consolas, and none at all Times New
  Roman, as in browsers), at `font-size`, `font-weight` and `font-style`, measures the text for
  the layout with that same font and draws it smoothed (anti-aliased) in its color. Every
  alphabet the system's fonts cover works (Windows finds a font for Chinese, Japanese, Korean,
  Greek, Cyrillic, ... when the named one lacks a character); Chinese, Japanese and Korean lines
  break between any two characters, other text between words. Text is kept as Unicode code
  points; an accent typed after its letter (`e` + U+0301), a joiner or a variation selector
  stays with its character for the caret, Backspace and Delete. Fields and buttons use
  `sans-serif` at 13.333px unless the style says otherwise, `pre` and `code` `monospace`.
- Elsewhere, and always on the interpreter (`av run --app page.avp -- --render page.png`, which
  cannot call the system), and with `--bitmap-font`, text is drawn with a small built-in bitmap
  font: the printable ASCII characters, 5 x 8 pixels each in a cell of 6 x 8, made larger by a
  whole factor (a 16px font is drawn at twice the size, 24px at three times). Every character
  is equally wide (`font-size` x 0.75 for most sizes). Other characters show as `?`;
  `font-family` and `italic` are ignored; bold is the same glyphs drawn twice. The same page
  therefore has other text widths with the two fonts: tests that compare exact boxes or pixels
  pass `--bitmap-font`.
- **Pictures** (`<img>`, and `background: url(...)` / `background-image` in a style) are PNG,
  JPEG, BMP, GIF or WebP files of the site: `av` builds each file (up to 128 MiB) into the
  program, so an app is still one file, and the engine decodes it the first time it is drawn
  ([internal.image](internal-image.md)) and scales it smoothly (bilinear) to its box, keeping
  each picture at its last size (much smaller than the file: the average of what falls on each pixel). An `<img>` takes the size of its file, or what the style says
  (`width: 100%` keeps the picture's proportions); `object-fit` (`fill`, `contain`, `cover`,
  `none`, `scale-down`) places it in its box, centered, and `border-radius` rounds it. A
  background picture fills the padding box: at its own size from the top left and repeated,
  or as its properties say (see Backgrounds below); its tiles start on whole pixels. A
  picture that cannot be read (another format, larger than 128 MiB) is drawn as a grey box with its `alt` text, with the size of its
  `width` and `height` attributes. A picture with an `http:` or `https:` address, in a page or a style, is fetched while the app runs: the page
  is drawn before it arrives, and an `<img>` then gets a `load` or an `error` event (`complete`: whether it is there). `srcset` (`2x`, `400w` with `sizes`) and the `<source>`s of a `<picture>` (`media`,
  `type`) give the picture that suits the window and its scale; each file they name is built in. The `<area>`s of a
  `<map>` (`usemap`) take clicks, the focus and the hand pointer. An animated GIF or WebP plays (each frame for its own time,
  as many rounds as the file says, then it stays on its last frame), painting only its own box
  again; one that is out of sight waits, and so do all of them while the window is minimized.
- **Fields** (`<input>`, `<textarea>`) show their `value` (a password as dots, `*` with the bitmap font) or, when it is
  empty, their `placeholder` in grey; a long value is cut so that the caret stays in view; a
  `<textarea>` shows `rows` lines (2 by default), wrapped, with a thin bar when it holds more.
  `resize` (`both` by default, `none`) says whether its corner has the two slanted lines.
- **Without a style** a page looks as in Chrome on Windows: the sizes, margins and list markers of HTML's own elements, and
  the browser's drawing of every control: fields and lists in a thin grey frame, a light grey button with round corners, a
  checkbox, radio button and slider in blue, the arrow of a `<select>`, the step arrows of a number field (while the mouse or
  the keys are on it), the bars of `<progress>` and `<meter>` (green, yellow or red by `low`, `high` and `optimum`), a color
  in its frame, the calendar of a date field, a `<legend>` in the border of its `<fieldset>`. A control under the mouse is a
  little darker, a pressed one lighter, a `disabled` one faded; no `:hover` rule is needed for it.
- **A style of your own** replaces that drawing: a button, field or list with a `background`, a `border` or a `border-radius` in the
  page's CSS gets exactly that box, and hover and pressed looks come from your `:hover` and `:active` rules. `appearance: none`
  takes the browser's drawing away as well where a border does not (a checkbox, a radio button, a slider, the arrow of a `<select>`,
  the bar of `<progress>`).
- **On a dark ground** (`:root { color-scheme: dark; }`, or `light dark`: as the system is set) the page is nearly black with white
  text, every control has Chrome's dark look, and the window has a dark title bar (Windows 10 from 1809 on, macOS from 10.14 on, and
  on Linux the window managers that follow `_GTK_THEME_VARIANT`, such as GNOME's). `color-scheme` on one element changes the controls
  in it, and `light-dark(white, #222)` in your own CSS gives the color for the ground the element is on.
- **`accent-color`** colors ticked boxes, sliders and progress bars. When it stands out too little from the control's ground (a
  contrast below 3 to 1), the control is drawn as on the other ground, as in Chrome: a yellow checkbox has a dark mark.

### Files built in

Besides the pictures, `av` builds into the program (each file up to 128 MiB, of the site's
folder; large files make the native build slower: a 650 KB font adds about 20 seconds):

- **On Linux and macOS** a native program draws text with the system's font files (TrueType and
  OpenType `.ttf`, `.otf`, `.ttc` in `/usr/share/fonts`, `~/.local/share/fonts`, ...; on macOS
  `/System/Library/Fonts`, `/Library/Fonts`, `~/Library/Fonts`), read and drawn by Aevium's own code
  (`internal.ttf`, `internal.glyphRaster`, `lib/ui/paint/fonts.av`; no fontconfig, FreeType or Core Text):
  the first family of `font-family` there is (`sans-serif` and `system-ui` are DejaVu Sans,
  Noto Sans or Liberation Sans on Linux, Helvetica and Helvetica Neue on macOS; `serif` DejaVu
  Serif / Times; `monospace` DejaVu Sans Mono / Menlo; none at all `serif`), the nearest weight and
  the italic, a slanted or bolder copy when the family has none; kerning and ligatures; a
  character the font lacks comes from the next family of the list, then from a list of broad,
  Chinese, Japanese, Korean and symbol fonts, then from any installed font that has it. The text
  is drawn at the screen's scale, so it stays sharp. The fonts are found on the first text of a
  run and the list is kept for the next runs (`~/.cache/aevium/fonts.idx`, on macOS
  `~/Library/Caches/aevium/fonts.idx`). Colour emoji fonts (Noto Color Emoji, Apple Color Emoji) take the
  emoji (and a character followed by U+FE0F) and draw them in their colours (COLR, CBDT, sbix), also on the GPU
  page; so does a page font with colour glyphs. A variable font is set to the weight, `font-stretch`,
  `font-variation-settings` and the size (`opsz`). Not done: hinting.
- **Fonts** of `@font-face { font-family: "Brand"; src: url(brand.ttf) }` (a `.ttf`, `.otf`,
  `.woff` or `.woff2` file, or `local(Name)`; the first of `src` that can be used), each face of a family (a rule with
  `font-weight: 700` or `font-style: italic` is the bold or italic face; a range such as
  `font-weight: 100 900` for a variable font): on Windows the program gives them to the system for
  itself when it starts (`AddFontMemResourceEx`, WOFF files unpacked first), and `font-family: "Brand"` finds the font by
  the name written inside the file; nothing is installed. On Linux and macOS the program reads
  them from itself, with the rule's `font-weight`, `font-style` and `font-stretch` in place of what the file says.
  With the bitmap font (and on the interpreter) text keeps the bitmap font.
- **Files the page or a web script names**: an address in the page (`<link rel="preload"
  href="data.json">`, `<a href="notes.txt">`) and a string of a web script that names a file
  of the site (`fetch("./data.json")`, `new Audio("ding.wav")`; relative to the script, or to
  the site with `/`). `fetch` of such an address (`./data.json`, `data.json`, `/data.json`)
  answers from the program itself, before any server: status 200, its text, a
  `content-type` by its extension. A string inside a template's `${...}` counts too
  (`` `${fetch("./rich.woff")}` ``), but a string built at run time (`` `${name}.json` ``) is not
  seen: name the file in the page.
- **Sounds**: `new Audio("ding.wav")` is a WAV file (PCM of 8, 16, 24 or 32 bits, or float of 32 or 64 bits; MP3, Ogg and the
  rest are refused with an `error` event and a line on the error output) built into the app,
  played through `internal.playback` in a window started by a person (Windows, Linux through
  ALSA, macOS through AudioToolbox). `play()` starts it, or goes on where `pause()` stopped it
  (from the start after the end), and does not wait; `pause()`, `volume` (0.0 to 1.0, a value
  outside that is brought within it), `loop`, `currentTime` (read; set: moves a playing sound,
  about 50 ms off), `duration` (0 when the file is not built in), `paused` and `ended` work as in a
  browser. `addEventListener` takes `play`, `pause`, `ended` (not for a looping sound),
  `volumechange` and `error`. Any number of sounds play at once, mixed. While one plays the
  window wakes every 25 ms to notice its end. `currentTime` of a sound on a device is
  about 50 ms old and ahead of what is heard by the device's own buffer, so `pause()` then
  `play()` skips a little. On the command line and in tests it prints `[audio] ding.wav` at each
  `play()` and plays into nothing, but time still passes for it (`--wait`): it ends, pauses and
  keeps `currentTime` as on a device, which a test can read.

## HTML that does nothing in an app

Every element and attribute of HTML can stand in a page. These have no meaning in an app and are left alone:

- `<iframe>`, `<frame>`, `<embed>`, `<video>`: there is no page inside a page, no plug-in and no video; nothing is shown and
  they take no room. An `<object>` shows what is inside it, never its `data`. `av check --app` says so (`W0663`).
- `<audio>` in the page shows no controls and plays nothing: play sounds with `new Audio(...)`.
- `<noscript>` is never shown, `<base>`, and `<meta>` and `<link>` other than styles, icons and `color-scheme`.
- What a browser does over the network or for its own safety: `crossorigin`, `integrity`, `referrerpolicy`, `nonce`, `ping`,
  `fetchpriority`, `loading`, `decoding`, `sandbox`, `allow`.
- Hints to a browser's helpers: `autocomplete`, `autocapitalize`, `autocorrect`, `spellcheck`, `translate`, `inputmode`,
  `enterkeyhint`, `itemprop` and the other `item...` attributes, `is`, `part`, `exportparts`, `slot`.

## Mistakes

| Code | |
|---|---|
| `E0660` | the page has a script that is JavaScript (a `.js` file, or code in `<script>`): an app runs web scripts only |
| `E0610`, `E0650` | as for a web site: a style or web script the page names does not exist, or is outside the site's folder |
| `W0661` | (`av check --app` only) a property or value of a style that the app does not draw |
| `W0662` | (`av check` only) a property CSS does not have, or a value the property does not take |
| `W0663` | (`av check` only) an element or attribute HTML does not have, or an element an app does not show (`<iframe>`, `<embed>`, `<video>`, `<object data="...">`) |

### Several windows

Each window of an app is a program of its own: `window.open("note.avp")` starts the program
built from `note.avp` (a page of the app, from the folder of this page) next to this one, and
gives an `OpenedWindow`. The two talk with messages: `postMessage(text)` sends a text, and the
other window's `window` gets a `message` event with it as `event.data`. `window.opener` is the
window that opened this one (null for the first). `close()` closes a window this one opened;
`window.close()` closes this one. `closed` tells whether it has closed. When the opener ends,
the windows it opened close too.

```avw
// main.avw
let note: OpenedWindow || null = null
window.addEventListener("message", (e) => { print(`note says ${e.data}`) })
document.querySelector("#open")!.addEventListener("click", (e) => {
    note = window.open("note.avp")
})
document.querySelector("#send")!.addEventListener("click", (e) => { note!.postMessage("hello") })
```

```avw
// note.avw
window.opener!.postMessage("ready")
window.addEventListener("message", (e) => {
    if (e.data == "bye") { window.close() }
})
```

`av build --app main.avp` also builds every page the scripts name (a string ending in `.avp`,
as in `window.open("note.avp")`), into the same folder: `main.exe` starts `note.exe` from beside
itself. `av run --app` starts it the same way it was started. What an opened window prints shows
in the output of the one that opened it.

On the command line (no window), an opened window runs without one too, and the opener waits for
it with `--wait-windows`: time passes for real there, since another program answers.

```text
main.exe --click "#open" --wait-windows 5000 --click "#send" --wait-windows 5000
note says ready
```

Built for a browser, `window.open` is the browser's: `note.avp` becomes `note.html`, and a page
gets messages only from its opener and the windows it opened, while they show a page of the same
site.

## What is not there yet

Pages and styles:

- `<video>`, text tracks, `<audio controls>`, and sounds other than WAV;
- printing: `window.print()` says it cannot, `@page` is read only;
- `<foreignObject>` inside an `<svg>` (it shows nothing); `interestfor`; a search in the page;
- shadow roots and custom elements (`attachShadow`, `slot`, `::slotted`, `::part`): use [components](web.md#components);
- style sheets made while the page runs, other than `addKeyframes` and `addFontFace`;
- fonts of `@font-face` with the bitmap font; a `@font-face` inside a `@media` that does not hold is loaded all the same;
- text fields, `<textarea>` and `<select>` in vertical text; a line that ends inside an annotated text (`<ruby>`); hyphens from a dictionary (`hyphens: auto`);
- `mask-border`, `frame-sizing` and `text-spacing-trim: space-first` / `trim-start` (`W0661`); `::column`, `::spelling-error`,
  `::grammar-error`; `Element.startViewTransition`; a transition of the list of a select of your own when it closes;
- scrollbars that take room without being styled.

The system:

- the camera, the microphone, the place of the device, Bluetooth, USB and speech;
- macOS: notifications, and the bridge to VoiceOver (Windows has UI Automation, Linux AT-SPI2; the tree they read: `--a11y`);
- Linux: Wayland without XWayland, pens and touch, the display's own refresh for frames;
- dragging something out of the window, and files into it on Linux; the tray icon's menu on Windows and macOS;
- an installer; the icon inside the `.exe` from a JPEG or BMP (PNG only now); files over 128 MiB built in.
