# internal.appTest

> **In short.** Tests for apps (`.avp` pages, [apps](apps.md)) written in Aevium: a `test` function
> opens an app, clicks, types, presses keys, lets time pass, and reads what the page shows: an
> element's text, the laid-out page, pixels, a PNG. The app runs as a program of its own, driven
> with the same actions as its command line ([apps](apps.md#the-command-line-of-an-app)), so a
> test sees what a person would and cannot reach into the app's state.

**On this page**: [`open`](#apptestopenpage-options-target) · [`start`](#appteststartprogram-options) · [`App`](#app) · [how it works](#how-it-works) · [limits](#limits)

```aevium
import * as appTest from internal.appTest
import { assertEq } from internal.test

function testMoreCounts() {
    const app = appTest.open("src/index.avp")
    assertEq(app.text("#count"), "0")
    app.click("#more")
    app.click("#more")
    assertEq(app.text("#count"), "2")
    app.close()
}
```

### `appTest.open(page, options?, target?)`

`open(page: string, options: string[] = [], target: string = "interp"): App`: starts the app of a
page (`av run --app <page> -t <target> -- --bitmap-font <options> --drive`) and waits until the page
is ready. `options` are command-line options that come before any action (`["--size", "320x200"]`,
`["--storage", "test.storage"]`); the bitmap font makes the layout the same on every computer. The
`av` used is the one running the test (`AEVIUM_AV` names another; a compiled test uses `av` on the
`PATH`).

### `appTest.start(program, options?)`

`start(program: string, options: string[] = []): App`: the same for a built app (`av build --app`:
`dist/index.exe`), started as `<program> --bitmap-font <options> --drive`.

## `App`

`export class App`: an app being driven. Every method waits until the app has done the action; an
action that cannot be done (no element at a selector) throws an `Error` with the engine's message
(`appTest: --click: nothing at `#x``), and so does an app that ended (with what it wrote to its
errors) or did not answer within `timeoutMs` (60 000 ms, a field).

| Method | |
|---|---|
| `click(target): string` | clicks an element: a CSS selector (`"#more"`, the first match) or a point (`"120,40"`); like the methods below that act, it gives what the page printed meanwhile (`console.log` lines) |
| `type(target, text)` | types text into a field (it gets the focus; one `input` event) |
| `key(key)` | presses a key on the focused element: `"Enter"`, `"Tab"`, `"Ctrl+A"`, `"Shift+ArrowDown"` |
| `keys(text)` | types the characters one key at a time |
| `wait(ms)` | lets time pass: timers run, transitions and animations move |
| `frames(count)` | runs frames of 1/60 s (`requestAnimationFrame`, timers, painting) |
| `text(target): string` | the element's text as the page shows it now (a field: its value) |
| `title(): string` | the page's title |
| `dump(): string` | the laid-out page as `--dump` prints it: a line per element and text, with place and size |
| `pixel(x, y): string` | the color drawn at a point: `"#1e1b2e"` (`"outside"` beyond the page) |
| `render(path)` | paints the page into a PNG file |
| `run(line): string` | any actions written as on the command line (`"--scroll 200 --a11y"`): what the app printed for them |
| `close(): integer` | ends the app; its exit code |

`started` (a field) is what the page printed while it started (its scripts' `console.log`).

## How it works

`--drive` (an option of every app, [apps](apps.md#the-command-line-of-an-app)) makes the engine
read actions from its standard input, one line at a time, and print `--drive done` after each
line; `App` writes a line for each call and reads the app's output up to that mark. An action that
fails prints `--drive error <message>` and the app goes on, so one test can check a failure and
carry on.

## Limits

- One app per `App`; apps of several tests run one after another (each is a program: about a
  second to start on the interpreter).
- The real window is not driven (no `--window`): what is tested is what the command line shows.
- No access to the page's own variables: a test reads what the page shows.

See also: [apps](apps.md), [internal.test](internal-test.md).
