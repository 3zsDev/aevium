# internal.cssGrammar

> **In short.** What each CSS property takes. The module holds a table of about 640 properties, each with its syntax as the CSS
> specifications write it, its initial value and whether children inherit it, and checks a value against it. The compiler uses it for the
> warnings about `.avs` files, and app pages use it to drop declarations a browser would drop.

**On this page**: [`accepts`](#cssgrammaracceptsname-value) · [`isOf`](#cssgrammarisoftype-value) ·
[`isProperty`](#cssgrammarispropertyname) · [`isPassed`](#cssgrammarispassedname) · [`initialOf`](#cssgrammarinitialofname) ·
[`plainName`](#cssgrammarplainnamename) · [`isSyntax`](#cssgrammarissyntaxsaid) · [`fontSources`](#cssgrammarfontsourcessrc) · [`propertyNames`](#cssgrammarpropertynames) · [tables](#tables)

```text
import * as grammar from internal.cssGrammar

print(grammar.accepts("margin", "1px 2em auto"))   // true
print(grammar.accepts("margin", "1px red"))        // false
print(grammar.isOf("<color>", "oklch(0.7 0.1 200)"))   // true
print(grammar.initialOf("overflow-wrap"))          // normal
```

### `cssGrammar.accepts(name, value)`

`accepts(name: string, value: string): boolean`: whether the property takes `value`. A value with `var()`, `env()`, `attr()` or `if()` is
only known once it is filled in, so the answer is `true`. Custom properties (`--name`) take anything; an unknown property takes nothing.

### `cssGrammar.isOf(type, value)`

`isOf(type: string, value: string): boolean`: whether `value` is of a CSS type, such as `<color>` or `<length-percentage>`, or of any syntax
written the way CSS writes it: `isOf("auto | <length>", "3px")`.

### `cssGrammar.isProperty(name)`

`isProperty(name: string): boolean`: whether CSS has the property (custom properties too).

### `cssGrammar.isPassed(name)`

`isPassed(name: string): boolean`: whether children take the property's value from their parent.

### `cssGrammar.initialOf(name)`

`initialOf(name: string): string`: the value of a property nothing sets; empty for an unknown one.

### `cssGrammar.plainName(name)`

`plainName(name: string): string`: the name a property has now. `-webkit-transform` gives `transform`, `word-wrap` gives `overflow-wrap`; a
name only one browser has stays.

### `cssGrammar.propertyNames()`

`propertyNames(): string[]`: every property of the table.

### `cssGrammar.isSyntax(said)`

`isSyntax(said: string): boolean`: whether `said` is a syntax as `@property` takes it: `*`, or types and words with `|` between them.

### `cssGrammar.fontSources(src)`

`fontSources(src: string): FontSource[]`: the entries of an `@font-face` `src` that can be used, in order. A `FontSource` holds the name in
`local()` or the address of a file. `FACE_DESCRIPTORS` lists the other descriptors of `@font-face` that count.

### Tables

`cssGrammar.PROPERTIES` and `cssGrammar.TYPES` are the tables as text, one row per line with tabs between the columns. A row of `PROPERTIES`
has the name, `y` or `n` for whether children inherit it, the initial value and the syntax; a row of `TYPES` has the name of a type and its
syntax.
