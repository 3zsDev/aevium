# internal.htmlEntities

> **In short.** The named characters of HTML: what `&amp;`, `&eacute;` or `&check;` stand for. [internal.html](internal-html.md) and
> app pages read their text with it.

**On this page**: [`entity`](#htmlentitiesentityname) · [`isLegacyEntity`](#htmlentitiesislegacyentityname) ·
[`referredCode`](#htmlentitiesreferredcoden)

```aevium
import { entity, referredCode } from internal.htmlEntities

print(entity("check") ?? "none")    // ✓
print(referredCode(0x80))           // 8364, the euro sign
```

### `htmlEntities.entity(name)`

`entity(name: string): string || null`: the one or two characters of `&name;`, or null when HTML has no such name.

### `htmlEntities.isLegacyEntity(name)`

`isLegacyEntity(name: string): boolean`: whether the name is known without its `;` too, as `&amp` is.

### `htmlEntities.referredCode(n)`

`referredCode(n: integer): integer`: the character that `&#n;` stands for: U+FFFD for a number that is no character, and 0x80 to 0x9F as
the Windows characters browsers read there.
