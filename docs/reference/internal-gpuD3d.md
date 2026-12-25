# internal.gpuD3d

> **In short.** Direct3D 12 behind [internal.webgpu](internal-webgpu.md), for native programs
> on Windows 10 and 11: `gpuD3d.requestAdapter()` gives a `webgpu.Adapter` of the best GPU
> DXGI finds, else WARP (Direct3D drawn by the processor, on every Windows). Shaders are the
> SPIR-V the compiler makes from Aevium shader functions, turned into HLSL here and compiled
> by the system's `d3dcompiler_47.dll` (no SDK). Usually not called itself:
> [internal.gpuVk](internal-gpuVk.md) falls back to it when Vulkan has no GPU, and the
> variable `AEVIUM_GPU` (`vulkan`, `d3d12`, `warp`) picks one. 64-bit programs only (native
> code, or the x86 target with `--arch x86_64`); elsewhere `requestAdapter` is a `GpuError`.

```text
import * as gpuD3d from internal.gpuD3d

if (gpuD3d.available()) {
    const adapter = gpuD3d.requestAdapter()
    print(adapter.info.device, adapter.info.backend)
}
```

```text
Intel(R) Graphics d3d12
```

(`Microsoft Basic Render Driver d3d12` with `AEVIUM_GPU=warp`.)

### `gpuD3d.requestAdapter(powerPreference)`

`requestAdapter(powerPreference: string = "high-performance"): webgpu.Adapter`: the first
hardware adapter that makes a Direct3D 12 device (feature level 11_0), in the order of
`powerPreference` (`"low-power"`: an integrated GPU first), else WARP; WARP only when
`AEVIUM_GPU=warp`. `adapter.info`: `vendor` (`"intel"`, `"nvidia"`, `"amd"`, `"microsoft"`),
`architecture` (`"warp"` on WARP), `device` (the adapter's name), `backend` `"d3d12"`. A
`GpuError` without Direct3D 12.

### `gpuD3d.available()`

`available(): boolean`: whether a device can be made here (it makes one and frees it).

### `gpuD3d.install()`

`install()`: makes Direct3D 12 the backend of `webgpu.requestAdapter()`.

### `gpuD3d.windowContext(device, kind, display, window)`

`windowContext(device: webgpu.Device, kind: string, display: integer, window: integer): webgpu.CanvasContext`:
the WebGPU context of a `"win32"` window (`window` the `HWND`): once configured, a DXGI swapchain
of the flip model (`FLIP_DISCARD`) of the window's size, made again when the window changes size.
Formats `"bgra8unorm"`, `"rgba8unorm"` (and their `-srgb` forms, drawn through an sRGB view of
the plain buffer) and `"rgba16float"`. Present modes: `"fifo"` and `"fifo-relaxed"` wait for the
display, `"mailbox"` does not (no tearing), `"immediate"` may tear where the system allows it
(else as `"mailbox"`). Alt+Enter does not make the window full screen. The device must be
Direct3D's; `gpuVk.windowContext` hands such devices here.

### `gpuD3d.canPresent(kind)` and `gpuD3d.isD3dDevice(device)`

`canPresent(kind: string): boolean`: `"win32"` and a device can be made. `isD3dDevice(device):
boolean`: whether a `webgpu.Device` is Direct3D's.

### `gpuD3d.hlslOf(spirv, link)`

`hlslOf(spirv: u8[], link: HlslVarying[] || null = null): HlslStage`: the HLSL of one SPIR-V
shader stage (what `createShaderModule` keeps). An `HlslStage` has `source` (shader model 5.1, entry point
`main`), `stage` (`"vertex"`, `"fragment"`, `"compute"`), `bindings` (`HlslBinding`: `group`,
`binding`, `kind` `BIND_BUFFER`, `BIND_STORAGE`, `BIND_TEXTURE`, `BIND_SAMPLER`), `outputs` and
`inputs` (`HlslVarying`: `location`, `type`, `flat`). `link` is the vertex stage's `outputs`,
so a fragment stage reads them in the same order. A `GpuError` (`the SPIR-V cannot be turned
into HLSL: ...`) for SPIR-V the compiler does not make.

How the HLSL is laid out: a bind group is a register space (`space0` is group 0), a binding
is a register number; uniform buffers are `ByteAddressBuffer`s and storage buffers
`RWByteAddressBuffer`s read and written at the byte offsets of the SPIR-V (std140 and std430
as Vulkan has them), so the bytes a program writes are the same for every backend. Matrices
keep SPIR-V's columns as HLSL's rows (`M * v` is `mul(v, M)`). Locations are `TEXCOORDn`.
`AEVIUM_D3D12_HLSL=1` prints each stage's HLSL before it is compiled.

### `class D3dBackend`

The `webgpu.Backend` of one adapter and its Direct3D 12 device; `requestAdapter` makes it.

### How it works

Every buffer lives in memory the processor can see and the GPU can write (a custom heap,
write-back, system memory), mapped once: written and read in place, as with Vulkan. Textures
live in the GPU's memory, filled through a staging buffer. A pipeline's root signature comes
from its shaders (`"auto"` layouts): per bind group a descriptor table of its buffers and
textures and one of its samplers. A bind group's descriptors are made once and copied into the
heaps the shaders see at each `submit`. `queue.submit` records one command list, runs it and
waits for its fence, except the work of a window's frame (frames in flight, as with Vulkan).
States are tracked per texture; a barrier between storage writes and what follows.
`AEVIUM_D3D12_DEBUG=1` turns on the debug layer (where Windows' Graphics Tools are installed)
and prints its errors and warnings (`D3D12 ERROR: ...`); a `submit` that it finds wrong is a
`GpuError`.

What is missing: 32-bit programs; storage textures, multisampling and the rest that
[internal.webgpu](internal-webgpu.md) lists; a heap of the GPU's own memory for buffers (faster
on discrete GPUs); Direct3D 11 (Windows 7 and 8).
