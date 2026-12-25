# internal.cssShorthand

> **In short.** CSS shorthand properties. `expand(name, values)` turns the value of a shorthand declaration (component values from
> `cssSyntax`) into its longhands: the ones the value does not mention are `initial`, `inherit` / `initial` / `unset` / `revert` /
> `revert-layer` go to every longhand, and a value that does not match the shorthand's grammar gives `null` (the whole declaration is
> dropped). `cssCascade.parseDeclarations` calls it, so the style map of the cascade holds longhands only. Also holds `valueText`.

**On this page**: [`expand`](#cssshorthandexpandname-values) · [`isShorthand`](#cssshorthandisshorthandname) ·
[`longhandsOf`](#cssshorthandlonghandsofname) · [`valueText`](#cssshorthandvaluetextvalues) · [classes](#classes)

```text
import * as css from internal.cssSyntax
import * as sh from internal.cssShorthand

const ls = sh.expand("margin", css.parseListOfComponentValues("1px 2px"))
// margin-top: 1px, margin-right: 2px, margin-bottom: 1px, margin-left: 2px
print(sh.expand("margin", css.parseListOfComponentValues("1px red")) == null)   // true: invalid, drop the declaration
```

### `cssShorthand.expand(name, values)`

`expand(name: string, values: css.CssNode[]): Longhand[] || null`: `name` is the lower-case property. The result has one `Longhand` per
entry of `longhandsOf(name)`, in that order. `null` for an invalid value, for an empty value and for a name that is not a shorthand.
Handled: `margin` `padding` `inset` (and the `-block` / `-inline` pairs), `border` `border-top|right|bottom|left` `border-width|style|color`
`border-radius` (with `/`), `outline`, `background` (comma lists, the color only in the last layer), `font` (system fonts `caption`,
`icon`, ... are refused), `flex` `flex-flow`, `gap`, `grid-area` `grid-row` `grid-column`, `place-items|content|self`, `overflow`,
`text-decoration`, `list-style`, `transition` and `animation` (comma lists: one value per item and longhand, a longhand no item sets is
`initial`), `columns`. A value with `var()` is pending substitution: every longhand gets the text of the whole value (no substitution).

### `cssShorthand.isShorthand(name)`

`isShorthand(name: string): boolean`: is `name` one of the shorthands above?

### `cssShorthand.longhandsOf(name)`

`longhandsOf(name: string): string[]`: the longhands of a shorthand, in serialization order (empty when `name` is not a shorthand). `border`
includes the five `border-image-*` longhands, `font` the `font-variant-*` longhands and the other font resets, `animation` includes
`animation-timeline`.

### `cssShorthand.valueText(values)`

`valueText(values: css.CssNode[]): string`: the CSS text of component values (white space runs become one space, comments are gone).
`cssCascade.valueText` is the same function.

### Constants

- `cssShorthand.SYSTEM_FONTS`: the words `font` takes for a font of the system (`caption`, `icon`, `menu`, ...).

### Classes

- `cssShorthand.Longhand`: a property name and a value text (`name`, `value`).
