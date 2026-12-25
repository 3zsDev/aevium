# internal.ttf

> **In short.** TrueType and OpenType fonts read and drawn by Aevium itself (no FreeType, no C).
> `load(bytes)` reads a `.ttf`, `.otf` (CFF or CFF2 outlines), `.ttc`, `.woff` or `.woff2` file and gives a `Font`; a glyph's
> outline becomes an 8-bit anti-aliased coverage bitmap at any size and subpixel position, and
> `layout` places a line of text (ligatures and kerning through basic OpenType GSUB and GPOS;
> `layoutBidi` for mixed left-to-right and right-to-left text). Variable fonts are drawn at any axis values
> (`setVariation`); colour glyphs (emoji: `COLR`/`CPAL` versions 0 and 1, `sbix`, `CBDT`/`CBLC`) become colour pictures
> (`rasterizeColor`). Import it as `internal.ttf`.

```text
import * as ttf from internal.ttf

const font = ttf.load(fs.readBytes("DejaVuSans.ttf"))
const line = font.layout("Office", 16.0)               // `ffi` may be one glyph: a ligature
for (let i = 0; i < line.glyphs.length; i += 1) {
    const bmp = font.rasterize(line.glyphs[i], 16.0)   // coverage bytes, row by row from the top
    print(line.xs[i], bmp.width, bmp.height)
}
```

(The examples on this page need a font file.)

### `ttf.count(data)`

`count(data: u8[]): integer`: how many fonts `data` holds: the count of a collection (`.ttc`, or a WOFF2 collection), 1 for a single font.

### `ttf.load(data, index)`

`load(data: u8[], index: integer = 0): Font`: reads the font `index` (0 for a single font; a collection's fonts count from 0) from the bytes of a `.ttf`, `.otf` (CFF or CFF2 outlines), `.ttc`, `.woff` or `.woff2` file (WOFF files are unpacked first, by `unpackWoff`). A font with only bitmap strikes (`EBLC`/`EBDT`, no outlines) loads too. A file that is not such a font, or is damaged, gives an `Error` whose message starts with `ttf.` and says why.

### `Outline`

A glyph's outline in font units (y up): the arrays `xs`, `ys` and `on` (true: the point lies on the curve, false: a control point), `ends` (contour `k` ends at point `ends[k]`), `cubic` (true for CFF glyphs) and `parts` (how many glyphs were put together for it). TrueType glyphs: one control point between two on-curve points is a quadratic Bezier curve (two in a row have an implied on-curve point halfway). CFF glyphs: each pair of control points followed by an on-curve point is a cubic Bezier curve.

### `Bitmap`

A glyph drawn at a size: `width` x `height` coverage bytes in `coverage` (0 nothing, 255 fully inside), row by row from the top. Its top left pixel is `left` pixels right of the pen and `top` pixels below the baseline (`top` is negative for glyphs above the baseline).

### `ColorBitmap`

A colour glyph drawn at a size (`rasterizeColor`): `width` x `height` pixels in `pixels`, 4 bytes each (red, green, blue, alpha; the colours premultiplied by alpha), row by row from the top. It is placed as a `Bitmap` is: its top left pixel `left` pixels right of the pen and `top` pixels below the baseline.

### `Line`

A line of text placed by `layout`: glyph `glyphs[i]` has its pen at `xs[i]` pixels from the start and `ys[i]` pixels from the baseline (y down; 0 except for marks and GPOS placements); `width` is where the pen ends. `clusters[i]` is the index (in code points) of the first character of the text that glyph `i` stands for: a ligature has the cluster of its first character.

### `Font`

One font of a file; `load` makes it, it keeps the file's bytes and reads glyphs on demand. Fields: `unitsPerEm`, `numGlyphs`, `ascent`, `descent`, `lineGap` (font units, from `hhea`), the box `xMin`, `yMin`, `xMax`, `yMax`, `family`, `style`, `weight`, `italic`, `cff`, `cff2`, `axes` (a variable font's `Axis` list, from `fvar`; empty for other fonts), `values` (each axis's value in its own units), `coords` (the normalized variation coordinates, one per axis, -1 to 1 in steps of 1/16384, as `setVariation` makes them; empty at the default instance), the vertical metrics `vAscent`, `vDescent`, `vLineGap` (from `vhea`; 0 without) and `hasVertical` (the font has `vhea` and `vmtx`), `useBitmaps` (true: `rasterize` draws from a bitmap strike when asked for exactly a strike's size and the strike has the glyph, as FreeType does; set false to always draw outlines) and `hasOutlines` (false for a font with only bitmap strikes), `hasColorGlyphs` (the font has colour glyphs: `COLR`, `sbix` or `CBDT`) and `palette` (the `CPAL` palette that COLR glyphs are painted with, 0 by default; one the font lacks counts as 0), `hinted` (the font has instructions for its glyphs, which are not run) and `wholeSizes` (it asks for sizes of whole pixels). Methods:

