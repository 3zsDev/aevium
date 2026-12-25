# internal.glyphRaster

> **In short.** A glyph cache and system fonts on top of [internal.ttf](internal-ttf.md), whose `Font.rasterize` draws the glyphs.
> `GlyphCache` keeps the coverage bitmaps by (font, glyph, size, quarter pixel). `systemFontDirs()`, `installedFonts()` and
> `findFont(family, weight, italic)` find a font file on the machine by the CSS matching rules. `openFonts` gives a CSS font as a
> `TextFonts`: its fonts with a fallback chain for the characters the first lacks (colour emoji fonts among them), which places,
> measures and draws a line, as coverage or in colour (the app engine draws text with it on Linux and macOS, see lib/ui/paint/fonts.av).

**On this page**: [`GlyphCache`](#glyphcache) · [`fontKey`](#glyphrasterfontkeyfont) · [`hasColorGlyph`](#glyphrasterhascolorglyphfont-g) ·
[`subpixelBucket`](#glyphrastersubpixelbucketx) · [`SUBPIXEL_STEPS`](#subpixel_steps) · [`systemFontDirs`](#glyphrastersystemfontdirs) ·
[`scanFonts`](#glyphrasterscanfontsdirs) · [`installedFonts`](#glyphrasterinstalledfonts) · [`findFont`](#glyphrasterfindfontfamily-weight-italic) ·
[`findFontIn`](#glyphrasterfindfontinfonts-family-weight-italic-os) · [`weightRank`](#glyphrasterweightrankwant-have) · [`widthPercent`](#glyphrasterwidthpercentwidthclass) · [`stretchRank`](#glyphrasterstretchrankwant-have) · [`FontFile`](#fontfile) · [`variationAxes`](#glyphrastervariationaxesfont) ·
[`rasterizeSlanted`](#glyphrasterrasterizeslantedfont-g-size-shiftx-slant) · [`pagesOf`](#glyphrasterpagesofranges) · [`fontIndexPath`](#glyphrasterfontindexpath) ·
[`scanFontsKept`](#glyphrasterscanfontskeptdirs-index) · [`genericFamiliesFor`](#glyphrastergenericfamiliesforos-name) ·
[`fallbackFamilies`](#glyphrasterfallbackfamiliesos) · [`scriptFamilies`](#glyphrasterscriptfamiliesos-cp) · [`familiesOfScript`](#glyphrasterfamiliesofscriptos-script-kind) ·
[`findFontNamed`](#glyphrasterfindfontnamedfonts-name) · [`emojiFamilies`](#glyphrasteremojifamiliesos) · [`isEmoji`](#glyphrasterisemojicp) · [`familyNames`](#glyphrasterfamilynameslist) · [`loadOnce`](#glyphrasterloadoncefile) · [`loadAt`](#glyphrasterloadatfile-weight-italic-size) ·
[`isIgnorable`](#glyphrasterisignorablecp) · [`isMark`](#glyphrasterismarkcp) · [`openFonts`](#glyphrasteropenfontsfamilylist-size-weight-italic-own-pool-os-variations) ·
[`TextFonts`](#textfonts) · [`Placed`](#placed)

```text
import * as gr from internal.glyphRaster

const file = gr.findFont("sans-serif", 700, false)       // a FontFile, or null
if (file != null) {
    const font = file.load()
    const cache = new gr.GlyphCache()
    const g = font.glyphIndex(0x41)
    const bmp = cache.get(font, g, 16.0, 0.3)            // drawn on the quarter pixel 0.25
    print(bmp.width, bmp.height, bmp.left, bmp.top, font.advance(g))
}
```

(The examples on this page need installed fonts.)

### `GlyphCache`

`new GlyphCache(limit = 1024, maxBytes = 67108864)`: keeps rendered glyphs. `cache.get(font, g, size, shiftX = 0.0, slant = 0.0)` returns a `ttf.Bitmap` (made by `font.rasterize`, or
`rasterizeSlanted` when `slant` is not 0) drawn at the quarter pixel that `shiftX` (0 up to 1) falls on, from the cache when it has it. When `limit` bitmaps are held, the one used longest ago
makes room for the next, as when their pixels are over `maxBytes`. A glyph that cannot be drawn (damaged, or larger than `internal.ttf` makes) is an empty bitmap, not an error. `cache.size()`, `cache.hits` and `cache.misses` tell how it is used. `cache.setCurve(gamma, contrast)` changes the coverage of the glyphs drawn from
then on (the cache is emptied): each coverage c (0 to 1) becomes c^(1/gamma), then is pushed away from one half by `contrast` (0 none, 1 twice as far), clamped. A gamma above 1
makes thin strokes darker. The default, gamma 1 and contrast 0, changes nothing.

`cache.getColor(font, g, size, shiftX, foreground): ttf.ColorBitmap || null`: the glyph's colour picture (`font.rasterizeColor`, painted with
the text colour `foreground`, 0xRRGGBBAA, and the font's `palette`) on the quarter pixel of `shiftX`, from the cache when it has it; `null`
when the glyph has no colour (that answer is kept too). Colour glyphs share the `limit` with the others; `setCurve` leaves their colours as
they are (and empties them with the rest).

### `glyphRaster.fontKey(font)`

`fontKey(font: Font): string`: the part of a cache key that names a font (family, style, glyph count, file size; which file `loadOnce` or
`loadAt` read it from; and the coordinates of a variable font's instance away from its default).

### `glyphRaster.hasColorGlyph(font, g)`

`hasColorGlyph(font: Font, g: integer): boolean`: `font.hasColor(g)`, and `false` for a damaged glyph.

### `glyphRaster.subpixelBucket(x)`

`subpixelBucket(x: number): integer`: the quarter, 0 to 3, that the fractional part of `x` falls on.

### `SUBPIXEL_STEPS`

`SUBPIXEL_STEPS = 4`: the subpixel positions the cache keeps per glyph and size.

### `glyphRaster.systemFontDirs()`

`systemFontDirs(): string[]`: the folders that hold fonts: Linux `/usr/share/fonts`, `/usr/local/share/fonts`, `~/.local/share/fonts`,
`~/.fonts`; macOS `/System/Library/Fonts`, `/System/Library/Fonts/Supplemental`, `/Library/Fonts`, `~/Library/Fonts`; Windows `%SystemRoot%\Fonts` and
the per-user `%LOCALAPPDATA%\Microsoft\Windows\Fonts`. They need not all exist.

### `glyphRaster.scanFonts(dirs)`

`scanFonts(dirs: string[]): FontFile[]`: the fonts of every `.ttf`, `.otf`, `.ttc` and `.otc` file under `dirs` (searched up to 8 folders deep),
in path order, one entry per font of a collection. Missing folders, unreadable or damaged files, fonts without a family name, files over
100 MB and fonts that `ttf.load` refuses are skipped. Each `FontFile` has its `pages`. Each file is read whole, so scanning a large folder is slow
(in the interpreter above all; `scanFontsKept` reads only new and changed files).

### `glyphRaster.installedFonts()`

`installedFonts(): FontFile[]`: `scanFontsKept(systemFontDirs(), fontIndexPath())`, done on the first call of the run and kept.

### `glyphRaster.findFont(family, weight, italic)`

`findFont(family: string, weight: integer = 400, italic: boolean = false): FontFile || null`: `findFontIn(installedFonts(), ...)`.

### `glyphRaster.findFontIn(fonts, family, weight, italic, os)`

`findFontIn(fonts: FontFile[], family: string, weight: integer = 400, italic: boolean = false, os: string = process.platform()): FontFile || null`:
the font of `fonts` that CSS would pick for that family, weight and style, or `null` when no font has the family. The family is compared
without regard to case; the generic names try the families of `genericFamiliesFor(os, family)` in turn (a last parameter `stretch = 100.0`
is the width wanted, CSS `font-stretch`). Among the fonts of the family, the nearest width (`stretchRank`) comes first, then the style that matches
`italic` wins (a variable font with an `ital` axis matches both), then the nearest weight by the CSS rules (see `weightRank`; a variable font's
weight is the one of its range nearest to the wanted one, so a weight inside the range matches exactly), then the shorter style name (so
`Bold` beats `Narrow Bold`), then the first.

### `glyphRaster.weightRank(want, have)`

`weightRank(want: integer, have: integer): integer`: how far weight `have` is from `want`, lower is better. Wanted below 400: lighter first
(the nearest), then heavier; above 500: heavier first, then lighter; 400 to 500: up to 500 first, then lighter, then heavier.

### `FontFile`

`new FontFile(path, index, family, style, weight, italic, pages = [], bytes = [], axes = "", stretch = 100.0)`: one font found on disk: `path`, `index` (the font in a
collection), `family`, `style`, `weight`, `italic`, `pages` (which characters its map lists, coarsely: pairs `[first, last, ...]` of
256-character pages, `code point >> 8`; empty when not known) and `bytes` (the font file itself when it is not on disk, as a page's
`@font-face` is) and `axes` (a variable font's axes as `variationAxes` writes them; "" for other fonts), from which `minWeight` and `maxWeight`
(the `wght` range; `weight` for other fonts) and `italicAxis` (an `ital` axis reaches 1) come. `file.load()` reads the file (or takes `bytes`)
and returns the `ttf.Font`; `file.covers(cp)` says whether `pages` holds `cp`'s page; `file.nearestWeight(want)` is `want` kept within the
weight range. `stretch` is the font's width in percent of normal (CSS `font-stretch`; `widthPercent` of the OS/2 width class), and
`minStretch` and `maxStretch` its range (a variable font's `wdth` axis); `file.nearestStretch(want)` is `want` kept within it.

### `glyphRaster.widthPercent(widthClass)`

`widthPercent(widthClass: integer): number`: the CSS `font-stretch` percent of an OS/2 width class (1 ultra-condensed 50 ... 5 normal
100 ... 9 ultra-expanded 200).

### `glyphRaster.stretchRank(want, have)`

`stretchRank(want: number, have: number): number`: how far width `have` is from `want`, lower is better (the CSS rules: at or under 100,
narrower first, then wider; over 100, wider first).

### `glyphRaster.variationAxes(font)`

`variationAxes(font: Font): string`: a variable font's axes as `FontFile.axes` keeps them, `"tag:min:max"` per axis separated by spaces
(`"wght:100.0:900.0 opsz:14.0:32.0"`); `""` for other fonts.

### `glyphRaster.rasterizeSlanted(font, g, size, shiftX, slant)`

`rasterizeSlanted(font: Font, g: integer, size: number, shiftX: number, slant: number, squeeze = 1.0, bold = 0.0, rightUp = false): Bitmap`: glyph `g` drawn as `font.rasterize` does,
each point moved right by `slant` times its height above the baseline first (0.2 slopes about 11 degrees: an oblique made from an upright
font, for an italic the family does not have). `slant` 0, and a glyph without an outline (a colour picture), is `font.rasterize(g, size, shiftX)`.
`squeeze` makes it narrower; `bold` thickens it by so many pixels on every side, with `rightUp` to the right and upwards only.

### `glyphRaster.pagesOf(ranges)`

`pagesOf(ranges: integer[]): integer[]`: the 256-character pages that code point ranges `[first, last, ...]` (as `Font.cmapRanges()` gives
them) touch, as pairs `[first page, last page, ...]` with neighbouring pages merged: `pagesOf([0x41, 0x46, 0x4E00, 0x4E05])` is `[0, 0, 78, 78]`.

### `glyphRaster.fontIndexPath()`

`fontIndexPath(): string || null`: where `installedFonts` keeps the list it read between runs: Linux `$XDG_CACHE_HOME/aevium/fonts.idx`
(else `~/.cache/aevium/fonts.idx`), macOS `~/Library/Caches/aevium/fonts.idx`, Windows `%LOCALAPPDATA%\aevium\fonts.idx`; `null` without a home.

### `glyphRaster.scanFontsKept(dirs, index)`

`scanFontsKept(dirs: string[], index: string || null): FontFile[]`: the same list as `scanFonts(dirs)`, reading again only the files that are
new or whose size or change time differ from what the file `index` kept (a file without a usable font is kept too, so it is not read again).
While no folder has changed since (its change time; one changed within a minute of the list is always looked at) the files are not looked at.
The list is written back (through a temporary file) when it changed; a list that cannot be written is no error. `index` `null`: `scanFonts`.
The file is text: a first line `aevium fonts 5` (a list with another first line, written by an older reader, is made again), then lines for
the folders and one line per font, its fields separated by tabs (the weight column is `weight/width`, the width in percent from the OS/2 table).

### `glyphRaster.genericFamiliesFor(os, name)`

`genericFamiliesFor(os: string, name: string): string[]`: the families a CSS family name stands for on system `os` (`"windows"`,
`"macos"`, anything else is Linux), tried in order. Generic names give what the browsers use there: Linux `sans-serif` and `system-ui`
DejaVu Sans, Noto Sans, Liberation Sans, ...; `serif` DejaVu Serif, ...; `monospace` DejaVu Sans Mono, ...; macOS `sans-serif` Helvetica,
`system-ui` Helvetica Neue (San Francisco is a variable font, see below), `serif` Times, `monospace` Menlo; Windows `sans-serif` Arial,
`system-ui` Segoe UI, `serif` Times New Roman, `monospace` Consolas. Also `cursive`, `fantasy`, `ui-sans-serif`, `ui-serif`, `ui-monospace`,
`ui-rounded`, `-apple-system`, `BlinkMacSystemFont`. Any other name is itself.

### `glyphRaster.fallbackFamilies(os)`

`fallbackFamilies(os: string): string[]`: the families tried, in order, for a character none of a text's own fonts has: broad fonts first,
then Chinese, Japanese and Korean ones (Noto Sans CJK, Droid Sans Fallback; PingFang, Hiragino; Microsoft YaHei, Yu Gothic, Malgun Gothic),
then symbols (Noto Sans Symbols, Symbola; Apple Symbols; Segoe UI Symbol). The colour emoji families (`emojiFamilies`) come before them for an
emoji (`isEmoji`), after them for other characters. After them all, any installed font whose `pages` list the character. On Windows the family
of the character's own script comes before all of these (`scriptFamilies(os, cp)`, as Windows picks it).

### `glyphRaster.scriptFamilies(os, cp)`

`scriptFamilies(os: string, cp: integer): string[]`: the families tried before `fallbackFamilies` for character `cp`: on Windows those the
system itself picks for its script, elsewhere none.

### `glyphRaster.familiesOfScript(os, script, kind)`

`familiesOfScript(os: string, script: string, kind: string): string[]`: the families for the generic name `kind` (`""`: no name) in text of
one writing: `jpan`, `kore`, `hans`, `hant`, `cyrl`, `arab`, `aran` or `deva`.

### `glyphRaster.findFontNamed(fonts, name)`

`findFontNamed(fonts: FontFile[], name: string): FontFile || null`: the font whose full or PostScript name is `name`, as `src: local()` asks.

### `glyphRaster.emojiFamilies(os)`

`emojiFamilies(os: string): string[]`: the colour emoji fonts of system `os`: Linux `Noto Color Emoji` (CBDT pictures), Windows
`Segoe UI Emoji` (COLR version 1); none on macOS (`Apple Color Emoji` is larger than the 100 MB files that `scanFonts` reads).

### `glyphRaster.isEmoji(cp)`

`isEmoji(cp: integer): boolean`: whether `cp` is drawn as a colour emoji when nothing says otherwise: 😀, ✅ and ⚡, not ❤ or 🌡, which
need U+FE0F after them (❤️).

### `glyphRaster.familyNames(list)`

`familyNames(list: string): string[]`: the names of a CSS `font-family` list, quotes and spaces taken off: `familyNames("\"A b\", 'c', d")`
is `["A b", "c", "d"]`.

### `glyphRaster.loadOnce(file)`

`loadOnce(file: FontFile): Font || null`: `file.load()`, once per run for each file and font (a font file used at several sizes is read
once); `null` when it cannot be read (remembered too).

### `glyphRaster.loadAt(file, weight, italic, size)`

`loadAt(file: FontFile, weight: integer, italic: boolean, size: number, settings: string[] = [], stretch: number = 100.0): Font || null`: the font of `file` for a CSS font of that weight,
style and size in pixels: `loadOnce(file)` for a font that is not variable; a variable one as an instance set to the weight (its `wght`
axis, within the range), to the width `stretch` (its `wdth` axis), to italic by its `ital` axis, and to the size by its `opsz` axis (CSS
`font-optical-sizing: auto`; `"opsz=none"` in `settings` leaves it, `font-optical-sizing: none`), then to `settings` (`"wght=650"`; a value
`none` is skipped), made once per
run for each such instance. `openFonts` and the fallbacks of `TextFonts` take their fonts from it, so a variable font draws the weight
asked for instead of a made-bolder default.

### `glyphRaster.isIgnorable(cp)`

`isIgnorable(cp: integer): boolean`: whether a character is drawn by no glyph: the soft hyphen, zero-width space and joiners, the direction
marks and controls, the word joiner, variation selectors, the byte order mark, the combining grapheme joiner.

### `glyphRaster.isMark(cp)`

`isMark(cp: integer): boolean`: whether a character is a combining mark that goes with the letter before it (the Latin, Cyrillic,
Hebrew, Arabic and symbol combining blocks, the kana voicing marks): `TextFonts.place` draws it with that letter's font when it has it.

### `glyphRaster.lineMetrics(font, os)`

`lineMetrics(font: Font, os: string): integer[]`: the ascent, the descent (below 0) and the gap between lines of `font`, in its units, as
browsers on system `os` take them: on Windows the typographic metrics of a font that says to use them, else the ones made for Windows; on
other systems those of `hhea`. `TextFonts` takes its ascent and descent from it.

### `glyphRaster.openFonts(familyList, size, weight, italic, own, pool, os, variations)`

`openFonts(familyList: string, size: number, weight: integer, italic: boolean, own: FontFile[] = [], pool: FontFile[] || null = null, os: string = process.platform(), variations: string[] = []): TextFonts || null`:
a CSS font: `familyList` as `font-family` writes it, `size` pixels per em, `weight`, `italic`. Each name of the list is looked up first among
`own` (fonts that are not installed, such as a page's `@font-face`, matched by family without regard to case), then among `pool` (`null`:
`installedFonts()`), by `findFontIn`; every font found joins the chain, in list order. When the list names no font there is: `serif` (the
browsers' default), then `sans-serif`, then the first font of `pool` that can be read. `null` when there is none at all. The fonts come
from `loadAt`: a variable font is the instance of `weight`, `italic` and `size`, then of `variations` (CSS `font-variation-settings`:
`"wght=650"`, `"wdth=80"`). A further parameter `stretch: number = 100.0` is CSS `font-stretch`: the family's nearest width is picked, a
variable font set to it. The last one, `script: string = ""`, is the writing of the text's language (`jpan`, `kore`,
`hans`, `hant`, `cyrl`, `arab`, `aran`, `deva`), which picks the fonts of the generic names and of Chinese characters.

With `preferColorEmoji` on, a character followed by VS16 (U+FE0F, emoji presentation) is taken from the colour emoji font first, even
one such as ❤ whose own font has a plain glyph.

```text
const t = gr.openFonts("Inter, sans-serif", 16.0, 400, false)
if (t != null) {
    const line = t.place("Hello 你好", 0.0)                // Latin from the first font, the CJK from a fallback font
    const out: u8[] = []
    for (const i of 0..200 * 24) { out.push(u8(0)) }
    t.draw(line, out, 200, 24, 0.0, t.ascent, new gr.GlyphCache())
    print(line.width, t.ascent, t.height())
}
```

### `TextFonts`

A CSS font at a size (made by `openFonts`). Fields: `size`, `weight`, `italic`, `files` and `fonts` (the chain: the family list's fonts, then
fallback fonts as characters need them), `slants` (per font: 0.2 when an italic was asked for and the font is upright: drawn slanted),
`bolds` (per font, when a weight of 600 or more was asked for and the font is lighter: 1 letters thickened on every side, 2 to the right and
upwards, for Windows' fonts that hold pictures of their letters; 0 as they are),
`ascent` and `descent` (the first font's, in whole pixels: the line's); a font of colour pictures without outlines is neither slanted nor made bolder; `features` (OpenType features added to the usual ones, from CSS `font-feature-settings`:
`"salt=2"`, `"smcp"`, `"liga=0"`...; see `ttf.Font.layout`), `variations` (as `openFonts` was given them), `preferColorEmoji`
(false by default; set before placing text: true sends an emoji (`isEmoji`) to a colour font even when a text font of the chain has a
plain glyph for it, as browsers draw emoji: a colour font of the chain, else one of `emojiFamilies`). Methods:

| Method | |
| --- | --- |
| `t.height()` | `ascent + descent` |
| `t.fontFor(cp)` | the index of the font that draws `cp`: the first of the chain that has it, else a fallback (the families of `fallbackFamilies`, then any installed font whose `pages` hold it), which joins the chain; -1 when no font has it. Kept per character |
| `t.place(text, spacing, rtl = false)` | the line as a `Placed`: each character to `fontFor`'s font (marks, spaces and joiners stay with the font of the character before them when it has them; ignorable characters take no room; a character no font has is the first font's missing glyph), each run of one font shaped by `Font.layout` (ligatures and kerning; without ligatures when `spacing` is not 0), `spacing` pixels after each letter with its marks or syllable (none between letters that join, as in Arabic). `rtl`: the text is one right-to-left run in logical order: the runs of each font are placed right to left and each is laid out by `Font.layout` with `rtl` (mirrored brackets, Arabic joined) |
| `t.rooms(text, spacing, rtl)` | how much room each character takes in that line, for the caret; -1: it is drawn with the one before |
| `t.measure(text, spacing, rtl = false)` | `t.place(text, spacing, rtl).width` |
| `t.draw(placed, out, w, h, x, baseline, cache)` | draws a placed line into the `w` x `h` coverage picture `out` (row after row), its pen at `x`, the baseline at row `baseline`, glyphs from `cache` (on quarter pixels, slanted and made bolder as the font needs); coverage adds up to 255; what falls outside is dropped |
| `t.drawColor(placed, out, w, h, x, baseline, cache, foreground)` | draws a placed line over the `w` x `h` picture `out`, 4 bytes a pixel (red, green, blue, alpha, premultiplied; row after row), as `draw` places it: colour glyphs as their pictures (`GlyphCache.getColor`), the others in `foreground` (0xRRGGBBAA) by their coverage, each glyph put over what is there (source over); what falls outside is dropped |
| `t.outlineOf(i, g, size)`, `t.drawnOutline(i, g, high, wide)` | the outline of glyph `g` of font `i`, slanted and made bolder as it is drawn: as large as at `size`, or for letters `high` pixels high and `wide` pixels wide |
| `t.boldness(i, size)` | how much bolder the letters of font `i` are made |

Not done: hinting, an emoji's presentation chosen by its character properties (by default an emoji character the text font has is drawn by
that font, also with U+FE0F after it; `preferColorEmoji` decides by the range U+1F000..U+1FAFF and by U+FE0F after a character), a variable font's `slnt` axis for `font-style: oblique` (an
italic asked of a font without an `ital` axis is drawn slanted), the `opsz` axis set from CSS pixels (it is set from the size in device
pixels), San Francisco for the macOS system names (they keep taking Helvetica Neue, not tried with the variable San Francisco), right-to-left text (`place` lays out
left to right; `Font.layoutBidi` is not used yet), fontconfig's own settings (aliases, the user's preferred families).

### `Placed`

A line placed by `TextFonts.place`: glyph `glyphs[i]` of font `fonts[i]` (an index into the `TextFonts`' chain) has its pen at `xs[i]` pixels
from the start and its origin `ys[i]` pixels below the baseline (0 but for marks); `width` is where the pen ends, letter spacing included.

`FaceRule` holds the descriptors of an `@font-face` rule (the ranges of weight, width and slant, the characters it is for, its size and line
adjustments). `ITALIC_SLOPE` is how far slanted letters lean, in degrees.
