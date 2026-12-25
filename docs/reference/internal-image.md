# internal.image

> **In short.** Pictures: the `Image` type (width, height and RGBA bytes) with `get`, `set`,
> `crop` and `resize`; `decode` for PNG, JPEG, GIF, WebP and BMP files; `decodeAnimation` for
> the frames of animated GIF and WebP files; the EXIF orientation; `encodePng` to write a PNG
> file. Written in Aevium on top of [internal.compress](internal-compress.md); works the same on
> every target.

**On this page**: [`Image`](#image) · [`Rgba` and `rgba`](#rgba-and-imagergbar-g-b-a) ·
[decoding](#imagedecodedata) · [PNG](#imagedecodepngdata) · [JPEG](#imagedecodejpegdata) ·
[GIF](#imagedecodegifdata) · [WebP](#imagedecodewebpdata) · [BMP](#imagedecodebmpdata) ·
[animations](#imagedecodeanimationdata) · [orientation](#imageorientationdata) ·
[writing PNG](#imageencodepngimg-level) · [speed](#speed) · [limits](#limits)

```aevium
import * as image from internal.image
import { Image, rgba } from internal.image
import * as fs from internal.fs

// A 3 x 2 picture: red on the left, blue on the right, half transparent at the bottom right.
const img = new Image(3, 2)
for (const y of 0..2) {
    for (const x of 0..3) {
        img.set(x, y, if (x == 0) { rgba(255, 0, 0) } else { rgba(0, 0, 255, if (y == 1) { 128 } else { 255 }) })
    }
}
fs.writeBytes("small.png", image.encodePng(img))

const back = image.decode(fs.readBytes("small.png"))
const c = back.get(2, 1)
print(back.width, back.height, c.r, c.g, c.b, c.a)
```

```text
3 2 0 0 255 128
```

## `Image`

`new Image(width: integer, height: integer, pixels: u8[] = [])`: a picture of `width` x `height`
pixels. Without `pixels`, every pixel is transparent black.

- `width: integer`, `height: integer`: the size in pixels.
- `pixels: u8[]`: 4 bytes per pixel, red, green, blue and alpha (0 is transparent, 255 opaque),
  row by row from the top left: pixel (x, y) starts at `4 * (y * width + x)`. Change it freely
  (it is what `get` and `set` read and write); its length must stay `4 * width * height`.

Error if the size is negative or `pixels` has the wrong length.

### `img.get(x, y)`

`get(x: integer, y: integer): Rgba`: the pixel at (x, y); (0, 0) is the top left. Error outside
the image.

### `img.set(x, y, color)`

`set(x: integer, y: integer, color: Rgba)`: changes the pixel at (x, y). Each channel is cut to
0..255. Error outside the image.

### `img.crop(x, y, width, height)`

`crop(x: integer, y: integer, width: integer, height: integer): Image`: a new image of the
rectangle whose top left is (x, y). Error if the rectangle is not inside the image.

### `img.resize(width, height, filter?)`

`resize(width: integer, height: integer, filter: Filter = Filter.Bilinear): Image`: a new image
of the new size showing the whole picture. `Filter.Bilinear` mixes the four nearest pixels
(smooth); `Filter.Nearest` copies the nearest one (hard edges, good for pixel art). Shrinking a
picture to less than half its size with `Bilinear` skips pixels; shrink in steps of half for a
smoother result.

```aevium
import { Image, Filter, rgba } from internal.image

const two = new Image(2, 1)
two.set(0, 0, rgba(0, 0, 0))
two.set(1, 0, rgba(200, 100, 40))
for (const filter of [Filter.Bilinear, Filter.Nearest]) {
    const wide = two.resize(4, 1, filter)
    const row: string[] = []
    for (const x of 0..4) {
        row.push(string(wide.get(x, 0).r))
    }
    print(row.join(" "))
}
const part = two.crop(1, 0, 1, 1)
print(part.width, part.get(0, 0).g)
```

```text
0 50 150 200
0 0 200 200
1 100
```

### `img.resizedPart(width, height, x, y, w, h, filter?)`

`resizedPart(width: integer, height: integer, x: integer, y: integer, w: integer, h: integer, filter: Filter = Filter.Bilinear): Image`:
the rectangle (`x`, `y`, `w`, `h`) of what `resize(width, height, filter)` gives, made alone: for a picture shown so large that only a
part of it is in view. Error if the rectangle is not inside the new size.

## `Rgba` and `image.rgba(r, g, b, a)`

`Rgba` is one pixel, a value type with the fields `r`, `g`, `b` and `a` (`integer`s, 0 to 255).
`rgba(r: integer, g: integer, b: integer, a: integer = 255): Rgba` makes one: `rgba(255, 0, 0)` is
opaque red, `rgba(0, 0, 0, 0)` fully transparent.

`Filter` is the enum of `resize`: `Filter.Nearest` and `Filter.Bilinear`.

## Decoding

### `image.decode(data)`

`decode(data: u8[], limits: Limits || null = null): Image`: decodes a PNG, JPEG, GIF, WebP or BMP file, whichever it is (from
its first bytes); of an animation, the first frame. Anything else is an error that says so.

No decoder makes a picture of more than `image.MAX_PIXELS` (2^27, 134 million) pixels: a file
that declares a larger size is refused before anything is made. Above 16 million pixels the file
must also have data for them: one byte for each 1024 pixels (a photo has under 100 pixels to a
byte; PNG and GIF files of one colour have as many as their compression can do). A damaged file is
an error that says what is wrong, never a crash or a hang.

### `image.Limits`

The largest picture a program wants to open, as the last parameter of every decoder here: a larger
one is an error before any memory is taken. A picture takes 4 bytes a pixel, and 2 to 3 times
that while it decodes. A server that opens the pictures of strangers should set it:

```aevium
import * as image from internal.image

const big = image.encodePng(new image.Image(300, 200))
try {
    image.decode(big, image.Limits { pixels: 50000 })
} catch (e) {
    print(e.message)
}
```

```text
image.decode_png: the size 300x200 is not supported (at most 50000 pixels)
```

### `image.decodePng(data)`

`decodePng(data: u8[], limits: Limits || null = null): Image`: every kind of PNG: greyscale, RGB, palette, greyscale with alpha
and RGBA; bit depths 1, 2, 4, 8 and 16 (16-bit samples are rounded to 8 bits); transparency from a
`tRNS` chunk; the five row filters; Adam7 interlacing. The CRC of every chunk is checked; a damaged
file is an error that names the chunk.

### `image.decodeJpeg(data)`

`decodeJpeg(data: u8[], limits: Limits || null = null): Image`: baseline, extended sequential and progressive JPEG (spectral
selection and successive approximation), with Huffman or arithmetic codes, 8-bit samples;
greyscale, YCbCr, RGB (Adobe), CMYK and YCCK colour (Adobe files store CMYK inverted; files without
the Adobe marker are read the same way, as browsers do); any subsampling (4:4:4, 4:2:2, 4:2:0,
4:4:0, 4:1:1, ...); restart markers. The inverse DCT and the colour conversion use whole numbers
only (the way libjpeg's default does), so every target gives the same bytes, within 2 of
`djpeg -nosmooth`; subsampled colour is repeated, not smoothed. A file whose data stops early
gives the part that is there (the rest grey), as browsers show it. The EXIF orientation is not
applied: see [`orientation`](#imageorientationdata). Lossless, hierarchical and 12-bit files are
an error that names them:

```aevium
import * as image from internal.image

// The first bytes of a lossless JPEG (its frame header is SOF3).
const data: u8[] = [0xFF, 0xD8, 0xFF, 0xC3, 0x00, 0x0B, 0x08, 0x00, 0x10, 0x00, 0x10, 0x01, 0x01, 0x11, 0x00]
try {
    image.decode(data)
} catch (e) {
    print(e.message)
}
```

```text
image.decode_jpeg: lossless JPEG files are not supported
```

### `image.decodeGif(data)`

`decodeGif(data: u8[], limits: Limits || null = null): Image`: GIF 87a and 89a: global and local colour tables, transparency,
interlaced frames, every LZW code size. The picture is the first frame on the whole canvas
(transparent where the frame does not reach); `decodeAnimation` gives every frame. A colour index
past the colour table is opaque black, as browsers show it. An animation cut short keeps the
frames that are whole; a file cut inside its first frame is an error.

### `image.decodeWebp(data)`

`decodeWebp(data: u8[], limits: Limits || null = null): Image`: lossy (VP8) and lossless (VP8L) WebP, alpha (`ALPH`, raw or
compressed, with its filters), the extended format (`VP8X`); of an animated file, the first frame
(`decodeAnimation` gives them all). The pixels are exactly those of libwebp's `dwebp` (for lossy
pictures, its default "fancy" upsampling of the colour planes, no dithering). A picture whose
header says it has no alpha is opaque.

### `image.decodeBmp(data)`

`decodeBmp(data: u8[], limits: Limits || null = null): Image`: BMP files with 24 or 32 bits per pixel, uncompressed or with
bit fields, bottom-up or top-down. 32-bit pixels keep their alpha, unless every alpha byte is 0
(then the picture is opaque, as most programs write it).

## Animations

### `image.decodeAnimation(data)`

`decodeAnimation(data: u8[], limits: Limits || null = null): Animation`: the frames of an animated GIF or WebP file; any other
picture `decode` reads is an animation of one frame. Reading it finds where the frames are; their
pixels are decoded when they are drawn.

`Animation` has:

- `width: integer`, `height: integer`: the size of the canvas.
- `frames: Frame[]`: the frames in order.
- `plays: integer`: how many times the animation plays, 0 for ever. A GIF with a NETSCAPE loop
  count n plays n + 1 times, one without it once (as browsers count); a WebP file says it in its
  `ANIM` chunk.
- `background: Rgba`: the background colour the file names. Browsers do not use it (the canvas
  starts transparent), and neither does `render`.
- `render(i: integer): Image`: the whole canvas as it looks while frame `i` is shown: the frames
  before it drawn in order with their disposal, as browsers draw them. Each call gives a new
  `Image`; going forward one frame at a time draws only the new frame.
- `frameImage(i: integer): Image`: the pixels of frame `i` alone.
- `first(): Image`: the canvas of the first frame (what `decode` gives).

`Frame` has `x`, `y`, `width`, `height` (its rectangle on the canvas), `delay` (milliseconds, as
the file says: browsers show frames of 10 ms or less for 100 ms), `dispose` and `blend` (whether
it is drawn over the canvas or replaces its rectangle). `Dispose` is `Keep` (the frame stays),
`Clear` (its rectangle is cleared to transparent) or `Restore` (its rectangle goes back to what
it was before; GIF only).

```aevium
import * as image from internal.image

// A GIF of 2 x 1 pixels, drawn hand by hand: a red pixel for 100 ms, then a blue one beside it
// for 200 ms, played for ever.
const gif: u8[] = [
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 2, 0, 1, 0, 0x80, 0, 0,
    255, 0, 0, 0, 0, 255,
    0x21, 0xFF, 11, 0x4E, 0x45, 0x54, 0x53, 0x43, 0x41, 0x50, 0x45, 0x32, 0x2E, 0x30, 3, 1, 0, 0, 0,
    0x21, 0xF9, 4, 0, 10, 0, 0, 0, 0x2C, 0, 0, 0, 0, 1, 0, 1, 0, 0, 2, 2, 0x44, 0x01, 0,
    0x21, 0xF9, 4, 0, 20, 0, 0, 0, 0x2C, 1, 0, 0, 0, 1, 0, 1, 0, 0, 2, 2, 0x4C, 0x01, 0,
    0x3B,
]
const a = image.decodeAnimation(gif)
print(a.width, a.height, a.frames.length, a.plays)
for (const i of 0..a.frames.length) {
    const img = a.render(i)
    const l = img.get(0, 0)
    const r = img.get(1, 0)
    print(a.frames[i].delay, `${l.r},${l.g},${l.b},${l.a}`, `${r.r},${r.g},${r.b},${r.a}`)
}
```

```text
2 1 2 0
100 255,0,0,255 0,0,0,0
200 255,0,0,255 0,0,255,255
```

## Orientation

### `image.orientation(data)`

`orientation(data: u8[]): integer`: the EXIF orientation a JPEG (`APP1 Exif`), PNG (`eXIf`) or
WebP (`EXIF`) file records, 1 to 8; 1 when there is none. The decoders do not apply it.

### `image.applyOrientation(img, orientation)`

`applyOrientation(img: Image, orientation: integer): Image`: the picture turned the way the
orientation says it should be shown: 1 as it is (the same `Image`), 3 half a turn, 6 a quarter
turn clockwise, 8 a quarter turn the other way, 2, 4, 5 and 7 the mirror images of those (5 to 8
swap the width and the height). Error for another number. Browsers apply it to pictures by
default, so `applyOrientation(decode(data), orientation(data))` shows a photo as they do.

## Writing PNG

### `image.encodePng(img, level)`

`encodePng(img: Image, level: integer = 6): u8[]`: the image as a PNG file, 8-bit RGBA, not
interlaced. Each row gets the PNG filter that suits it best, and the data is compressed at
`level` (0 to 9, as in [`compress.deflate`](internal-compress.md#compressdeflatedata-level)).
`decodePng` of the result gives exactly the same pixels.

## Speed

On native code, for an 800 x 600 picture: decoding a PNG (556 KB or 1.5 MB) takes 80 to 130 ms,
a 170 KB JPEG 50 to 90 ms, `encodePng` about 0.4 s at level 1 and 1 to 1.7 s at level 6 (noisy
pictures compress slowly), `resize` to half the size about 6 ms. The interpreter is many times
slower. Decode a picture once and keep the `Image`.

## Limits

- No TIFF, AVIF, JPEG XL or APNG (an APNG gives its first picture); no lossless, hierarchical or
  12-bit JPEG (browsers do not show them either).
- Colour profiles (`iCCP`, `gAMA`, ICC in JPEG and WebP) are ignored; the EXIF orientation is
  read (`orientation`) but not applied by the decoders.
- At most `MAX_PIXELS` (2^27) pixels in a picture.
- 16-bit PNG samples are rounded to 8 bits; `encodePng` writes 8-bit RGBA only.
- BMP files below 24 bits (palettes) and compressed BMP (RLE) are not supported.