| Method | |
| --- | --- |
| `f.glyphIndex(cp)` | the glyph that shows the code point `cp`; 0 (the missing glyph) when the font has none. The character map is chosen as HarfBuzz chooses it: Windows full Unicode (3, 10), Unicode (0, 6), (0, 4), Windows BMP (3, 1), Unicode (0, 3) ... (0, 0), then a symbol font's (3, 0) (its U+F020..U+F0FF characters are found at U+0020..U+00FF too) and last Mac Roman (1, 0) (code points turned into Mac Roman bytes; HarfBuzz looks the code point up unchanged first, this reader does not); formats 0, 2, 4, 6, 10, 12 and 13 are read |
| `f.glyphIndexIn(platform, encoding, code)` | the glyph that the map for `platform` and `encoding` gives `code` (a code of that encoding, such as a Shift JIS code in a format 2 map of (3, 2)); 0 when it has none, -1 when the font has no such map |
| `f.variantGlyph(cp, vs)` | the glyph of `cp` followed by the variation selector `vs` from the format 14 map: the variant's glyph, `glyphIndex(cp)` where the sequence is the default; -1 when the font does not list it. `layout` uses it: a selector after a character picks the variant and has no glyph of its own (a selector the font does not list is dropped; the Mongolian ones are kept for the font's lookups) |
| `f.cmapRanges()` | the code points the character map lists, as pairs `[first, last, ...]` (coarse: a listed one can still give glyph 0; a Mac Roman map's bytes as the characters they stand for); for finding which font may have a character |
| `f.advance(g)`, `f.leftBearing(g)` | how far the pen moves after glyph `g`, and its left side bearing, in font units (a variable font's at its coordinates: from `HVAR`, else from the `gvar` phantom points and the varied outline; rounded as HarfBuzz rounds them) |
| `f.setVariation(tag, value)` | sets the variation axis `tag` (`"wght"`, `"wdth"`, `"slnt"`, `"ital"`, `"opsz"` or the font's own) to `value` in the axis's units, kept within its range; normalized through `avar`. Outlines (`gvar`, CFF2 `blend`), advances, `ascent`/`descent`/`lineGap` and the typographic and vertical ones (`MVAR`), and shaping (`FeatureVariations` with `rvrn`, kerning and anchors varied through GDEF's store) follow; `weight` follows `wght` and `italic` follows `ital`. A tag the font has no axis for is ignored |
| `f.instances()` | the named instances of a variable font (`Instance`s, from `fvar`) |
| `f.setInstance(i)` | sets every axis to named instance `i` |
| `f.verticalAdvance(g)`, `f.topBearing(g)` | the same for vertical text, from `vmtx`; without it, as FreeType makes them up: the advance is the typographic ascender minus descender, the glyph centred in it |
| `f.strikes()` | the sizes (pixels per em) of the font's bitmap strikes, `[]` without |
| `f.bitmapGlyph(g, ppem)` | glyph `g` from the strike of `ppem` pixels per em as a `Bitmap` (1, 2, 4 and 8 bits a pixel become 0 to 255; composite bitmaps put together); `null` when that strike lacks it or there is no such strike |
| `f.kerning(left, right)` | the `kern` table's pair adjustment in font units (0 without a pair; not GPOS) |
| `f.outline(g)` | the glyph's `Outline`, composite glyphs put together from their parts (empty for a font with only bitmaps) |
| `f.rasterize(g, size, shiftX = 0.0)` | the glyph drawn `size` pixels per em, its pen moved right by `shiftX` pixels (0 to 1): a `Bitmap`; an empty glyph (the space) gives 0 x 0. At a strike's exact size the strike's bitmap is used (see `useBitmaps`); a font with only strikes scales the nearest strike. A colour glyph without an outline (and any colour bitmap at a colour strike's exact size) gives its colour picture's coverage, its alpha less its brightness as FreeType makes it |
| `f.rasterizeColor(g, size, shiftX = 0.0, foreground = 0x000000FF)` | the glyph's colour picture: a `ColorBitmap`, or `null` when the glyph has none (draw it with `rasterize`). From `COLR` version 1 (paints: solid colours, linear, radial and sweep gradients with their extend modes, transforms, nested glyphs, the 28 composite modes, varied paints of a variable font; a clip box limits the picture), else `COLR` version 0 (coloured layers), else a picture of `sbix` or `CBDT` (PNG; the strike nearest the size at or above it, scaled). Palette entry 0xFFFF and entries beyond the palette take `foreground` (0xRRGGBBAA, the text colour). Gradients mix premultiplied sRGB colours, as browsers do |
| `f.hasColor(g)` | whether glyph `g` has a colour picture (a COLR base glyph, or a picture in an `sbix` or `CBDT` strike) |
| `f.paletteCount()` | how many `CPAL` palettes the font has (0 without COLR) |
| `f.layout(text, size, features, rtl = false)` | places `text` in one line, left to right: one glyph per code point, then the GSUB lookups of `features` (default `ccmp`, `liga`, `clig`, `calt`, `kern`, `mark`, `mkmk`), then the GPOS lookups (pair kerning, or the old `kern` table without a GPOS `kern`; marks; cursive attachment, always on unless `curs=0`): a `Line`. A feature may carry a value: `"salt=2"` takes the second alternate of an alternate substitution (`aalt=3` likewise), `"liga=0"` turns a feature off; the last mention counts. Lookups read: GSUB single, multiple (also deleting a glyph), alternate, ligature, context, chained context, extension and reverse chaining; GPOS single, pair, cursive, mark-to-base, mark-to-ligature, mark-to-mark, context, chained context and extension. The direction features are on as in HarfBuzz: `ltra` and `ltrm` for a left-to-right run, `rtla` for a right-to-left one, and `rtlm` there only for the characters that did not take a mirrored form (a font without the mirrored glyph may have it in `rtlm`). Arabic text is joined: each letter's form (isolated, final, medial, initial) comes from the Joining_Type of it and its neighbours (`bidi.joiningType`; marks are transparent), and the `isol`, `fina`, `medi`, `init` lookups change only the glyphs of their form; `rlig` (lam-alef), `rclt` and `calt` are always on for Arabic. Scripts whose letters are reordered and combined (the Indic ones, Sinhala, Khmer, Myanmar, Tibetan, Javanese and the others of the Universal Shaping Engine, Thai and Lao SARA AM, Hangul Jamo) are shaped syllable by syllable by `internal.scripts`, with the features their OpenType model names; the characters of one syllable that were moved or put together have one cluster. A Latin, Greek or Cyrillic letter with marks behind it becomes the font's glyph for the whole. `rtl`: the text is one right-to-left run, given in logical order: mirrored brackets, shaped in logical order, glyphs placed right to left (clusters stay those of the logical text) |
| `f.layoutBidi(text, size, direction = 2, features)` | the same for text that mixes directions, using [internal.bidi](internal-bidi.md) (`direction`: 0 left-to-right, 1 right-to-left, 2 by the first strong character); glyphs come in visual order, each run shaped as `layout` shapes it |
| `f.drawText(text, size, spacing, out, w, h, x, baseline, features)` | draws `text` into `out`, a `w` x `h` coverage picture, pen at `x`, baseline at row `baseline`; `spacing` pixels after each character; glyphs land on quarter pixels, coverage adds up to 255 at most |

### `Axis`

A variation axis (from `fvar`): `tag`, `minValue`, `defaultValue`, `maxValue` (in the axis's units), `name` ("Weight") and `hidden` (the font asks to keep it out of menus).

### `Instance`

A named instance (from `fvar`): `name` (the style, "Bold Condensed"), `postScriptName` ("" when the font gives none) and `values` (one per axis, in the order of `Font.axes`).

```text
const f = ttf.load(fs.readBytes("Inter.ttf"))
f.setVariation("wght", 650.0)          // between SemiBold and Bold
const line = f.layout("Wave", 16.0)     // kerning and outlines of that weight
```

### `ttf.isMark(cp)`

`isMark(cp: integer): boolean`: whether `cp` is a combining mark that goes with the letter before it (the common blocks: Latin, Greek and Cyrillic diacritics, Hebrew points, Arabic harakat, the combining blocks, kana voicing marks).

### `ttf.unpackWoff(data)`

`unpackWoff(data: u8[]): u8[]`: the TrueType/OpenType bytes of a WOFF or WOFF2 file (a `.ttc` for a WOFF2 collection); `data` itself when it is neither. WOFF tables are zlib-packed; WOFF2 is one Brotli stream ([internal.compress](internal-compress.md#compressbrotlidecompressdata-limit)) whose `glyf`/`loca` and `hmtx` may be transformed, and they are rebuilt. Up to 256 MB unpacked; a damaged file is an `Error` that starts with `ttf.`. `load` and `count` call it.

### `ttf.isVariationSelector(cp)`

`isVariationSelector(cp: integer): boolean`: whether `cp` is a variation selector (U+FE00..U+FE0F, U+E0100..U+E01EF, the Mongolian U+180B..U+180D and U+180F), a character that asks for a variant of the one before it (`Font.variantGlyph`).

### `ttf.rasterOutline(o, scale, shiftX)`

`rasterOutline(o: Outline, scale: number, shiftX: number = 0.0): Bitmap`: an `Outline` (font units, y up) drawn at `scale` pixels per font unit, moved right by `shiftX` pixels: anti-aliased, nonzero fill.

## Limits

- Not done: hinting, placing marks by their boxes in a font without mark positioning, vertical layout (the vertical metrics are read). Colour glyphs: gradients are mixed in premultiplied sRGB, not in the linear-light values the COLR specification names (browsers mix in sRGB too); the clip box of a glyph that `PaintColrGlyph` draws is not applied; `sbix` and `CBDT` pictures are read only as PNG (JPEG and TIFF are not drawn, as in FreeType; the uncompressed 32-bit CBDT formats are not read); the `sbix` flag that asks to draw the outline over the picture is ignored. Variable fonts: `avar` version 2's own variation store, `VVAR` (vertical metrics stay those of the default instance) and `cvar` (hinting) are not read. A bitmap strike's own advance is not used: layout keeps `hmtx`.
- Every read of the file is checked: a damaged or hostile file gives an `Error` that starts with `ttf.`, never a crash. Limits against damaged files: 200000 points per glyph, composites nested 8 deep, 4096 parts, bitmaps up to 4096 pixels a side; colour glyphs: 20000 paints and 64 nested paints per glyph (`PaintColrGlyph` that leads back to itself stops), 200 million pixel steps of painting, pictures of 4 million pixels.
