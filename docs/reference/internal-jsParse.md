# internal.jsParse

> **In short.** A JavaScript (ECMAScript 2023, plus the newer syntax listed below) lexer and parser in pure Aevium, the first part of the
> browser's script engine. `parseScript(text)` and `parseModule(text)` give a `Node` tree shaped like
> [ESTree](https://github.com/estree/estree) (the tree format of acorn, esprima and most JavaScript
> tools); `toJson(node)` writes it as ESTree JSON. A syntax error is thrown as a `JsSyntaxError` with
> its position.

```aevium
import * as js from internal.jsParse

const program = js.parseScript("let x = a + b * 2")
const decl: js.Node = program.body[0]
print(decl.type, decl.kind)
const init = decl.declarations[0].init!
print(init.type, init.operator, init.right!.operator)
print(js.toJson(js.parseScript("f(1)").body[0], false))

try {
    js.parseScript("a = (;")
} catch (e: js.JsSyntaxError) {
    print(e.message, e.line, e.column)
}
```

```text
VariableDeclaration let
BinaryExpression + *
{"type":"ExpressionStatement","expression":{"type":"CallExpression","callee":{"type":"Identifier","name":"f"},"arguments":[{"type":"Literal","value":1,"raw":"1"}],"optional":false}}
Unexpected token (1:5) 1 5
```

## Functions

### `jsParse.parseScript(source)`

A `Program` node with `sourceType` `"script"`: sloppy mode unless the text starts with `"use strict"`.

### `jsParse.parseModule(source)`

A `Program` node with `sourceType` `"module"`: strict mode, `import` / `export`, top-level `await`.

### `jsParse.parseEval(source, strict, newTarget, superProp, superCall)`

A script as `eval` reads it. The four booleans say what the code around the `eval` allows: whether it is
strict, and whether `new.target`, `super.x` and `super()` may be used.

### `jsParse.toJson(node, positions?)`

The ESTree JSON of a node, with only the fields its type has; `start` and `end` unless `positions` is false.

### `jsParse.fieldsOf(type)`

The ESTree field names of a node type, in ESTree order.

### `jsParse.fieldValue(node, name)`

The value of a field by its ESTree name (`"await"` and `"static"` included).

### `jsParse.tokenize(source)`

Every [`Token`](#tokens) of a text. A `/` is always a punctuator here: only the parser knows where a regular
expression starts.

### `jsParse.codePoints(text)`

The code points of a text: what `start` and `end` count.

## `Node`

One class for every node type. `type` names the ESTree type; only the fields of that type mean
something, the others keep their empty values (`null`, `""`, `false`, `[]`).

- **Positions.** `start` and `end` are code-point offsets in the source (end exclusive; ESTree tools
  count UTF-16 units, which differ only for characters above U+FFFF). `line` (from 1) and `column`
  (from 0, in code points) are where the node starts.
- **Renamed fields.** `await` and `static` are Aevium keywords, so `ForOfStatement.await` is `await_`
  and `MethodDefinition.static` / `PropertyDefinition.static` are `static_`. `toJson` and
  `fieldValue` use the ESTree names.
- **Fields of type `any`** (ESTree uses one name for different kinds of values):
  - `value`: a `Literal`'s value (`string`, `number`, `boolean`, or `null` for `null`, a regular
    expression and a BigInt); a `Node` for `Property`, `MethodDefinition` and `PropertyDefinition`
    (`null` for a field without initializer); a `TemplateValue` (`raw`, `cooked`, `cooked` is `null`
    for a bad escape in a tagged template) for `TemplateElement`.
  - `body`: `Node[]` for `Program`, `BlockStatement`, `ClassBody` and `StaticBlock`; a `Node`
    for functions, loops, `LabeledStatement`, `WithStatement` and `CatchClause`.
  - `consequent`: `Node[]` in `SwitchCase`, a `Node` in `IfStatement` and `ConditionalExpression`.
  - `expression`: the `Node` of an `ExpressionStatement` and a `ChainExpression`; a `boolean` in
    functions (`true` for an arrow function with an expression body).
- **Literals.** `raw` is the source text. A regular expression has `regex` (`RegexInfo`: `pattern`,
  `flags`); a BigInt has `bigint` (its decimal digits, as ESTree says). Numbers are `number`s.
  A string with an escaped lone surrogate (`"\uD800"`) gets U+FFFD in `value`, since an Aevium
  string cannot hold one; `raw` keeps the escape.
