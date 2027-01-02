# internal.cssSyntax

> **In short.** CSS Syntax Level 3 (https://www.w3.org/TR/css-syntax-3/) in pure Aevium: the
> preprocessing of the input, the tokenizer and the parser entry points of the standard, giving
> plain data (`CssNode` trees). `tokenize(text)` gives tokens; `parseStylesheet`,
> `parseDeclarationList`, `parseComponentValue` and the others parse; `parseAnPlusB` reads the An+B
> microsyntax; `toData` turns a node into plain lists, the format of the css-parsing-tests suite.
> Import it as `internal.cssSyntax`. It passes the css-parsing-tests suite .

```text
import * as css from internal.cssSyntax

const rules = css.parseStylesheet("a { color: red !important }")
print(rules[0].kind, rules[0].prelude.length)                // qualified rule
const decls = css.parseDeclarationList("color: red; margin: 0")
print(decls[0].value, decls[0].children.length)              // color 2 (white space counts)
print(css.parseAnPlusB("2n+1"))                              // [2, 1]
```

Where the suite follows an older draft than the current text, the parser follows the suite: a
rule's block is the list of component values of its `{}` block (not parsed further), a rule or
declaration that cannot be made is an `error` item (`"invalid"`, `"empty"`, `"extra-input"`) in the
result list, and the match tokens `~=` `|=` `^=` `$=` `*=` `||` are tokens.

### `CssNode`

A token, a component value, a rule or a declaration; `kind` tells which. Tokens: `"ident"`, `"function"`, `"at-keyword"`, `"hash"` (`flag` is `"id"` or `"unrestricted"`), `"string"`, `"bad-string"`, `"url"`, `"bad-url"`, `"delim"`, `"number"`, `"percentage"`, `"dimension"` (`repr`, `num`, `numType` `"integer"` or `"number"`, `unit`), `"unicode-range"` (`start`, `end`), `"whitespace"`, `"CDO"`, `"CDC"`, `"colon"`, `"semicolon"`, `"comma"`, the match tokens, the brackets and `"EOF"`; `value` holds the name, text or delimiter; `error` names a parse error of the token (`"eof-in-string"`, `"eof-in-url"`). Component values: the tokens and the blocks `"{}"`, `"[]"`, `"()"` and `"function"`, each with `children`. Rules and declarations: `"at-rule"` (`value` the name, `prelude`, `block` or null), `"qualified rule"` (`prelude`, `block`), `"declaration"` (`value` the name, `children` its value, `important`), `"error"` (`value` is `"invalid"`, `"empty"` or `"extra-input"`).

### `cssSyntax.preprocess(source)`

`preprocess(source: string): integer[]`: the input as code points after the preprocessing of the standard: `\r\n`, `\r` and `\f` become `\n`, NUL becomes U+FFFD.

### `cssSyntax.tokenize(source, unicodeRanges)`

`tokenize(source: string, unicodeRanges: boolean = false): CssNode[]`: the tokens of a text, the last one `EOF`. With `unicodeRanges` true, `U+0-7F` and friends are `unicode-range` tokens (the standard asks for that only when parsing the `unicode-range` descriptor).

### `cssSyntax.parseStylesheet(source)`

`parseStylesheet(source: string): CssNode[]`: a list of at-rules and qualified rules (`error` items for what is invalid).

### `SheetText`

`new SheetText(source: string)`: a style sheet that is read a piece at a time, for large sheets of which little is used. `rules(of?)`
gives the rules of the sheet, or those inside the block of its rule `of`, without what is in their blocks (`block` is empty);
`contents(of)` gives the declarations and rules in the block of a rule, and `values(of)` all that is in it, as component values.

### `cssSyntax.parseListOfRules(source)`

`parseListOfRules(source: string): CssNode[]`: like a stylesheet's rules, but `<!--` and `-->` are not ignored.

### `cssSyntax.parseRule(source)`

`parseRule(source: string): CssNode`: one rule, or an `error` item (`"empty"`, `"invalid"`, `"extra-input"`).

### `cssSyntax.parseDeclaration(source)`

`parseDeclaration(source: string): CssNode`: one declaration (the whole input is its value), or an `error` item.

### `cssSyntax.parseDeclarationList(source)`

`parseDeclarationList(source: string): CssNode[]`: a list of declarations and at-rules (`error` items for the rest).

### `cssSyntax.parseBlockContents(source)`

`parseBlockContents(source: string): CssNode[]`: the contents of a block: declarations, at-rules and qualified rules.

### `cssSyntax.parseComponentValue(source)`

`parseComponentValue(source: string): CssNode`: one component value, or an `error` item (`"empty"`, `"extra-input"`).

### `cssSyntax.parseListOfComponentValues(source, unicodeRanges)`

`parseListOfComponentValues(source: string, unicodeRanges: boolean = false): CssNode[]`: a list of component values (`unicodeRanges`: see `tokenize`).

### `cssSyntax.parseCommaSeparatedListOfComponentValues(source)`

`parseCommaSeparatedListOfComponentValues(source: string): CssNode[][]`: one list of component values per comma-separated part.

### `cssSyntax.parseAnPlusB(source)`

`parseAnPlusB(source: string): integer[] || null`: reads the An+B microsyntax (`2n+1`, `odd`, `-n+3`, `5`): `[a, b]`, or null when the text is not one.

### `cssSyntax.toData(n)`

`toData(n: CssNode): any`: the node as plain lists, in the format of css-parsing-tests: `["ident", "a"]`, `["number", "1", 1, "integer"]`, `" "` for white space, `["{}", ...]` for a block, `["declaration", name, values, important]`, `["error", "bad-url"]`.

### `cssSyntax.dataList(nodes)`

`dataList(nodes: CssNode[]): any[]`: a list of nodes as plain data; a token's own parse error (`eof-in-string`, `eof-in-url`) follows it as `["error", name]`.

## Limits

- `MAX_NESTING`: how deep blocks, brackets and functions may be nested in each other (256). What is deeper is read and dropped.
- Only the syntax layer: no selectors, no property values, no cascade. Rule blocks are lists of component values.
