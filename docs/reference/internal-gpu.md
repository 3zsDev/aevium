# internal.gpu

> **In short.** Drawing on the GPU, shaped like WebGL 2 (OpenGL ES 3.0): buffers, vertex
> arrays, shaders and programs from GLSL source, uniforms (also the `Mat4`, `Vec3`, ... of
> [internal.vec](internal-vec.md)), textures from [internal.image](internal-image.md) pictures
> with mipmaps, framebuffers (drawing into a texture), depth and stencil, blending, culling,
> instanced drawing and `readPixels`. A `gpu.Context` is WebGL's `gl`, with WebGL's names. It comes from `gpuGl.headless(w, h)` in a native program
> (OpenGL 3.3 core: WGL on Windows, EGL on Linux, no window needed) or from
> `canvas.getContext("webgl2")` in a web script, in a browser (WebGL 2) and in an
> [app](apps.md#canvas-and-games) (OpenGL, drawn offscreen into the canvas).

**On this page**: [a first picture](#a-first-picture) · [contexts](#where-a-context-comes-from) ·
[the calls](#the-calls) · [helpers](#helpers) · [shaders](#shaders-one-glsl-for-both) ·
[pictures and the y axis](#pictures-and-the-y-axis) · [headless drawing](#headless-drawing-and-tests) ·
[drivers](#drivers) · [numbers](#numbers) · [what is missing](#what-is-missing)

## A first picture

A native program draws a triangle with a color per corner, without a window, and saves it:

```text
import * as gpu from internal.gpu
import * as gpuGl from internal.gpuGl
import * as image from internal.image
import * as fs from internal.fs

const gl = gpuGl.headless(256, 256)
const program = gl.program(`
layout(location = 0) in vec2 position;
layout(location = 1) in vec3 color;
out vec3 v_color;
void main() { v_color = color; gl_Position = vec4(position, 0.0, 1.0); }`, `
in vec3 v_color;
out vec4 frag;
void main() { frag = vec4(v_color, 1.0); }`)
gl.bindVertexArray(gl.createVertexArray())
gl.buffer(gpu.floats([-1.0, -1.0, 1.0, 0.0, 0.0,   1.0, -1.0, 0.0, 1.0, 0.0,   0.0, 1.0, 0.0, 0.0, 1.0]))
gl.attributes([2, 3])                       // location 0: 2 floats, location 1: 3 floats
gl.clearColor(0.1, 0.1, 0.15, 1.0)
gl.clear(gpu.COLOR_BUFFER_BIT)
gl.useProgram(program)
gl.drawArrays(gpu.TRIANGLES, 0, 3)
fs.writeBytes("triangle.png", image.encodePng(gpuGl.readImage(gl)))
gl.destroy()
```

`av run -t native triangle.av` writes `triangle.png`. The same calls draw in a web script:
`const gl = document.find("#view")?.getContext("webgl2")`.

## Where a context comes from

| | |
|---|---|
| `gpuGl.headless(width, height)` | native code ([internal.gpuGl](internal-gpuGl.md)): an OpenGL 3.3 core context with a drawing buffer of its own; nothing is shown, `readPixels` / `readImage` take the pixels. A `GpuError` when the machine has no OpenGL 3.3 (`gpuGl.available()` asks first) |
| `canvas.getContext("webgl2")` in a browser | the browser's WebGL 2 on the `<canvas>` (the drawing buffer is kept between frames, so `readPixels` works at any time, and its colors are not premultiplied by alpha, as in an app); `"webgl"` gives the same. The browser smooths the edges of what is drawn (antialiasing); OpenGL in native code and in an app does not (draw into a `renderbufferStorageMultisample` framebuffer and `blitFramebuffer` for that) |
| `canvas.getContext("webgl2")` in an app | an OpenGL context of the canvas's size, drawing offscreen; when the page is drawn its pixels are read back into the canvas (see [apps](apps.md#canvas-and-games)); on the interpreter it throws a `GpuError` (no C calls there) |

The context of a canvas is a `CanvasContext`, which is also a `gpu.Context`: pass it wherever a
`gpu.Context` is expected. A canvas has one kind of context; on a `"2d"` one the GPU's calls
throw `GpuError`.

`new gpu.Context(driver)` makes a context over any [driver](#drivers); `new gpu.Context(null, why)` one that cannot draw (each call throws a `GpuError` saying `why`; `gl.canDraw` is false).

### `class Context`

| Property | |
|---|---|
| `dialect` | `"330 core"` (OpenGL) or `"300 es"` (WebGL 2): the `#version` its shaders get |
| `drawingBufferWidth`, `drawingBufferHeight` (`drawingBufferWidth`, ...) | the size of what framebuffer null draws into |
| `rawDriver` | the [driver](#drivers) behind it |

`gl.resize(width, height)` gives the drawing buffer a new size (a canvas follows its `width` and
`height` by itself). `gl.destroy()` frees the context and everything in it.

## The calls

Each is WebGL 2's call under the name WebGL writes it: `gl.bufferData(...)`. Objects are small classes, as in WebGL: `Buffer`,
`VertexArray`, `Shader`, `Program`, `Texture`, `Framebuffer`, `Renderbuffer` and `Uniform` (a
uniform's location); `null` is "none" where WebGL takes `null`.

| Group | Calls |
|---|---|
| state | `enable(cap)`, `disable(cap)`, `isEnabled`, `viewport(x, y, w, h)`, `scissor`, `clearColor(r, g, b, a)`, `clearDepth`, `clearStencil`, `clear(mask)`, `colorMask`, `depthMask`, `depthFunc`, `depthRange`, `blendFunc`, `blendFuncSeparate`, `blendEquation`, `blendEquationSeparate`, `blendColor`, `cullFace`, `frontFace`, `polygonOffset`, `stencilFunc`, `stencilFuncSeparate`, `stencilOp`, `stencilOpSeparate`, `stencilMask`, `getParameter(name)` (whole numbers), `getString(name)` (`VENDOR`, `RENDERER`, `VERSION`, `SHADING_LANGUAGE_VERSION`), `getError()` |
| buffers | `createBuffer()`, `deleteBuffer`, `bindBuffer(target, b)`, `bindBufferBase`, `bufferData(target, f32[], usage)`, `bufferDataU16` / `_u32` / `_u8` (indices, bytes), `bufferDataSize(target, bytes, usage)`, `bufferSubData(target, offset, f32[])`, `bufferSubDataU8` |
| vertex arrays | `createVertexArray()`, `deleteVertexArray`, `bindVertexArray(v)` (null: the default one), `enableVertexAttribArray(i)`, `disableVertexAttribArray`, `vertexAttribPointer(i, size, kind, normalized, stride, offset)`, `vertexAttribIPointer`, `vertexAttribDivisor(i, d)`, `vertexAttrib4f` |
| shaders, programs | `createShader(kind)`, `shaderSource(s, glsl)`, `compileShader`, `getShaderParameter`, `getShaderInfoLog`, `deleteShader`, `createProgram()`, `attachShader`, `detachShader`, `linkProgram`, `getProgramParameter`, `getProgramInfoLog`, `useProgram`, `deleteProgram`, `bindAttribLocation`, `getAttribLocation`, `getUniformLocation(p, name)` (`Uniform \|\| null`), `getUniformBlockIndex`, `uniformBlockBinding` |
| uniforms | `uniform1i` ... `uniform4i`, `uniform1f` ... `uniform4f`, `uniform1fv` ... `uniform4fv`, `uniform1iv`, `uniformMatrix2fv` / `3fv` / `4fv(u, false, f32[])`; a null uniform does nothing, as in WebGL |
| textures | `createTexture()`, `deleteTexture`, `activeTexture(TEXTURE0 + n)` (or `n`), `bindTexture(target, t)`, `texImage2D(target, level, internal, w, h, 0, format, kind, u8[])` (an empty array: room only), `texImage2dF32`, `texSubImage2D`, `texImage3D`, `texParameteri`, `texParameterf`, `generateMipmap`, `pixelStorei` |
| framebuffers | `createFramebuffer()`, `deleteFramebuffer`, `bindFramebuffer(target, f)` (null: the drawing buffer), `framebufferTexture2D`, `framebufferTextureLayer`, `framebufferRenderbuffer`, `checkFramebufferStatus`, `createRenderbuffer()`, `bindRenderbuffer`, `renderbufferStorage`, `renderbufferStorageMultisample`, `blitFramebuffer`, `drawBuffers(list)`, `readBuffer` |
| drawing | `drawArrays(mode, first, count)`, `drawElements(mode, count, kind, offset)`, `drawArraysInstanced(..., instances)`, `drawElementsInstanced`, `finish()`, `flush()` |
| reading | `readPixels(x, y, w, h)`: RGBA bytes (`u8[]`), the bottom row first as in WebGL |

`bufferData` takes `f32[]`: WebGL's one call for every typed array is several here
(`bufferDataU16`, ...), because a parameter has one type. `gpu.floats([0.5, ...])` turns a
list of numbers into an `f32[]`.

## Helpers

A few calls do in one what takes several in WebGL:

| Helper | |
|---|---|
| `gl.program(vertex, fragment)` | compiles both shaders, links them, frees the shaders; a `GpuError` with the compiler's messages when one does not compile or link |
| `gl.shader(kind, glsl)` | one compiled shader; a `GpuError` with the messages |
| `gl.buffer(f32[], target = ARRAY_BUFFER, usage = STATIC_DRAW)` | a new buffer, bound and filled |
| `gl.indexBuffer(u16[])` | a new `ELEMENT_ARRAY_BUFFER` (draw with `UNSIGNED_SHORT`) |
| `gl.attributes([3, 3, 2])` | float attributes packed per vertex in the bound buffer: locations 0, 1, 2 with 3, 3 and 2 floats, enabled |
| `gl.texture(picture, mipmaps = true, wrap = REPEAT)` | a 2D texture of a picture (an `image.Image`, or anything with `width`, `height` and RGBA `pixels`: the `Picture` interface): RGBA8, mipmaps and trilinear filtering (or linear) |
| `gl.emptyTexture(w, h, internal = RGBA8)` | an empty texture to draw into (linear, clamped to its edges) |
| `gl.renderTarget(w, h, depth = true)` | a framebuffer drawing into a new texture, with a depth-stencil buffer: a `RenderTarget` (`framebuffer`, `texture`, `depth`, `width`, `height`), left bound |
| `gl.uniformMat4(u, m)`, `uniformMat3`, `uniformVec2`, `uniformVec3`, `uniformVec4` | the values of [internal.vec](internal-vec.md) as uniforms (columns first, as OpenGL wants them) |
| `gl.alphaBlending(on = true)` | blending of transparent things: `SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA` |
| `gl.readRgba(w = -1, h = -1)` | what was drawn, as RGBA bytes the right way up (the top row first; `new image.Image(w, h, bytes)` is a picture of it, `gpuGl.readImage(gl)` in native code): the drawing buffer, or `w` x `h` of the bound framebuffer |
| `gl.check(what)` | a `GpuError` naming `what` when OpenGL has an error pending |

### `gpu.floats(values)`

`floats(values: number[]): f32[]`: the numbers as `f32`s, for `bufferData`.

### `gpu.mat4Floats(m)` and `gpu.mat3Floats(m)`

The 16 (9) floats of a matrix, column by column: what `uniformMat4` sends.

### `gpu.flipRows(bytes, width, height)`

RGBA rows in the other order (bottom first to top first and back): `readRgba` uses it.

### `gpu.errorName(e)`

OpenGL's name of an error number: `gpu.errorName(0x502)` is `"INVALID_OPERATION"`.

## Shaders: one GLSL for both

Shaders are GLSL text, which other tools (such as [internal.shader](internal-shader.md)) can
make. OpenGL 3.3 wants `#version 330 core`, WebGL 2 `#version 300 es` with a default precision
for floats; `shaderSource` (and so `shader` and `program`) rewrites the start of the source for
the context: a `#version` line of the source (any, or none) is taken out, the context's own put
first, then `#line`, so the compiler's messages name the lines as written
(`ERROR: 0:3: 'nothing' : undeclared identifier` for line 3).

### `gpu.adaptGlsl(source, dialect)`

`adaptGlsl(source: string, dialect: string): string`: what `shaderSource` sends, for a dialect
(`"330 core"` or `"300 es"`; for `"300 es"` also `precision highp` for `float`, `int`,
`sampler3D`, `sampler2DArray` and `sampler2DShadow`).

```aevium
import * as gpu from internal.gpu

print(gpu.adaptGlsl("#version 300 es\nout vec4 frag;\nvoid main() { frag = vec4(1.0); }", "330 core"))
```

```text
#version 330 core
#line 2
out vec4 frag;
void main() { frag = vec4(1.0); }
```

Write GLSL that both accept:

- `in` / `out` (not `attribute`, `varying`, `gl_FragColor`): the fragment shader declares its
  output (`out vec4 frag;`);
- `layout(location = N)` on vertex inputs and on fragment outputs; no `layout(binding = N)`
  (bind samplers with `uniform1i`, blocks with `uniformBlockBinding`);
- `texture(...)` (not `texture2D`), `gl_InstanceID`, `gl_VertexID`, uniform blocks (`std140`);
- `precision` lines are fine (OpenGL ignores them); no extensions, no geometry shaders;
- WebGL is strict about types: write `1.0`, not `1`, for a `float`.

## Pictures and the y axis

As in WebGL without `UNPACK_FLIP_Y`: the first row of an `Image` (its top) is t = 0 of the
texture, so a quad whose top corners have texture coordinate 0 shows the picture upright.
`readPixels` gives the bottom row first (OpenGL's order); `readRgba` turns it the right way
up. Clip space has y up, as always.

## Headless drawing and tests

`gpuGl.headless(w, h)` needs no window and no display: on Windows a hidden window carries the
context, on Linux EGL draws without a window system (Mesa's surfaceless platform; on a server
without a GPU, Mesa's llvmpipe draws on the processor). A test draws a known scene, reads it back
and checks a few pixels within a tolerance (drivers round differently):

```text
const gl = gpuGl.headless(64, 64)
gl.clearColor(0.2, 0.4, 0.6, 1.0)
gl.clear(gpu.COLOR_BUFFER_BIT)
const p = gpuGl.readImage(gl).get(5, 5)     // Rgba { r: 51, g: 102, b: 153, a: 255 }
```

A test that needs a GPU skips when `gpuGl.headless` throws (or `gpuGl.available()` is false).
The module is checked with a cleared color, a triangle with vertex colors, a textured quad and a
mipmap level, depth, blending, culling, instances, a render target, shader errors and a
perspective camera; it passes on an Intel GPU (Windows) and on llvmpipe (Linux).

## Drivers

### `interface Driver`

A context calls a `gpu.Driver`: WebGL's calls with whole numbers for the objects (0 is none, -1
no uniform), plus `dialect()`, `width()`, `height()`, `resize`, `createObject(kind, detail)`
(`OBJECT_BUFFER`, `OBJECT_VERTEX_ARRAY`, `OBJECT_TEXTURE`, `OBJECT_FRAMEBUFFER`,
`OBJECT_RENDERBUFFER`, `OBJECT_PROGRAM`, `OBJECT_SHADER`), `deleteObject`, `readArgb(out)` (the
drawing buffer as `0xAARRGGBB`, colors times their alpha, top row first: what an app copies into its canvas) and
`destroy()`. There are two: `gpuGl.GlDriver`, OpenGL 3.3 core in native code
([internal.gpuGl](internal-gpuGl.md)), and the browser's WebGL 2, inside the web scripts'
`CanvasContext`. A context without a driver cannot draw (a `"2d"` canvas's context):

```aevium
import * as gpu from internal.gpu

const gl = new gpu.Context(null, "no GPU in this test")
try {
    gl.clear(gpu.COLOR_BUFFER_BIT)
} catch (e: gpu.GpuError) {
    print(e.message, gl.canDraw)
}
```

```text
gpu: no GPU in this test false
```

### `interface Picture` and `class Pixels`

What `gl.texture` takes: `width`, `height` and `pixels` (RGBA bytes, the top row first). An
`image.Image` fits; `gpu.Pixels { width: 1, height: 1, pixels: [255, 255, 255, 255] }` is one
without [internal.image](internal-image.md), whose decoders a web page that only draws then does
not carry.

### `class GpuError`

What the GPU calls throw: a shader that does not compile (the compiler's messages follow), a
program that does not link, a framebuffer that is not complete, no OpenGL. Its message starts
with `gpu: `.

**A WebGPU or Vulkan backend** could sit behind most of `Context`: buffers, textures, samplers'
settings, render targets, drawing (also instanced) and reading back map onto command buffers and
render passes. It could not take as they are: the global state (`enable`, `blendFunc`,
`depthFunc`, ... would be gathered into a pipeline object at the next draw, built and cached by
the driver), uniforms set one by one by location (they would go into a uniform buffer per
program), GLSL text (WebGPU wants WGSL and Vulkan SPIR-V: a translation, or the shader language's
other outputs), synchronous `readPixels` (WebGPU maps buffers asynchronously) and
`getError()`.

## Numbers

The numbers have WebGL's names, as module constants: `gpu.ARRAY_BUFFER`, `gpu.TRIANGLES`,
`gpu.COLOR_BUFFER_BIT`. All of them, by group:

| Group | Constants |
|---|---|
| clearing | `COLOR_BUFFER_BIT`, `DEPTH_BUFFER_BIT`, `STENCIL_BUFFER_BIT` |
| what to draw | `POINTS`, `LINES`, `LINE_LOOP`, `LINE_STRIP`, `TRIANGLES`, `TRIANGLE_STRIP`, `TRIANGLE_FAN` |
| blending | `ZERO`, `ONE`, `SRC_COLOR`, `ONE_MINUS_SRC_COLOR`, `SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`, `DST_ALPHA`, `ONE_MINUS_DST_ALPHA`, `DST_COLOR`, `ONE_MINUS_DST_COLOR`, `SRC_ALPHA_SATURATE`, `CONSTANT_COLOR`, `ONE_MINUS_CONSTANT_COLOR`, `CONSTANT_ALPHA`, `ONE_MINUS_CONSTANT_ALPHA`, `FUNC_ADD`, `FUNC_SUBTRACT`, `FUNC_REVERSE_SUBTRACT`, `MIN`, `MAX` |
| buffers | `ARRAY_BUFFER`, `ELEMENT_ARRAY_BUFFER`, `UNIFORM_BUFFER`, `PIXEL_PACK_BUFFER`, `PIXEL_UNPACK_BUFFER`, `COPY_READ_BUFFER`, `COPY_WRITE_BUFFER`, `STREAM_DRAW`, `STATIC_DRAW`, `DYNAMIC_DRAW` |
| faces | `FRONT`, `BACK`, `FRONT_AND_BACK`, `CW`, `CCW` |
| switches | `CULL_FACE`, `DEPTH_TEST`, `STENCIL_TEST`, `BLEND`, `DITHER`, `SCISSOR_TEST`, `POLYGON_OFFSET_FILL`, `SAMPLE_ALPHA_TO_COVERAGE`, `SAMPLE_COVERAGE`, `RASTERIZER_DISCARD` |
| errors | `NO_ERROR`, `INVALID_ENUM`, `INVALID_VALUE`, `INVALID_OPERATION`, `OUT_OF_MEMORY`, `INVALID_FRAMEBUFFER_OPERATION` |
| types | `BYTE`, `UNSIGNED_BYTE`, `SHORT`, `UNSIGNED_SHORT`, `INT`, `UNSIGNED_INT`, `FLOAT`, `HALF_FLOAT`, `UNSIGNED_INT_24_8` |
| formats | `RED`, `RG`, `RGB`, `RGBA`, `ALPHA`, `DEPTH_COMPONENT`, `DEPTH_STENCIL`, `RED_INTEGER`, `RGBA_INTEGER`, `R8`, `RG8`, `RGB8`, `RGBA8`, `SRGB8_ALPHA8`, `R16F`, `R32F`, `RGBA16F`, `RGBA32F`, `DEPTH_COMPONENT16`, `DEPTH_COMPONENT24`, `DEPTH_COMPONENT32F`, `DEPTH24_STENCIL8`, `STENCIL_INDEX8` |
| shaders | `VERTEX_SHADER`, `FRAGMENT_SHADER`, `SHADER_TYPE`, `DELETE_STATUS`, `COMPILE_STATUS`, `LINK_STATUS`, `VALIDATE_STATUS`, `ACTIVE_UNIFORMS`, `ACTIVE_ATTRIBUTES` |
| tests | `NEVER`, `LESS`, `EQUAL`, `LEQUAL`, `GREATER`, `NOTEQUAL`, `GEQUAL`, `ALWAYS`, `KEEP`, `REPLACE`, `INCR`, `DECR`, `INVERT`, `INCR_WRAP`, `DECR_WRAP` |
| questions | `VENDOR`, `RENDERER`, `VERSION`, `SHADING_LANGUAGE_VERSION`, `MAX_TEXTURE_SIZE`, `MAX_VERTEX_ATTRIBS`, `MAX_TEXTURE_IMAGE_UNITS`, `MAX_RENDERBUFFER_SIZE`, `MAX_SAMPLES` |
| textures | `TEXTURE_2D`, `TEXTURE_3D`, `TEXTURE_2D_ARRAY`, `TEXTURE_CUBE_MAP`, `TEXTURE_CUBE_MAP_POSITIVE_X`, `TEXTURE_CUBE_MAP_NEGATIVE_X`, `TEXTURE_CUBE_MAP_POSITIVE_Y`, `TEXTURE_CUBE_MAP_NEGATIVE_Y`, `TEXTURE_CUBE_MAP_POSITIVE_Z`, `TEXTURE_CUBE_MAP_NEGATIVE_Z`, `TEXTURE0`, `NEAREST`, `LINEAR`, `NEAREST_MIPMAP_NEAREST`, `LINEAR_MIPMAP_NEAREST`, `NEAREST_MIPMAP_LINEAR`, `LINEAR_MIPMAP_LINEAR`, `TEXTURE_MAG_FILTER`, `TEXTURE_MIN_FILTER`, `TEXTURE_WRAP_S`, `TEXTURE_WRAP_T`, `TEXTURE_WRAP_R`, `TEXTURE_MIN_LOD`, `TEXTURE_MAX_LOD`, `TEXTURE_BASE_LEVEL`, `TEXTURE_MAX_LEVEL`, `TEXTURE_COMPARE_MODE`, `TEXTURE_COMPARE_FUNC`, `COMPARE_REF_TO_TEXTURE`, `REPEAT`, `CLAMP_TO_EDGE`, `MIRRORED_REPEAT`, `UNPACK_ALIGNMENT`, `UNPACK_ROW_LENGTH`, `PACK_ALIGNMENT` |
| framebuffers | `FRAMEBUFFER`, `READ_FRAMEBUFFER`, `DRAW_FRAMEBUFFER`, `RENDERBUFFER`, `COLOR_ATTACHMENT0`, `DEPTH_ATTACHMENT`, `STENCIL_ATTACHMENT`, `DEPTH_STENCIL_ATTACHMENT`, `FRAMEBUFFER_COMPLETE`, `NONE` |
| drivers | `OBJECT_BUFFER`, `OBJECT_VERTEX_ARRAY`, `OBJECT_TEXTURE`, `OBJECT_FRAMEBUFFER`, `OBJECT_RENDERBUFFER`, `OBJECT_PROGRAM`, `OBJECT_SHADER` |

The objects: `class Buffer`, `class VertexArray`, `class Shader`, `class Program`, `class
Texture` (`width`, `height`), `class Framebuffer`, `class Renderbuffer`, `class Uniform`,
`class RenderTarget`.

## What is missing

- **WebGL 1**: `getContext("webgl")` gives WebGL 2 too (GLSL ES 1.00 shaders are not adapted).
- Typed arrays other than `f32[]`, `u8[]`, `u16[]`, `u32[]` (`i32[]` for `uniform1iv`);
  `getParameter` of things that are not whole numbers (a range, a color); queries, samplers
  objects, transform feedback, sync objects, `copy_tex_image_2d`, `get_active_uniform`.
- Pictures from an `<img>` of the page (`texImage2D` with an element): decode the file with
  `image.decode(embedBytes("crate.png"))` instead.
- Several threads: a context's calls must come from the thread that made it.
- A context shown in a window of its own (a swap chain); an app's canvas is read back instead.
- Vulkan, WebGPU and compute shaders: these are [internal.webgpu](internal-webgpu.md), WebGPU's
  shape (Vulkan in native code, WebGPU in a browser).

See also: [internal.gpuGl](internal-gpuGl.md), [internal.vec](internal-vec.md),
[internal.image](internal-image.md), [apps](apps.md#canvas-and-games),
[web scripts](web.md#canvas-frames-keys-and-the-mouse).
