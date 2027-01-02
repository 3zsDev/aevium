# internal.json

> **In short.** `json.stringify(value)` turns a value into JSON text; `json.parse(text)` reads
> JSON text. Parsed into a typed variable (`const p: Person = json.parse(text)`), the JSON is
> checked against the type and built as it. Without a type, the result is an `any`: objects
> become `Map<string, any>` (keys in the order of the text, also keys like `"2"`), arrays
> become arrays.

**On this page**: [`stringify`](#jsonstringifyvalue-indent) · [`parse`](#jsonparsetext) ·
[parsing into a type](#parsing-into-a-type) · [parsing without a type](#parsing-without-a-type) ·
[what is missing](#what-internaljson-cannot-do-yet)

JSON ("JavaScript Object Notation") is the most common text format for exchanging data:
`{"name": "Ada", "tags": ["math"], "age": 36}`.

### `json.stringify(value, indent?)`

`stringify(value: any, indent?: integer): string`: the value as JSON text, on one line; with
`indent`, spread over lines with that many spaces per level.

| Aevium value | JSON |
|---|---|
| `integer`, `number` | a number; a whole `number` loses its `.0` (`1.0` becomes `1`) |
| `string` | a string in quotes, with `"`, `\` and control characters escaped |
| `boolean`, `null` | `true` / `false`, `null` |
| array, `Set` | an array |
| `class` object | an object with the fields, in declaration order |
| `Map` | an object (keys become strings) |
| tuple | an object with the keys `_0`, `_1`, ... |
| enum value | a case without data is its name (`"Red"`); a case with data is an object with `type` and its fields (`{"type": "Circle", "radius": 2}`) (language 0.6) |

```aevium
import * as json from internal.json

class Point { declare { x: number, y: number } }
class Person { declare { name: string, age: integer, tags: string[], home: Point || null } }

const p = Person { name: "Ada", age: 36, tags: ["math"], home: Point { x: 1.0, y: 2.5 } }
print(json.stringify(p))
print(json.stringify(p, 2))
const m: Map<string, integer> = new Map()
m.set("a", 1)
print(json.stringify([1, 2]), json.stringify("a\"b\n"), json.stringify(m), json.stringify(new Set([1, 2])))
```

```text
{"name":"Ada","age":36,"tags":["math"],"home":{"x":1,"y":2.5}}
{
  "name": "Ada",
  "age": 36,
  "tags": [
    "math"
  ],
  "home": {
    "x": 1,
    "y": 2.5
  }
}
[1,2] "a\"b\n" {"a":1} [1,2]
```

### `json.parse(text)`

`parse(text: string): any`: reads JSON text. Text that is not valid JSON stops the program with
`invalid JSON (line 1, column 2)` (where the problem is). What you get depends on where the result
goes.

## Parsing into a type

When the result goes into a place with a type (a typed variable, a parameter, a `return`), the
JSON is checked against that type and built as it: `class` objects (fields by name),
arrays, `T || null`, `integer`, `number`, `string`, `boolean`, `Map<string, T>`, `any`.

- Every field of the type must be in the JSON, except a field with a default value (it gets the
  default, as in a field literal) and a field of type `T || null` (it is `null`). Extra fields in
  the JSON are ignored.
- The type can also be written at the call: `json.parse<Point[]>(text)` (for a place without a
  type, or to say it where the text is read).
- A value of the wrong kind stops the program with a message naming the place:
  `JSON does not match: expected integer at $.age, found string` (`$` is the whole document).
- An `integer` field does not accept a number with a fraction.
- An enum (language 0.6) is read from the case's name (`"Red"`) or from an object whose `type`
  names the case, with its fields (`{"type": "Circle", "radius": 2}`); a field of type `T || null`
  may be left out. An unknown case stops the program (`` `Shape` has no case "Blue" (at $) ``),
  as does an object without `type`.
- Types that cannot be read from JSON (sized numbers, generic enums, tuples, sets) are a compile
  error (E0372).

```aevium
import * as json from internal.json

enum Shape {
    Circle(radius: number)
    Empty
}
const text = json.stringify([Shape.Circle(2.0), Shape.Empty])
print(text)
print(json.parse<Shape[]>(text))
```

```text
[{"type":"Circle","radius":2},"Empty"]
[Shape.Circle(radius: 2.0), Shape.Empty]
```

```aevium
import * as json from internal.json

class Person { declare { name: string, age: integer, tags: string[] } }

const q: Person = json.parse("{\"name\": \"Bo\", \"age\": 5, \"tags\": [\"x\"], \"extra\": 1}")
print(q, q.age + 1)
const nums: integer[] = json.parse("[1, 2, 3]")
print(nums.sum())

for (const text of ["{\"name\": \"Bo\", \"age\": \"5\", \"tags\": []}", "{\"name\": \"Bo\", \"tags\": []}", "{bad"]) {
    try {
        const r: Person = json.parse(text)
        print(r)
    } catch (e) {
        print(e.message)
    }
}
```

```text
Person { name: "Bo", age: 5, tags: ["x"] } 6
6
JSON does not match: expected integer at $.age, found string
JSON does not match: missing field $.age
invalid JSON (line 1, column 2)
```

## Parsing without a type

Without a type, `parse` gives an `any` ([types](types.md#any-a-value-of-any-type)): JSON objects become
`Map<string, any>` (use `get` and `has`), arrays become `any[]`, and numbers, strings, booleans
and `null` stay as they are (a whole number, even written `2.0`, is an `integer`; `-0` is the
`number` -0.0, and `1e400`, which no `number` reaches, is infinity).

```aevium
import * as json from internal.json

const data = json.parse("{\"name\": \"Aevium\", \"list\": [1, \"two\", null], \"obj\": {\"k\": true}}")
print(data)
const name: string = data.get("name")
print(name.toUpperCase(), data.has("x"), data.get("x"), data.get("list").length, data.get("obj").get("k"))
print(json.parse("42") + 1, json.parse("\"s\""))
```

```text
Map { "name" => "Aevium", "list" => [1, "two", null], "obj" => Map { "k" => true } }
AEVIUM false null 3 true
43 s
```

## What internal.json cannot do yet

Aevium has no ... yet: generic enums, tuples and sets in typed parsing;
renaming fields (a JSON key that is not a valid name, like `"first-name"`, can only be read
through a `Map`); streaming large files; keeping `1.0` as `1.0` in the output.

A value read with `json.parse` without a type (an `any`) can be written back with
`json.stringify` on every target: `json.stringify(json.parse("{\"a\": 1}"))` is `{"a":1}`.

See also: [maps](maps.md), [types: any](types.md#any-a-value-of-any-type), [internal.fs](internal-fs.md).
