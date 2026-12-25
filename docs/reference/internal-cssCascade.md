# internal.cssCascade

> **In short.** CSS selectors and the cascade for the parsed HTML tree of `lib/web/html.av`. `parseSelectorList(text)` reads
> Selectors Level 4 (type, `*`, `#id`, `.class`, attribute selectors, the four combinators, selector lists, `:not` `:is` `:where` `:has`,
> the `:nth-*` family with `of S`, `:root` `:empty` `:link` `:checked` `:disabled` `:enabled`); `specificity` and `matches` work on one
> selector; `querySelectorAll(root, text)` finds elements. `parseSheet` reads a style sheet and `cascade(root, sheets)` gives each
> element its winning declarations (origin, `!important`, layers, specificity, order, `style=""`, inheritance, `inherit` / `initial` /
> `unset`) as a map from property to value text. Values are not computed (no `em` or `%`).

**On this page**: [`parseSelectorList`](#csscascadeparseselectorlisttext) · [`specificity`](#csscascadespecificitysel) ·
[`matches`](#csscascadematchessel-node) · [`querySelectorAll`](#csscascadequeryselectorallroot-text) ·
[`parseSheet`](#csscascadeparsesheettext-origin-medium) · [`cascade`](#csscascadecascaderoot-sheets) ·
[`parseDeclarations`](#csscascadeparsedeclarationstext) · [`isInherited`](#csscascadeisinheritedproperty) ·
[`valueText`](#csscascadevaluetextvalues) · [classes](#classes)

```text
import * as html from internal.html
import * as cc from internal.cssCascade

const doc = html.parse("<ul><li class=on>1</li><li>2</li></ul>")
print(cc.querySelectorAll(doc, "li.on + li").length)   // 1
const style = cc.cascade(doc, [cc.parseSheet("ul { color: red } li { width: 1px }")])
```

### `cssCascade.parseSelectorList(text)`

`parseSelectorList(text: string): Selector[]`: the comma-separated selectors. A bad selector throws a `SelectorError` that says what is
wrong. Inside `:is()` and `:where()` a bad selector is dropped (the list is forgiving); everywhere else (also `:not()`, `:has()`) one bad
selector makes the list invalid. Not supported (refused): namespaces (`ns|a`, `*|a`), pseudo-elements (`::before`), `&`, pseudo-classes
other than those named above. `:hover`, `:active`, `:focus`, `:focus-within`, `:focus-visible`, `:visited` and `:target` are accepted and
never match (a parsed tree has no pointer or history).

### `cssCascade.specificity(sel)`

`specificity(sel: Selector): integer[]`: `[ids, classes, types]` as Selectors 4 defines it: `:is()`, `:not()`, `:has()` count their most
specific argument, `:where()` counts nothing, `:nth-child(.. of S)` counts one class plus the most specific `S`. Compare the three numbers
in order.

### `cssCascade.matches(sel, node)`

`matches(sel: Selector, node: html.Node): boolean`: does the element match? Names of HTML elements and of attributes match without regard to
case; class and id values with case; the values of the HTML attributes that Selectors 4 lists (`type`, `lang`, ...) without case unless
the selector says `s`. Only the HTML namespace has these rules; quirks mode is not looked at.

### `cssCascade.querySelectorAll(root, text)`

`querySelectorAll(root: html.Node, text: string): html.Node[]`: the elements below `root` (not `root` itself) that match any selector of
the list, in document order. Throws `SelectorError` for a bad selector.

### `cssCascade.parseSheet(text, origin?, medium?)`

`parseSheet(text: string, origin: string = "author", medium: string = "screen"): Sheet`: reads a style sheet. `origin` is `"user-agent"`,
`"user"` or `"author"`. Style rules, `@media` and `@layer` are kept; `@media` matches the media types `all` and `medium` (with `not` and
`only`), and a query with a feature in parentheses never matches. Other at-rules (`@import`, `@supports`, `@font-face`, ...) are skipped. A
rule with a bad selector is dropped and listed in `errors`.

### `cssCascade.cascade(root, sheets)`

`cascade(root: html.Node, sheets: Sheet[]): StyleMap`: styles every element at or below `root`. Per property the winner is chosen by (1) origin
and importance (normal: user-agent, user, author; `!important` reverses it), (2) cascade layer (a later layer wins; unlayered wins over
layered; reversed for `!important`), (3) the `style=""` attribute, (4) specificity, (5) order of appearance (sheets in the list order).
Inherited properties (see `isInherited`) copy from the parent; `inherit` takes the parent's value, `initial` leaves the property out,
`unset` is `inherit` for inherited properties and `initial` for the rest (`revert` and `revert-layer` are treated as `unset`). Shorthands
are expanded into longhands when the declarations are read (see [internal.cssShorthand](internal-cssShorthand.md)), so the map holds longhands only; every
declaration, also each one of a rule, has its own place in the order of appearance. `StyleMap.elements` and `StyleMap.styles` run in document order; `styleOf(node)` finds one element's map (null if absent).

### `cssCascade.parseDeclarations(text)`

`parseDeclarations(text: string): Decl[]`: the declarations of a block's text or a `style` attribute: lower-case names (custom properties
keep case), value text, `important`. A shorthand becomes one `Decl` per longhand (all with the shorthand's `important`); an invalid shorthand is dropped.

### `cssCascade.isInherited(property)`

`isInherited(property: string): boolean`: `color`, `font-*`, `line-height`, `text-align`, `visibility`, `white-space`, `direction`,
`letter-spacing`, `word-spacing`, `list-style-*`, `cursor`, `text-indent`, `text-transform`, `tab-size`, `quotes`, `word-break`,
`overflow-wrap`, `border-collapse`, `border-spacing`, `caption-side`, `empty-cells`, `writing-mode` and custom properties (`--x`).

### `cssCascade.valueText(values)`

`valueText(values: css.CssNode[]): string`: the CSS text of component values from `cssSyntax` (white space runs become one space, comments are gone).

### `cssCascade.setStateHook(hook)`

`setStateHook(hook: ((string, html.Node) => integer) || null)`: lets a browser answer for the pseudo-classes of a live page (`:hover`, `:focus`, `:checked` of a control the user changed, `:invalid`, ...). The hook gives 1 (matches), 0 (does not) or -1 (the cascade decides from the tree). `null`: no hook.

### `cssCascade.setShadowHooks(rootOf, sheetsOf)`

`setShadowHooks(rootOf: ((html.Node) => html.Node || null) || null, sheetsOf: ((html.Node) => Sheet[]) || null)`: shadow trees, set by the browser: an element's shadow root (a fragment named `#shadow-root` whose parent is the host) and the style sheets inside a shadow root. With them each shadow tree is styled by the user agent's sheets and its own (the page's rules do not reach in); `:host` / `:host(...)` rules style the host (below the page's normal rules, above its important ones); a host's children inherit from the `slot` they go to.

### `cssCascade.setMediaEnv(env)`

`setMediaEnv(env: MediaEnv)`: what `@media` features are tested against from now on. The default is an 800 x 600 view, light, motion allowed, 1 dppx.

### `cssCascade.mediaQueryMatches(query, env?)`

`mediaQueryMatches(query: string, env: MediaEnv || null = null): boolean`: does a media query list (`"screen and (min-width: 600px)"`, `"(prefers-color-scheme: dark)"`) match the view of `setMediaEnv`, or `env` when given? An empty list matches.

### `cssCascade.setQuirks(on)`

`setQuirks(on: boolean)`: quirks mode from now on (a document without a standards doctype, `html.Node.quirks == "quirks"`). Class and id selectors match ASCII case-insensitively, and declarations parsed after this take the CSS Quirks "unitless length" and "hashless hex color" quirks (`width: 100` is `100px`, `color: ff0000` is `#ff0000`) on the properties that standard lists.

### `cssCascade.supportsCondition(condition)`

`supportsCondition(condition: string): boolean`: does an `@supports` condition (`"(display: grid) and (not (color: nope))"`, `"selector(a > b)"`) hold? `font-tech()`, `font-format()` and unknown functions are not supported.

### `cssCascade.knownProperty(name)`

`knownProperty(name: string): boolean`: is this a property a sheet may set (a longhand or shorthand of `PROPERTIES`, a legacy alias of one, or a custom property `--x`)? This is what `@supports (name: value)` asks first.

### `cssCascade.unaliased(name)`

`unaliased(name: string): string`: the name the cascade keeps for a legacy alias (CSS Compatibility's `-webkit-` aliases, the `grid-` gaps of CSS Grid 1). Other names come back as they are.

### `cssCascade.PROPERTIES`

`PROPERTIES: string[]`: the properties a style sheet may set, longhands and shorthands, sorted by name. Custom properties (`--x`) are allowed too and are not in the list.

### Classes

- `cssCascade.SelectorError`: the error of a bad or unsupported selector.
- `cssCascade.Selector`: one complex selector (`compounds`, `combinators`, `lead` for the relative selectors of `:has()`, `text`).
- `cssCascade.Compound`: the simple selectors between two combinators.
- `cssCascade.Simple`: one simple selector (`kind`, `name`, `value`, `op`, `flag`, `a`, `b`, `list`, `ofList`).
- `cssCascade.Decl`: one declaration (`name`, `value`, `important`).
- `cssCascade.StyleRule`: a style rule (`selectors`, `decls`, `layer`).
- `cssCascade.Sheet`: a parsed style sheet (`origin`, `rules`, `layers`, `errors`).
- `cssCascade.MediaEnv`: what media queries are tested against (`width`, `height` in CSS pixels, `dark`, `reducedMotion`, `dpr`).
- `cssCascade.StyleMap`: the result of `cascade` (`elements`, `styles`, `styleOf(node)`).
- `cssCascade.CustomProperties`: the custom properties of one element (`own`, `gone`, `up` for what it inherits): `get(name)` is the value or `null`.

`StyleMap.custom(i, name)` is the value of a custom property of `elements[i]`, inherited or its own, or `null`. `styles[i]` also holds them by
name, except in a document where that would take hundreds of megabytes.

### `cssCascade.selectAll(root, list)`

`selectAll(root: html.Node, list: Selector[]): html.Node[]`: `querySelectorAll` with a list that `parseSelectorList` has read. Much faster than
asking `matches` for each element, because what one element found out about its ancestors and siblings serves the others.

## Limits

- `MAX_VAR_VALUE`: the longest value `var()` may make (1 million characters). A longer one is invalid at computed-value time, as if the variable were missing.
- `MAX_VAR_TOTAL`: how much text the `var()`s of one cascade may make in all (the first 256 characters of each value are free).
- `MAX_RULE_NESTING`: how deep style rules may be nested (64); the rules below are dropped and `errors` says so.
- `MAX_IMPORTS`: how many `@import`s one sheet loads, with those of the sheets it imports (256, at most 8 deep). A sheet never imports itself, directly or through others.
