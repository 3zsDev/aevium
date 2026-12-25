# internal.gpuVk

> **In short.** Vulkan behind [internal.webgpu](internal-webgpu.md), for native programs:
> `gpuVk.requestAdapter()` gives a `webgpu.Adapter` of the best GPU Vulkan finds
> (`vulkan-1.dll` on Windows, `libvulkan.so.1` on Linux; Mesa's lavapipe draws on the processor
> where there is no GPU). Shaders are the SPIR-V the compiler makes from Aevium shader
> functions. Native code and the x86 target only (it calls C; elsewhere its C functions are error E0913). The x86
> target's own backends run it without a C compiler: Windows 32- and 64-bit, Linux 32- and 64-bit
> (`libvulkan.so.1`; in 64-bit Linux code the driver's functions lie above 4 GiB, and a `fnptr` to one is
> a numbered handle).

```text
import * as gpuVk from internal.gpuVk

if (gpuVk.available()) {
    const adapter = gpuVk.requestAdapter()
    print(adapter.info.device, adapter.info.description)
}
```

```text
Intel(R) Graphics Vulkan 1.4.311
llvmpipe (LLVM 19.1.7, 256 bits) Vulkan 1.4.305
```

(the first line on a Windows laptop, the second on a Linux server without a GPU.)

### `gpuVk.requestAdapter(powerPreference)`

`requestAdapter(powerPreference: string = "high-performance"): webgpu.Adapter`: a discrete
GPU first (`"low-power"`: an integrated one first), then a virtual one, then the processor. On
Windows, when Vulkan has no loader, no driver or no GPU that draws and computes, the adapter of
Direct3D 12 instead ([internal.gpuD3d](internal-gpuD3d.md); `adapter.info.backend` says
`"d3d12"`). A `GpuError` when there is neither.

The variable `AEVIUM_GPU` picks the interface (`gpuVk.chosenApi()` reads it): `vulkan` (Vulkan
only, no Direct3D), `d3d12` (Direct3D 12 on the best GPU), `warp` (Direct3D 12 on WARP, which
draws on the processor). Not set: Vulkan, then Direct3D 12. Any other value is a `GpuError`.

### `gpuVk.chosenApi()`

`chosenApi(): string`: `AEVIUM_GPU` as `requestAdapter` reads it: `""`, `"vulkan"`, `"d3d12"`
or `"warp"`.

### `gpuVk.available()`

`available(): boolean`: whether a Vulkan device can be made here (it makes one and frees it): a
test that needs Vulkan can skip.

### `gpuVk.install()`

`install()`: makes `webgpu.requestAdapter()` give the adapters of `gpuVk.requestAdapter()`
(Vulkan, else Direct3D 12 on Windows, chosen when an adapter is asked for), for code written
for both the browser and native programs.

### `gpuVk.windowContext(device, kind, display, window)`

`windowContext(device: webgpu.Device, kind: string, display: integer, window: integer): webgpu.CanvasContext`:
the WebGPU context of a window, on a Vulkan surface (`VK_KHR_surface` with `VK_KHR_win32_surface`,
`VK_KHR_xlib_surface` or `VK_KHR_xcb_surface`, turned on when the loader has them) and, once
configured, a swapchain (`VK_KHR_swapchain`, turned on when the device has it). `kind` is
`"win32"` (`display` the `HINSTANCE`, `window` the `HWND`), `"xlib"` or `"xcb"`. A device of
Direct3D 12 gets `gpuD3d.windowContext` (a DXGI swapchain on the `"win32"` window). An app does
this itself for a `presentToWindow` canvas (see [internal.webgpu](internal-webgpu.md), "A window").

### `gpuVk.canPresent(kind)`

`canPresent(kind: string): boolean`: whether the GPU `requestAdapter` gives can show on windows
of that kind (a test can skip).

### `gpuVk.layers()`

`layers(): string[]`: the Vulkan layers of this machine. When `VK_LAYER_KHRONOS_validation` is
among them it is switched on (its messages go to the output), and the adapter's `description`
ends in `with validation`.

### `gpuVk.reflect(spirv, stage)`

`reflect(spirv: u8[], stage: integer): Binding[]`: the descriptor bindings a SPIR-V module
uses (each `Binding` has `set`, `binding`, `kind`: Vulkan's descriptor type, and `stages`:
Vulkan's stage bits, `stage` for all of them): what makes a pipeline's `"auto"` layout. It
checks the module with `validateSpirv` first.

### `gpuVk.validateSpirv(spirv)`

`validateSpirv(spirv: u8[])`: checks a SPIR-V module before a driver sees it (`createShaderModule`
and `reflect` call it) and throws a `GpuError` (`the SPIR-V is invalid: ...`) when: it is shorter
than the 5-word header or not whole words; the magic number is not `0x07230203` (little-endian);
the version is not 1.0 to 1.6; the id bound is not in 1..4194303; an instruction has 0 words or
ends after the module; an id operand of an instruction it knows (types, constants, variables,
functions, `OpLoad`, `OpStore`, `OpAccessChain`, decorations, names, `OpEntryPoint`) is 0 or not
below the bound, or the instruction is too short for its operands; the name of an `OpEntryPoint`
does not end. Instructions it does not know are only measured.

### `gpuVk.rangeFits(offset, count, size, unit)`

`rangeFits(offset: integer, count: integer, size: integer, unit: integer = 1): boolean`: whether `count`
items of `unit` bytes starting at byte `offset` lie inside `size` bytes. It cannot be fooled by huge
values, which `offset + count * unit <= size` can, because that sum wraps around.

### `class VkBackend`

The `webgpu.Backend` of one Vulkan instance and device. How it works:

- Vulkan's functions are looked up once (`vkGetInstanceProcAddr`, `vkGetDeviceProcAddr`) into
  tables of [`fnptr`s](low-level.md#function-pointers-fnptr); Vulkan's structs are `raw` types.
- Buffers live in memory the processor sees (written and read in place); textures in the GPU's
  own memory, filled through a staging buffer, and always in the `GENERAL` layout.
- `queue.submit` records one command buffer (a full memory barrier before each pass and
  copy), submits it and waits for its fence: when it returns, the GPU is done.
- The viewport is turned upside down, so clip space has y up, depth goes from 0 to 1 and texture
  row 0 is the top, as in WebGPU. `Mat4.perspective` (OpenGL's -1 to 1 depth) works, using half
  of the depth range.
- A pipeline's layout comes from its SPIR-V's `DescriptorSet` and `Binding` decorations.

Measured (a lit cube of 64 x 64, a pass and its submit): 0.35 ms on an Intel GPU (Windows),
0.18 ms on lavapipe (Linux, 12 cores).

See also: [internal.webgpu](internal-webgpu.md), [shaders](shaders.md),
[internal.gpuGl](internal-gpuGl.md).
