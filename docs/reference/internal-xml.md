# internal.xml

> **In short.** Read XML documents: `parse(text)` gives the root `Element`, with its name,
> attributes, the elements inside it and its text. Enough for description and settings files
> (CMSIS-SVD register descriptions, project files). `escape` and `unescape` handle entities.
> Written in Aevium; works on every target.

**On this page**: [`parse`](#xmlparsetext) · [`Element`](#element) · [`escape` and `unescape`](#xmlescapes-and-xmlunescapes) ·
[`XmlError`](#xmlerror) · [what is not read](#what-is-not-read)

### `xml.parse(text)`

`parse(text: string): Element`: reads an XML document and gives its root element. The
`<?xml ...?>` line, comments and a `<!DOCTYPE ...>` are skipped; text around the root element
other than spaces is an error, and so is a second root element. A mistake throws an
[`XmlError`](#xmlerror) that names the line.

```aevium
import * as xml from internal.xml

const doc = xml.parse("<?xml version=\"1.0\"?>\n<device schemaVersion=\"1.3\">\n  <name>ARMCM3</name>\n  <!-- a comment -->\n  <peripheral><name>UART0</name><base>0x40004000</base></peripheral>\n  <peripheral><name>UART1</name></peripheral>\n</device>")
print(doc.name, doc.attr("schemaVersion"), doc.childText("name"))
for (const p of doc.all("peripheral")) {
    print(p.childText("name"), p.childText("base", "(none)"))
}
```

```text
device 1.3 ARMCM3
UART0 0x40004000
UART1 (none)
```

<a id="element"></a>

## `Element`

One element: `<name attribute="value">text <child/> more text</name>`.

| Field or method | Gives |
|---|---|
| `name` | the name as written, with a namespace prefix if any (`xs:schema`) |
| `attributes` | a `Map<string, string>` of the attributes, entities replaced |
| `children` | the elements directly inside, in order (`Element[]`) |
| `text` | all the text directly inside (not inside children), joined, entities replaced, CDATA included, spaces kept |
| `line` | the line where the element starts |
| `child(name)` | the first element directly inside with that name, or `null` |
| `all(name)` | every element directly inside with that name |
| `childText(name, fallback = "")` | the text of the first element inside with that name, trimmed; `fallback` if there is none |
| `attr(name, fallback = "")` | an attribute's value, or `fallback` |

```aevium
import * as xml from internal.xml

const e = xml.parse("<a k='1 &amp; 2'>x &lt; y<b/><b n=\"2\">t<![CDATA[<raw>]]></b>&#65;</a>")
print(e.attr("k"), e.text, e.children.length, e.all("b")[1].text, e.child("c") == null, e.line)
```

```text
1 & 2 x < yA 2 t<raw> true 1
```

### `xml.escape(s)` and `xml.unescape(s)`

`escape(s: string): string` writes `&`, `<`, `>` and `"` as entities, for text and attribute
values. `unescape(s: string): string` replaces the five named entities (`&lt;`, `&gt;`,
`&amp;`, `&quot;`, `&apos;`) and numbered ones (`&#65;`, `&#x41;`).

```aevium
import * as xml from internal.xml

print(xml.escape("a < b & \"c\""), xml.unescape("&lt;&#x41;&#66;&gt;"))
```

```text
a &lt; b &amp; &quot;c&quot; <AB>
```

<a id="xmlerror"></a>

## `XmlError`

The error `parse` throws: `message` starts with `line N:`, and `line` is the line.

```aevium
import * as xml from internal.xml

try {
    xml.parse("<a>\n  <b>\n</a>")
} catch (e) {
    print(e.message)
}
```

```text
line 3: `</a>` closes `<b>` (line 2)
```

## What is not read

A DTD is skipped, not used: no entities of its own, no default attributes, no checking against
it. Namespaces are not resolved (the prefix stays part of the name). The text is read as it is
given (no encodings other than the string's own). There is no writer: build XML text with
`escape` and templates.
