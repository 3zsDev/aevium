# Coming from TypeScript

Aevium reads like TypeScript, but a number of forms are spelled differently, and a few behave
differently. This page lists them in one table. Every row was run with the compiler; the
[language reference](../LANGUAGE.md) has the full rules, and
[what's new in 0.7](whats-new-0.7.md) and [what's new in 0.8](whats-new-0.8.md) list the
spellings that were removed from earlier versions.

The everyday names of strings, arrays, `Map` and `Set` are TypeScript's own: `length` and `size`
(properties, read without `()` and not assignable), `includes`, `indexOf`, `slice`, `forEach`,
`some`, `every`, `map`, `filter`, `reduce`, `find`, `toUpperCase`, `toLowerCase`, `startsWith`,
`trim`. The rows below are the places where a name looks like TypeScript's but is not the same,
or does not exist.

## Spelled differently

| TypeScript | Aevium | Note |
|---|---|---|
| `s.replace(a, b)` (the first match only) | `s.replaceAll(a, b)` | there is no first-only replace: `replace` is error E0138, which says to write `replaceAll` |
| `s.charCodeAt(i)` | `s.codePointAt(i)` | the code point, not a UTF-16 unit; `charCodeAt` is error E0310 |
| `s.substring(a, b)` | `s.slice(a, b)` | `substring` does not exist (E0310); `slice` takes negative positions |
| `xs.splice(i, n)` | `xs.insert(i, v)`, `xs.remove(i)` | `splice` does not exist (E0310) |
| `xs.length = 0` | `xs.clear()` | `length` cannot be assigned (E0321); `xs.length()` is E0317 |
| `x instanceof Dog` | `x is Dog` | also asks about unions and `null`: `v is string`, `v == null` |
| `new Promise(...)`, `Promise<T>` | `spawn { ... }` and `task.wait()` | a task runs while the program goes on; see [concurrency](../reference/concurrency.md). `await` exists for promises from npm and Node libraries ([functions](../reference/functions.md#await)); `async` may be written and changes nothing |
| `undefined` | `null` | there is no `undefined` (E0201); a missing `Map` key gives `null` |
| `string \| null` | `string \|\| null` | `\|` in a type is error E0131; `\|\|` joins types |
| `number` (for everything) | `integer` for whole numbers, `number` for fractions | `7 / 2` is `3` for whole numbers (see below) |
| `parseInt("42")`, `Number("2.5")`, `String(7)` | `integer("42")`, `number("2.5")`, `string(7)` | the type's name converts; the TypeScript names do not exist (E0201) |
| `console.log(x)` | `print(x)` | `print` takes several values and puts a space between them |
| `class P { x: number = 0 }` | `class P { declare { x: number = 0.0 } }` | fields go in `declare { }`; a field outside it is error E0131 |
| `new P(1, 2)` (needs a constructor) | `P { x: 1, y: 2 }` | an object can be built from its fields; `new P(...)` needs a `constructor` |
| `{ a: 1 }` (an object with no class) | `Point { x: 1 }`, or `Map<string, integer>` | a literal without a type name is allowed only where the type is known (E0960) |
| `JSON.parse(text)` | `json.parse(text)` | after `import * as json from internal.json` |

## Same spelling, different result

| TypeScript | Aevium | Note |
|---|---|---|
| `"😀".length` is `2` | `1` | `length` counts characters (code points), not UTF-16 units; `slice`, `indexOf` and `s[i]` count the same way |
| `7 / 2` is `3.5` | `7 / 2` is `3`; `7.0 / 2.0` is `3.5` | whole numbers divide as whole numbers, toward zero (`-7 / 2` is `-3`) |
| `[1, 2] == [1, 2]` is `false` (identity) | `true` | `==` compares the items of arrays, and the entries of maps and sets |
| `xs[9]` is `undefined` | stops: `index out of bounds` | `xs.at(9)`, `pop()` and `min()` / `max()` of an empty array stop too ([arrays](../reference/arrays.md#where-javascript-gives-undefined-aevium-stops)) |
| `[10, 9, 1].sort()` is `[1, 10, 9]` (as text) | `[1, 9, 10]` | `sort()` orders numbers as numbers and changes the array in place |
| `9223372036854775807 + 1` is rounded | wraps to `-9223372036854775808` | an `integer` is 64 bits and wraps; see [numbers](../reference/numbers.md#coming-from-typescript-where-results-differ) |
| `1 << 8` for a byte is `256` | `u8(1) << 8` is `1` | a shift count wraps at the width of the type |

Here is every Aevium form above in one program:

```aevium
import * as json from internal.json

class Animal {
    declare {
        name: string
    }
}
class Dog extends Animal {
    declare {
        age: integer = 3
    }
}

function kind(a: Animal): string {
    return if (a is Dog) { "dog" } else { "animal" }
}

const xs = [10, 9, 1]
print(xs.length, "hello".length, xs.includes(9), "hello".includes("ell"))
xs.forEach(x => print(x))
xs.sort()
print(xs, [1, 2] == [1, 2])
print("hello".toUpperCase(), "HELLO".toLowerCase())
print("😀".length, "a-b-c".replaceAll("-", "+"), "A".codePointAt(0), "hello".slice(1, 3))
const ys = [1, 2, 3]
ys.insert(1, 9)
const removed = ys.remove(0)
print(ys, removed, ys.some(y => y > 2), ys.every(y => y > 2))
ys.clear()
print(ys.length)
const m = new Map<string, integer>()
m.set("a", 1)
print(m.size, m.get("a"), m.get("zz"))
print(kind(Dog { name: "rex" }), kind(Animal { name: "tom" }))
print(Dog { name: "rex" }.age)
print(integer("42"), number("2.5"), string(7), 7 / 2)
const task = spawn { 6 * 7 }
print(task.wait())
print(json.parse("[1, 2]"))
```

```text
3 5 true true
10
9
1
[1, 9, 10] true
HELLO hello
1 a+b+c 65 el
[9, 2, 3] 1 true false
0
1 1 null
dog animal
3
42 2.5 7 3
42
[1, 2]
```
