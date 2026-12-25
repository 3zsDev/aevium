# internal.gpuGl

> **In short.** The OpenGL driver of [internal.gpu](internal-gpu.md), for native programs:
> `gpuGl.headless(width, height)` makes a `gpu.Context` of OpenGL 3.3 core that draws without a
> window (WGL on Windows, EGL on Linux). Native code and the x86 target only: it calls C (on the interpreter, in
> JavaScript and WebAssembly its C functions are error E0913). The x86 target's own backends run it
> without a C compiler: Windows 32- and 64-bit (opengl32.dll), Linux 32- and 64-bit (libEGL, as dynamic programs).

```text
import * as gpu from internal.gpu
import * as gpuGl from internal.gpuGl

if (gpuGl.available()) {
    const gl = gpuGl.headless(320, 240)
    print(gl.getString(gpu.RENDERER), gl.getString(gpu.VERSION))
    gl.destroy()
}
```

```text
Intel(R) Graphics 3.3.0 - Build 32.0.101.6790
llvmpipe (LLVM 19.1.7, 256 bits) 4.5 (Core Profile) Mesa 25.0.7-2+deb13u1
```

(the first line on a Windows laptop, the second on a Linux server without a GPU.)

### `gpuGl.headless(width, height)`

`headless(width: integer, height: integer): gpu.Context`: a new context whose drawing buffer
(what `bindFramebuffer(FRAMEBUFFER, null)` binds) is `width` x `height` (at least 1 x 1), with
the viewport over all of it. A `GpuError` when this machine cannot make an OpenGL 3.3 core
context: no driver, an old driver, no display for EGL.

### `gpuGl.open(width, height)`

`open(width: integer, height: integer): GlDriver`: the driver of such a context, without the
`gpu.Context` around it (an app's `<canvas>` gets one this way).

### `gpuGl.available()`

`available(): boolean`: whether a context can be made here (it makes one of 1 x 1 and frees
it): a test that needs OpenGL can skip.

### `gpuGl.readImage(gl, width, height)`

`readImage(gl: gpu.Context, width: integer = -1, height: integer = -1): image.Image`: what `gl`
drew, as an [internal.image](internal-image.md) picture the right way up: the drawing buffer,
or `width` x `height` of the framebuffer that is bound. `image.encodePng(gpuGl.readImage(gl))`
gives the bytes of a PNG file.

### `class GlDriver`

The `gpu.Driver` of one OpenGL context. How it works:

- **Windows**: a hidden window of the system's `STATIC` class carries a pixel format; a first
  context finds `wglCreateContextAttribsARB`, which makes the 3.3 core one. OpenGL's functions
  come from `wglGetProcAddress`, and from `opengl32.dll` itself for the old ones.
- **Linux**: EGL (`libEGL.so.1`) on Mesa's surfaceless platform (no X server or Wayland needed;
  where EGL lacks it, the default display), desktop OpenGL (`EGL_OPENGL_API`), made current
  without a surface, or with a 1 x 1 pbuffer where that is not possible. Mesa's llvmpipe draws on
  a server without a GPU.
- Every context draws into a framebuffer of its own (a color and a depth-stencil renderbuffer):
  the drawing buffer. Nothing appears on a screen; `readPixels`, `readRgba` and `readArgb`
  read it. A default vertex array stands for WebGL's (core OpenGL has none).
- OpenGL's functions are looked up once, by name, into a table of `fnptr`s
  ([function pointers](low-level.md#function-pointers-fnptr)); a missing one is a `GpuError`
  naming it.
- Several contexts may live side by side: each call makes its own context current first. All
  calls of a context must come from the thread that made it.

See also: [internal.gpu](internal-gpu.md), [C libraries](low-level.md#c-libraries-extern-library-function).