- **Newer syntax** adds `attributes`, `options`, `phase` and `decorators` (see below).
- **Directives.** An `ExpressionStatement` of the directive prologue has `directive` (the raw text
  between the quotes).
- **`parenthesized`** (not ESTree) is `true` for an expression written in parentheses (Babel's
  `extra.parenthesized`); `ParenthesizedExpression` nodes are not made.
- Optional chains are wrapped in a `ChainExpression`, as ESTree says (`a?.b.c` is one chain whose
  inner `MemberExpression` for `a?.b` has `optional`).

## `JsSyntaxError`

Extends `Error`; `message` ends with `(line:column)`, and `pos`, `line`, `column` give the place.
The first error stops the parse.

## Tokens

A `Token` has a `type`, a `value` (the name, the punctuator, the text of a string, ...), `start`, `end`,
`line`, `column` and `nlBefore` (a line break comes before it); a number also has `num`. The types are
`T_EOF`, `T_NAME`, `T_PRIVATE` (`#x`), `T_NUM`, `T_BIGINT`, `T_STRING`, `T_TEMPLATE`, `T_REGEX` and
`T_PUNCT`.

`Lexer`, `Parser` and `RegexValidator` are the classes behind the functions above. A program that only
wants a tree does not need them.

## What it checks

All tokens (numeric literals with separators, legacy octal, BigInt; strings and template literals
with every escape; regular expression versus division; Unicode escapes in identifiers; HTML-like
comments in scripts; a hashbang line), automatic semicolon insertion and its restricted productions,
operator precedence (`**` with a unary operand, `??` mixed with `||` / `&&`), destructuring,
spread and rest, arrow functions, classes (fields, `#private` names declared in an enclosing class,
static blocks, accessors, one constructor), `async` / `await`, generators, `for`-`in` / `of` /
`await`, labels, optional chaining, modules (all `import` / `export` forms, duplicate exports) and
the early errors of strict mode: duplicate parameters, `with`, octal literals and escapes,
`delete` of a name, `eval` / `arguments` as targets, reserved words. Declarations are checked
with scopes (`let a; var a`, parameters against `let` in the body, catch parameters, Annex B
function declarations in blocks), as are labels and `export {x}` of undeclared names. Regular
expression patterns are checked against the ES2023 grammar (Annex B without `u` / `v`; named groups,
property names, `v`-flag class sets). Identifier characters follow Unicode ID_Start / ID_Continue
(tables generated by `tools/genUnicodeId.av` from the Unicode Character Database 18.0.0).

## Syntax after ECMAScript 2023

The parser also reads these newer forms (ES2024 to ES2026 and Stage 3). Where acorn supports one,
the nodes have acorn's shape:

- **Import attributes**: `import x from "m" with { type: "json" }`, the same after `export ... from`, and
  `import("m", { with: { type: "json" } })`. Declarations get `attributes` (a list of `ImportAttribute` with
  `key` and `value`); `ImportExpression` gets `options` (or `null`). Duplicate keys and values that are not
  strings are errors.
- **Import phases**: `import defer * as ns from "m"`, `import source x from "m"`, `import.defer("m")` and
  `import.source("m")` set `phase` to `"defer"` or `"source"`. `toJson` leaves `phase` out when there is none.
- **Explicit resource management**: `using x = f()` and `await using x = f()` are `VariableDeclaration`s with
  `kind` `"using"` or `"await using"`, also in `for` heads (`for (using x of xs)`). These are errors: binding
  patterns, a missing initializer, `using` at the top level of a script, directly in a `case` clause, in a
  single-statement context or in a `for`-`in` head, and `await using` where `await` is not allowed.
- **Decorators** (Stage 3): `@dec`, `@a.b`, `@a.b(args)` and `@(expression)`. They go before a class (before or
  after `export`, not both) and before methods, fields and accessors. Classes and class elements get
  `decorators`, a list of `Decorator` nodes with `expression`; `toJson` leaves it out when empty.
  `accessor x = 1` is an `AccessorProperty` (`key`, `value`, `computed`, `static`, `decorators`). A decorator
  on a static block, or on anything but a class, is an error.
- **Regular expressions**: a group name may repeat in different alternatives (`/(?<y>[0-9]+)-x|(?<y>x)/`).
  Modifiers `(?i:...)`, `(?-s:...)` and `(?im-s:...)` are read; a flag may appear only once, and not as both
  added and removed.

## What it does not do yet

- The old `assert { type: "json" }` form of import attributes is not read (`with` replaced it).
- `import defer` and `import source` are read only in the forms above: `defer` with a namespace import,
  `source` with one default binding, as the proposals say.
