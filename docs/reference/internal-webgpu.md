# internal.webgpu

> **In short.** The GPU shaped like WebGPU: an adapter and a device, buffers, textures,
> samplers, shader modules made from Aevium shader functions, bind groups, render and compute
> pipelines, command encoders with render and compute passes, and a queue. Names are WebGPU's
> own (`createBuffer`, `createRenderPipeline`, ...),
> descriptors are `class` types with WebGPU's defaults, and enums are WebGPU's strings
> (`"triangle-list"`, `"rgba8unorm"`, `"less"`). The same program draws with Vulkan in native
> code ([internal.gpuVk](internal-gpuVk.md); on Windows without Vulkan, Direct3D 12:
> [internal.gpuD3d](internal-gpuD3d.md)) and with the browser's WebGPU in a web script.

**On this page**: [a first triangle](#a-first-triangle) · [getting a device](#getting-a-device) ·
[shaders and bind groups](#shaders-and-bind-groups) · [the objects](#the-objects) ·
[descriptors](#descriptors) · [uniforms](#uniforms-uniformdata) · [compute](#compute) ·
[helpers](#helpers) · [backends](#backends) · [what is missing](#what-is-missing)

## A first triangle

```text
import * as webgpu from internal.webgpu
import * as gpuVk from internal.gpuVk
import * as image from internal.image
import * as fs from internal.fs
import { Vec2, Vec3, Vec4, vec4 } from internal.vec
import { TextureUsage, BufferUsage } from internal.webgpu

value class Colored {
    position: Vec4
    color: Vec3
}

shader vertex function tri_vs(position: Vec2, color: Vec3): Colored => Colored { position: vec4(position.x, position.y, 0, 1), color: color }
shader fragment function tri_fs(v: Colored): Vec4 => v.color.extend(1.0)

const device = gpuVk.requestAdapter().requestDevice()
const pipeline = device.createRenderPipeline(webgpu.RenderPipelineDescriptor {
    vertex: webgpu.VertexState {
        module: device.createShaderModule(webgpu.ShaderModuleDescriptor { code: shaderSource(tri_vs, "wgsl"), spirv: shaderBinary(tri_vs, "spirv") }),
        buffers: [webgpu.VertexBufferLayout { arrayStride: 20, attributes: [
            webgpu.VertexAttribute { format: "float32x2", offset: 0, shaderLocation: 0 },
            webgpu.VertexAttribute { format: "float32x3", offset: 8, shaderLocation: 1 },
        ] }],
    },
    fragment: webgpu.FragmentState {
        module: device.createShaderModule(webgpu.ShaderModuleDescriptor { code: shaderSource(tri_fs, "wgsl"), spirv: shaderBinary(tri_fs, "spirv") }),
        targets: [webgpu.ColorTargetState { format: "rgba8unorm" }],
    },
})
const frame = device.createTexture(webgpu.TextureDescriptor { width: 256, height: 256, usage: TextureUsage.RENDER_ATTACHMENT | TextureUsage.COPY_SRC })
const vertices = device.bufferWithF32([-1.0, -1.0, 1.0, 0.0, 0.0,   1.0, -1.0, 0.0, 1.0, 0.0,   0.0, 1.0, 0.0, 0.0, 1.0].map(x => f32(x)), BufferUsage.VERTEX)
const e = device.createCommandEncoder()
const pass = e.beginRenderPass(webgpu.RenderPassDescriptor { colorAttachments: [webgpu.RenderPassColorAttachment { view: frame.createView(), clearValue: webgpu.Color { r: 0.1, g: 0.1, b: 0.15 } }] })
pass.setPipeline(pipeline)
pass.setVertexBuffer(0, vertices)
pass.draw(3)
pass.end()
device.queue.submit([e.finish()])
fs.writeBytes("triangle.png", image.encodePng(new image.Image(256, 256, webgpu.readTexture(device, frame))))
device.destroy()
```

`av run -t native triangle.av` writes `triangle.png`: red at the bottom left, green at the
bottom right, blue at the top.

## Getting a device

| | |
|---|---|
| `gpuVk.requestAdapter()` | native code: Vulkan ([internal.gpuVk](internal-gpuVk.md)), on Windows Direct3D 12 when Vulkan has no GPU ([internal.gpuD3d](internal-gpuD3d.md)); `AEVIUM_GPU` (`vulkan`, `d3d12`, `warp`) picks one; a `GpuError` without either |
| `webgpu.requestAdapter()` | the installed backend: the browser's WebGPU in a web script (it waits, as `navigator.gpu.requestAdapter()` does); `gpuVk.install()` makes it `gpuVk.requestAdapter()` in native code |

### `webgpu.requestAdapter(powerPreference)`

`requestAdapter(powerPreference: string = "high-performance"): Adapter`: the GPU of the
installed backend (`"low-power"` prefers an integrated GPU). A `GpuError` when no backend is
installed (the interpreter, JavaScript outside a page, a browser without WebGPU) or it finds no
GPU. In a browser it waits for the answer, and so does the function that calls it.

### `webgpu.adapterOf(backend, powerPreference)`

`adapterOf(b: Backend, powerPreference: string = "high-performance"): Adapter`: the adapter
of a given backend (what `gpuVk.requestAdapter` uses).

### `webgpu.useBackend(b)`, `webgpu.useAdapterSource(f)` and `webgpu.hasBackend()`

`useBackend(b: Backend)` makes `b` the backend of `requestAdapter`; `hasBackend(): boolean`
says whether one is installed. `useAdapterSource(f: (string) => Adapter)` makes `requestAdapter`
call `f(powerPreference)` instead, so the backend is chosen when an adapter is asked for (what
`gpuVk.install()` does); `preferredCanvasFormat` then follows the last adapter it gave.

`adapter.info` is an `AdapterInfo` (`vendor`, `architecture`, `device`, `description`,
`backend`: `"vulkan"`, `"d3d12"` or `"browser"`); `adapter.requestDevice()` gives the `Device`.

## Shaders and bind groups

A shader module is one stage of an Aevium [shader](shaders.md) in both GPU languages:
`ShaderModuleDescriptor { code: shaderSource(f, "wgsl"), spirv: shaderBinary(f, "spirv") }`;
Vulkan uses the SPIR-V, Direct3D 12 the HLSL it makes from the SPIR-V, the browser the WGSL.
The entry point is always `"main"`.

A pipeline's layout is always `"auto"`, made from what its shaders use:

| | group | bindings |
|---|---|---|
| a vertex stage's `uniform` parameters | 0 | in the order written, from 0 |
| a fragment stage's `uniform` parameters | 1 | in the order written, from 0 |
| a compute stage's `uniform` and storage parameters | 0 | in the order written, from 0 |

A `Sampler2D` takes two bindings: its texture (a `TextureView`) and then its sampler. A uniform
that both stages use is bound in both groups (the same buffer may be in both). Vertex inputs are
`shaderLocation` 0, 1, ... in the order of the vertex shader's parameters (a struct parameter:
one per field).

```text
const groups = [
    device.createBindGroup(webgpu.BindGroupDescriptor { layout: pipeline.getBindGroupLayout(0), entries: [
        webgpu.BindGroupEntry { binding: 0, resource: device.uniformBuffer(webgpu.UniformData {}.mat4(mvp)) },
    ] }),
    device.createBindGroup(webgpu.BindGroupDescriptor { layout: pipeline.getBindGroupLayout(1), entries: [
        webgpu.BindGroupEntry { binding: 0, resource: crateTexture.createView() },
        webgpu.BindGroupEntry { binding: 1, resource: device.createSampler(webgpu.SamplerDescriptor { magFilter: "linear", minFilter: "linear" }) },
    ] }),
]
```

## The objects

| Class | |
|---|---|
| `Adapter` | `info`, `requestDevice()` |
| `Device` | `queue`, `createBuffer`, `createTexture`, `createSampler`, `createShaderModule`, `createRenderPipeline`, `createComputePipeline`, `createBindGroup`, `createCommandEncoder`, `destroy()`; helpers `bufferWithF32`, `bufferWithU32`, `bufferWithU16`, `uniformBuffer`, `textureFrom` |
| `Queue` | `writeBuffer(buffer, offset, f32[])`, `writeBufferU8`, `writeBufferU32`, `writeBufferI32`, `writeUniforms(buffer, offset, UniformData)`, `writeTexture(TexelCopyTextureInfo, bytes, bytesPerRow, width, height)`, `submit(CommandBuffer[])`, `onSubmittedWorkDone()` |
| `Buffer` | `size`, `usage`, `mapState`, `mapAsync(mode)`, `getMappedRange()` (`u8[]`), `getMappedRangeF32()`, `getMappedRangeU32()`, `unmap()`, `readF32()` and `readU8()` (map, copy, unmap), `destroy()` |
| `Texture` | `width`, `height`, `format`, `usage`, `mipLevelCount`, `createView()`, `destroy()` |
| `TextureView`, `Sampler`, `ShaderModule` (`compilationMessages()`), `BindGroupLayout`, `BindGroup`, `RenderPipeline` / `ComputePipeline` (`getBindGroupLayout(i)`), `CommandBuffer` | |
| `CommandEncoder` | `beginRenderPass`, `beginComputePass`, `copyBufferToBuffer`, `copyBufferToTexture`, `copyTextureToBuffer`, `finish()` |
| `RenderPassEncoder` | `setPipeline`, `setBindGroup(i, g)`, `setVertexBuffer(slot, b, offset)`, `setIndexBuffer(b, "uint16" \| "uint32", offset)`, `draw(vertices, instances, first, firstInstance)`, `drawIndexed(indices, instances, firstIndex, baseVertex, firstInstance)`, `setViewport`, `setScissorRect`, `end()` |
| `ComputePassEncoder` | `setPipeline`, `setBindGroup`, `dispatchWorkgroups(x, y, z)`, `end()` |

The numbers are classes of static fields, as in WebGPU: `BufferUsage` (`MAP_READ`, `MAP_WRITE`,
`COPY_SRC`, `COPY_DST`, `INDEX`, `VERTEX`, `UNIFORM`, `STORAGE`, `INDIRECT`), `TextureUsage`
(`COPY_SRC`, `COPY_DST`, `TEXTURE_BINDING`, `STORAGE_BINDING`, `RENDER_ATTACHMENT`), `MapMode`
(`READ`, `WRITE`), `ShaderStage` (`VERTEX`, `FRAGMENT`, `COMPUTE`).

## Descriptors

`BufferDescriptor` (`size`, `usage`, `mappedAtCreation`), `TextureDescriptor` (`width`,
`height` (WebGPU's `size`), `format` = `"rgba8unorm"`, `usage`, `mipLevelCount`),
`SamplerDescriptor` (`addressModeU` / `_v` / `_w`, `magFilter`, `minFilter`,
`mipmapFilter`, `lodMinClamp`, `lodMaxClamp`), `ShaderModuleDescriptor` (`code`, `spirv`),
`RenderPipelineDescriptor` (`vertex`: `VertexState` with `module` and `buffers` of
`VertexBufferLayout` / `VertexAttribute`; `fragment`: `FragmentState` with `targets` of
`ColorTargetState` (`format`, `blend`: `BlendState` of two `BlendComponent`s, `writeMask`);
`primitive`: `PrimitiveState` (`topology`, `frontFace`, `cullMode`); `depthStencil`:
`DepthStencilState`), `ComputePipelineDescriptor` (`compute`: `ProgrammableStage`),
`BindGroupDescriptor` (`layout`, `entries` of `BindGroupEntry` with a `binding` and a
`resource`: a `Buffer`, a `BufferBinding` (a part of one), a `TextureView` or a `Sampler`),
`RenderPassDescriptor` (`colorAttachments` of `RenderPassColorAttachment` (`view`,
`clearValue`: a `Color`, `loadOp`, `storeOp`), `depthStencilAttachment`: a
`RenderPassDepthStencilAttachment`),
`TexelCopyTextureInfo`, `TexelCopyBufferInfo`.

Formats: `"rgba8unorm"`, `"rgba8unorm-srgb"`, `"bgra8unorm"`, `"r8unorm"`, `"rg8unorm"`,
`"r32float"`, `"rg32float"`, `"rgba16float"`, `"rgba32float"`, `"r32uint"`, `"r32sint"`, and for
depth `"depth24plus"`, `"depth32float"`, `"depth24plus-stencil8"`. Vertex formats `"float32"` ...
`"float32x4"`, `"uint32"`, `"sint32"`, `"unorm8x4"`, `"uint8x4"`.

One difference from WebGPU: a `DepthStencilState` writes depth and tests `"less"` unless told
otherwise.

## Uniforms: `UniformData`

A uniform buffer holds the uniform's value laid out by WGSL's rules (std140 in SPIR-V): a
`Vec3` or `Vec4` starts at a multiple of 16 bytes, a matrix is columns of 16 bytes, a struct and
each array element start at a multiple of 16. `UniformData` lays the values out in the order
written:

```aevium
import * as webgpu from internal.webgpu
import { vec3, Mat4 } from internal.vec

// value class Look { tint: Vec3, gain: number, bands: integer }
const look = webgpu.UniformData {}.vec3(vec3(0.9, 0.6, 0.3)).number(1.2).integer(3)
print(look.floats.length, look.intAt, look.size())
```

```text
5 [16] 32
```

Methods: `number`, `integer`, `vec2`, `vec3`, `vec4`, `mat3`, `mat4`, `beginStruct()`,
`endStruct()` (a struct, or an element of an array of structs), `align(bytes)`, `size()`.
`device.uniformBuffer(data)` makes a buffer of it; `queue.writeUniforms(buffer, 0, data)`
writes it again.

## Compute

A `shader compute function` ([shaders](shaders.md#compute-shaders)) becomes a
`ComputePipeline`; its storage arrays and uniforms are bind group 0, in the order of its
parameters; `pass.dispatchWorkgroups(n)` runs `n` workgroups:

```text
shader compute(64) function square(i: integer, data: number[]) {
    if (i < data.length) { data[i] = data[i] * data[i] }
}

const pipeline = device.createComputePipeline(webgpu.ComputePipelineDescriptor { compute: webgpu.ProgrammableStage {
    module: device.createShaderModule(webgpu.ShaderModuleDescriptor { code: shaderSource(square, "wgsl"), spirv: shaderBinary(square, "spirv") }),
} })
const data = device.bufferWithF32(numbers, BufferUsage.STORAGE | BufferUsage.COPY_SRC)
const back = device.createBuffer(webgpu.BufferDescriptor { size: data.size, usage: BufferUsage.MAP_READ | BufferUsage.COPY_DST })
const e = device.createCommandEncoder()
const pass = e.beginComputePass()
pass.setPipeline(pipeline)
pass.setBindGroup(0, device.createBindGroup(webgpu.BindGroupDescriptor { layout: pipeline.getBindGroupLayout(0), entries: [webgpu.BindGroupEntry { binding: 0, resource: data }] }))
pass.dispatchWorkgroups((numbers.length + 63) / 64)
pass.end()
e.copyBufferToBuffer(data, 0, back, 0, data.size)
device.queue.submit([e.finish()])
const squares = back.readF32()
```

A million numbers: 3 ms on an Intel GPU and 3.6 ms on lavapipe (12 cores) for the dispatch and
the copy, against 20 ms for the same function on the CPU .

## A canvas: `getContext("webgpu")`

In a web script, `canvas.getContext("webgpu")` gives the canvas's context;
`configure(webgpu.CanvasConfiguration { device, format: webgpu.preferredCanvasFormat() })`
connects it to a device, and each frame `getCurrentTexture().createView()` is what a render
pass draws into. In an app the same code draws with Vulkan into a texture of the canvas's size,
which is read back into the canvas after each frame (as a WebGL canvas is): `examples/web/particles`
runs both ways. WebGPU is checked in headless Chrome and Edge 157 (started with
`--enable-unsafe-webgpu`): with an Intel adapter the
compute shader and the triangle come out exactly as in native code; a software (SwiftShader)
adapter works too. The web default
for a canvas stays WebGL 2 (`getContext("webgl2")`). `webgpuErrors()` (a web script's global) gives the browser's WebGPU messages.

### `webgpu.preferredCanvasFormat()`

`preferredCanvasFormat(): string`: the format a canvas shows best with the installed backend
(`navigator.gpu.getPreferredCanvasFormat()` in a browser; with Vulkan `"rgba8unorm"`, or, once
a window's surface was made, the format that window shows best, `"bgra8unorm"` almost everywhere;
with Direct3D 12 `"bgra8unorm"`).

## A window: a swapchain

`CanvasConfiguration` also has, for native code (a browser ignores them):

- `presentMode`: `"fifo"` (the default: waits for the display, vsync; every window has it),
  `"fifo-relaxed"`, `"mailbox"` (no waiting and no tearing: the newest frame replaces a waiting
  one) or `"immediate"` (may tear). A mode the window lacks falls back to `"fifo"`.
- `desiredMaximumFrameLatency`: how many frames may be on their way at once, 1 to 3 (default 2).
- `presentToWindow`: in a native app, the canvas is shown straight on the app's window by the
  GPU: its texture is an image of a Vulkan swapchain of the window's size (it follows the
  window when it is resized), not read back into the page, and the window's loop presents it
  after each turn (timers and `requestAnimationFrame`). The canvas covers the page: the
  engine draws nothing else on the window while it is on (the page is still laid out, for its
  events). One canvas at a time. Configured before the window is there, it is read back as
  any canvas until it is.

`class CanvasContext` (`GPUCanvasContext`) is the window's context itself, for native code:
`gpuVk.windowContext(device, kind, display, window)` makes it on a `"win32"` (`HINSTANCE`,
`HWND`), `"xlib"` (`Display*`, `Window`) or `"xcb"` window; `configure(c)`, then each
frame `getCurrentTexture()` (the same texture until presented; while the window is minimized,
a spare texture to draw into) and `present()` (false when nothing was shown); `presentedFrames`;
`destroy()` before the device. Frames in flight: the submits that draw into the frame's
texture are not waited for; the next frame waits only for the frame that used the same slot.
Because buffers are written in place, `writeBuffer` and `mapAsync` first wait for the frames
in flight. A format the window lacks (`"rgba8unorm"` on most Windows drivers) is drawn into a
texture per frame and blitted (converted) into the window's image at present. The texture has
`COPY_SRC`: `readTexture` reads the window's image back inside a frame. The backend side is
`interface Presenter` (`configureSurface`, `currentTexture`, `presentSurface`,
`presentedFrames`, `destroySurface`): Vulkan's, and Direct3D 12's (a DXGI flip-model swapchain on
the HWND, `gpuD3d.windowContext`; `gpuVk.windowContext` hands it Direct3D devices); Metal (a
`CAMetalLayer`) would be another presenter behind the same context.
`examples/web/gpuwindow` is a triangle turning in the whole window.

## Helpers

### `webgpu.readTexture(device, texture)`

`readTexture(device: Device, texture: Texture): u8[]`: the RGBA bytes of a `"rgba8unorm"`
texture, the top row first (copied into a buffer and read back; waits in a browser). The
texture needs `COPY_SRC`. `new image.Image(w, h, bytes)` is a picture of it.

### `webgpu.texelSize(format)`

`texelSize(format: string): integer`: the bytes of one texel of a format (4 for
`"rgba8unorm"`).

## Backends

### `interface Backend`

What a GPU must do: objects are whole numbers; the encoders record `Command`s that
`submit(commands)` runs. The calls that wait in a browser (`requestAdapter`, `requestDevice`,
`mapAsync`, `workDone`, `shaderMessages`) give a promise there, which this module awaits,
and `null` in native code. A backend that can also show textures on a window is a `Presenter`. Three exist: `gpuVk.VkBackend`, `gpuD3d.D3dBackend` and the browser's, in web scripts.

### `class Command`

One recorded command: `op` (`CMD_BEGIN_RENDER`, `CMD_BEGIN_COMPUTE`, `CMD_END_PASS`,
`CMD_SET_PIPELINE`, `CMD_SET_BIND_GROUP`, `CMD_SET_VERTEX_BUFFER`, `CMD_SET_INDEX_BUFFER`,
`CMD_DRAW`, `CMD_DRAW_INDEXED`, `CMD_SET_VIEWPORT`, `CMD_SET_SCISSOR`, `CMD_DISPATCH`,
`CMD_COPY_BUFFER`, `CMD_COPY_BUFFER_TO_TEXTURE`, `CMD_COPY_TEXTURE_TO_BUFFER`), its whole
numbers `a`, numbers `nums`, `text`, and `pass` for a render pass.

`BindingResource` is the interface of what a bind group entry holds (`resourceKind()`:
`RESOURCE_BUFFER`, `RESOURCE_SAMPLER`, `RESOURCE_TEXTURE`).

## What is missing

- Explicit bind group and pipeline layouts (`create_bind_group_layout`,
  `create_pipeline_layout`): layouts are `"auto"`; dynamic offsets; push constants.
- Mipmaps made by the GPU (WebGPU has none either: write each level with `writeTexture`),
  multisampling, storage textures, cube and 3D textures, query sets, indirect drawing, render
  bundles, stencil operations.
- In native code: the work of a `submit` is finished when it returns, except work for a
  window's frame (frames in flight); uniform rings, so that `writeBuffer` need not wait for
  the frames in flight; several threads. A Metal backend; Direct3D 11.

See also: [internal.gpuVk](internal-gpuVk.md), [internal.gpuD3d](internal-gpuD3d.md), [shaders](shaders.md),
[internal.gpu](internal-gpu.md) (WebGL 2's shape), [internal.vec](internal-vec.md).
