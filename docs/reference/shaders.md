# Shaders: `shader vertex function`, `shader fragment function`

> **In short.** A GPU shader is an Aevium function: `shader vertex function` and `shader
> fragment function` are the two stages, `shader function` a helper they call. They use numbers,
> booleans, the `internal.vec` types with their operators and methods, `value class` types,
> fixed-size arrays, `Math` and `internal.shader` (`texture`, `discard`, `mix`, ...).
> `shaderSource(f, "glsl330")` gives the stage as GLSL (also `"glsl300es"` for WebGL2 and
> `"wgsl"` for WebGPU), made while compiling; `shaderBinary(f, "spirv")` gives Vulkan's SPIR-V.
> `shader compute(64) function` computes with storage arrays (WGSL and SPIR-V). The same
> functions also run on the CPU like any other function, for tests and debugging.

**On this page**

- [A first shader](#a-first-shader)
- [Stages, inputs and uniforms](#stages-inputs-and-uniforms)
- [What a shader can use](#what-a-shader-can-use)
- [Getting the code for the GPU](#getting-the-code-for-the-gpu)
- [The names in the generated code](#the-names-in-the-generated-code)
- [Running a shader on the CPU](#running-a-shader-on-the-cpu)
- [CPU and GPU differ in](#cpu-and-gpu-differ-in)
- [Compute shaders](#compute-shaders)
- [Targets](#targets)
- [What is missing](#what-is-missing)
- [Common mistakes](#common-mistakes)

## A first shader

```aevium
import { Vec3, Vec4, Mat4, vec4 } from internal.vec

value class Scene {
    declare {
        mvp: Mat4
        color: Vec3
    }
}

shader vertex function flatVs(position: Vec3, uniform scene: Scene): Vec4 => scene.mvp.transform(position.extend(1.0))

shader fragment function flatFs(uniform scene: Scene): Vec4 => scene.color.extend(1.0)

print(shaderSource(flatVs, "glsl330"))
print(shaderSource(flatFs, "glsl300es"))
```

```text
#version 330 core
// shader vertex function flatVs: made by av from Aevium.

struct Scene {
    mat4 mvp;
    vec3 color;
};

uniform Scene scene;
layout(location = 0) in vec3 a_position;

vec4 flatVs(vec3 position, Scene scene) {
    return scene.mvp * vec4(position, 1.0);
}

void main() {
    gl_Position = flatVs(a_position, scene);
}

#version 300 es
precision highp float;
precision highp int;
// shader fragment function flatFs: made by av from Aevium.

struct Scene {
    mat4 mvp;
    vec3 color;
};

uniform Scene scene;
layout(location = 0) out vec4 o_color;

vec4 flatFs(Scene scene) {
    return vec4(scene.color, 1.0);
}

void main() {
    o_color = flatFs(scene);
}

```

The text is a `string` like any other: pass it to the GPU library (`internal.gpu`), write it to
a file, or look at it. The functions keep their names, so the GLSL reads like the Aevium.

## Stages, inputs and uniforms

A **vertex shader** runs once per vertex and says where it lands on the screen; a **fragment
shader** runs once per pixel and gives its color.

- `shader vertex function`: its parameters are the vertex's **inputs** (the attributes of the
  vertex buffer, location 0, 1, 2, ... in the order written; a `value class` parameter gives
  one location per field). It returns a `Vec4` (the clip-space position), or a `value class`
  type with a field `position: Vec4` and other fields of numbers and vectors, which go to the
  fragment shader.
- `shader fragment function`: its parameters are what the vertex shader passed, matched by
  field name (usually the vertex shader's result type itself). Its `position` field is the
  pixel's window position. It returns a `Vec4` (the color), another number or vector, a
  `value class` type of those (one output per field), or nothing.
- `uniform` before a parameter makes it a **uniform**: the same value for the whole draw call
  (matrices, light, time, ...), set by the program. A `Sampler2D` parameter is always a uniform.
  `uniform` is only for the parameters of the two stages (E0995).
- `shader function`: a helper. Any other function of the program can be called from a shader too
  (it is checked where the shader uses it); `shader` makes the check happen even before
  anything uses it.

`shader`, `vertex`, `fragment` and `uniform` are words only in these places; elsewhere they are
ordinary names.

```aevium
import { Vec2, Vec3, Vec4, Mat4, vec4 } from internal.vec
import { Sampler2D, texture } from internal.shader

value class Varyings {
    declare {
        position: Vec4
        uv: Vec2
        shade: number
    }
}

shader vertex function spriteVs(corner: Vec2, uv: Vec2, uniform mvp: Mat4, uniform time: number): Varyings {
    const p = mvp.transform(vec4(corner.x, corner.y, 0, 1))
    return Varyings { position: p, uv: uv, shade: Math.sin(time) * 0.5 + 0.5 }
}

shader fragment function spriteFs(v: Varyings, uniform atlas: Sampler2D): Vec4 {
    const c = texture(atlas, v.uv)
    return vec4(c.x * v.shade, c.y * v.shade, c.z * v.shade, c.w)
}

print(shaderSource(spriteVs, "glsl330"))
print(shaderSource(spriteFs, "glsl330"))
```

```text
#version 330 core
// shader vertex function spriteVs: made by av from Aevium.

struct Varyings {
    vec4 position;
    vec2 uv;
    float shade;
};

uniform mat4 mvp;
uniform float time;
layout(location = 0) in vec2 a_corner;
layout(location = 1) in vec2 a_uv;
out vec2 v_uv;
out float v_shade;

Varyings spriteVs(vec2 corner, vec2 uv, mat4 mvp, float time) {
    vec4 p = mvp * vec4(corner.x, corner.y, 0.0, 1.0);
    return Varyings(p, uv, sin(time) * 0.5 + 0.5);
}

void main() {
    Varyings av_out = spriteVs(a_corner, a_uv, mvp, time);
    gl_Position = av_out.position;
    v_uv = av_out.uv;
    v_shade = av_out.shade;
}

#version 330 core
// shader fragment function spriteFs: made by av from Aevium.

struct Varyings {
    vec4 position;
    vec2 uv;
    float shade;
};

uniform sampler2D atlas;
in vec2 v_uv;
in float v_shade;
layout(location = 0) out vec4 o_color;

vec4 spriteFs(Varyings v, sampler2D atlas) {
    vec4 c = texture(atlas, v.uv);
    return vec4(c.x * v.shade, c.y * v.shade, c.z * v.shade, c.w);
}

void main() {
    o_color = spriteFs(Varyings(gl_FragCoord, v_uv, v_shade), atlas);
}

```

## What a shader can use

| In a shader | On the GPU |
|---|---|
| `number`, `f32` | a 32-bit float (`float`, `f32`) |
| `integer`, `i32`, `u32`, `boolean` | a 32-bit `int`, `uint`, `bool` |
| `Vec2`, `Vec3`, `Vec4`, `Mat3`, `Mat4` (`internal.vec`) | `vec2` ... `mat4` |
| `value class` types of these | a `struct` |
| fixed-size arrays `T[N]` (as locals with all elements written, parameters, results, uniforms) | arrays |
| `Sampler2D` (`internal.shader`), as a parameter | `sampler2D` (WGSL: a texture and a sampler) |
| `const`, `let`, assignments, `+=` ..., `if` / `else`, `if` as a value, `?:`, blocks | the same |
| `for (const i of a..b)`, `for (const x of array)`, `for (;;)` with one variable, `while`, `do ... while`, `break`, `continue` | loops |
| calls of other functions, methods of `value class` types, default and named arguments | functions |
| top-level `const`s made of literals and operators | their value |

The `internal.vec` operators and methods become the GPU's own: `a + b`, `a - b`, `-a`, `v * k`,
`v / k`, `m * n` and `m.transform(v)` (`m * v`), `a.mul(b)` (`a * b`), `dot`, `cross`, `length`,
`lengthSquared`, `normalized` (`normalize`), `distance`, `lerp` (`mix`), `extend(w)`
(`vec4(v, w)`), `xyz()`, `get(i)`, `perpendicular`, `angle`, `==`; for matrices `transformPoint`,
`transformDirection`, `column(i)`, `get(row, col)`, `transposed` (`transpose`), `determinant`,
the fields `c0` ... (`m[0]` ...), `Mat4.identity()`, `Mat3.fromMat4(m)`. `Math`: `sin`, `cos`,
`tan`, `asin`, `acos`, `atan`, `atan2`, `exp`, `log`, `log2`, `log10`, `sqrt`, `cbrt`, `pow`,
`abs`, `sign`, `floor`, `ceil`, `round`, `trunc`, `min`, `max`, `clamp`, `hypot`, the hyperbolic
functions, `PI`, `TAU`, `E`; the built-ins `abs`, `min`, `max`, `sqrt`, `floor`, `ceil`, `round`,
`pow` and the conversions `float(x)`, `integer(x)`, `f32(x)`, `i32(x)`, `u32(x)`.
[`internal.shader`](internal-shader.md) adds `texture`, `discard`, `mix`, `fract`, `step`,
`smoothstep` and `reflect`.

Everything else is an error that points at the first thing the GPU cannot do, also inside a
function the shader calls (E0990): text, `print`, `null`, lambdas, objects (`class`
types, E0991), arrays that can grow (E0991), maps, `switch`, `try`, a variable of the program,
and a function that calls itself (E0992), since GPUs have no call stack.

```aevium
import { Vec3, Vec4, vec3, vec4 } from internal.vec
import { smoothstep } from internal.shader

const RINGS = 4.0

value class Light {
    declare {
        dir: Vec3
        power: number = 1.0
    }

    function amount(n: Vec3): number => Math.max(n.dot(self.dir), 0.0) * self.power
}

shader fragment function ringsFs(normal: Vec3, uniform lights: Light[2]): Vec4 {
    let total = 0.0
    for (const l of lights) {
        total += l.amount(normal.normalized())
    }
    const band = if (total > 0.5) { 1.0 } else { smoothstep(0.0, 0.5, total) }
    const t = Math.floor(band * RINGS) / RINGS
    return vec3(t, t, t).extend(1.0)
}

print(shaderSource(ringsFs, "glsl330"))
```

```text
#version 330 core
// shader fragment function ringsFs: made by av from Aevium.

struct Light {
    vec3 dir;
    float power;
};

uniform Light lights[2];
in vec3 v_normal;
layout(location = 0) out vec4 o_color;

float Light_amount(Light self_, vec3 n) {
    return max(dot(n, self_.dir), 0.0) * self_.power;
}

vec4 ringsFs(vec3 normal, Light lights[2]) {
    float total = 0.0;
    for (int av_i1 = 0; av_i1 < 2; av_i1 += 1) {
        Light l = lights[av_i1];
        total += Light_amount(l, normalize(normal));
    }
    float band = total > 0.5 ? 1.0 : smoothstep(0.0, 0.5, total);
    float t = floor(band * 4.0) / 4.0;
    return vec4(vec3(t, t, t), 1.0);
}

void main() {
    o_color = ringsFs(v_normal, lights);
}

```

## Getting the code for the GPU

`shaderSource(f, language)` gives the code of the stage `f` (a `shader vertex` or `shader
fragment` function) as a `string`; `shaderBinary(f, "spirv")` gives a `u8[]`. Both are worked
out while compiling: the program holds the result, as if it were written out (`comptime const`
around them is allowed and changes nothing).

| Language | For |
|---|---|
| `"glsl330"` | OpenGL 3.3 core (`#version 330 core`) |
| `"glsl300es"` | OpenGL ES 3.0 and WebGL2 (`#version 300 es`, `highp`) |
| `"wgsl"` | WebGPU |
| `"spirv"` (`shaderBinary`) | Vulkan |

The first argument must be a stage (a `shader function` helper is not one) and the second one of
these names, written out (E0994).

```aevium
import { Vec4, vec4 } from internal.vec

shader fragment function redFs(): Vec4 => vec4(1, 0, 0, 1)

print(shaderSource(redFs, "wgsl"))
const spirv: u8[] = shaderBinary(redFs, "spirv")
print(spirv.length > 20, spirv[0], spirv[1], spirv[2], spirv[3])
```

```text
// shader fragment function redFs: made by av from Aevium.

fn redFs() -> vec4<f32> {
    return vec4<f32>(1.0, 0.0, 0.0, 1.0);
}

@fragment
fn main() -> @location(0) vec4<f32> {
    return redFs();
}

true 3 2 35 7
```

## The names in the generated code

This is what a GPU library sets and reads by name:

| | GLSL | WGSL / SPIR-V |
|---|---|---|
| entry point | `main` | `main` |
| a uniform `scene: Scene` | `uniform Scene scene;`, set field by field: `"scene.mvp"` | `@group(g) @binding(n)` (SPIR-V: `DescriptorSet` g, `Binding` n): g is 0 in a vertex stage and 1 in a fragment stage, n counts the `uniform` parameters in order (a sampler counts two) |
| a uniform `tex: Sampler2D` | `uniform sampler2D tex;` | the texture at binding n, its sampler `tex_sampler` at n + 1 |
| vertex input `position` (or a field of an input struct) | `layout(location = n) in ... a_position` | `@location(n)` |
| from the vertex to the fragment shader, field `normal` | `out` / `in ... v_normal` (whole numbers `flat`) | `@location(n)`, n counting the fields without `position` |
| fragment output | `layout(location = 0) out vec4 o_color` (a struct: `o_<field>` at 0, 1, ...) | `@location(n)` |

Uniform structs are plain GLSL uniforms (not uniform blocks), so WebGL2's `uniform*` calls set
them. Since the program sets a uniform by its name, a uniform and the fields of its type must
have names that GLSL and WGSL take as they are: not one of their words (`texture`, `input`,
`sample`, ...) nor a name starting with `a_`, `v_`, `o_` or `av_` (E0993). Other names (locals,
functions) are renamed when needed, with a `_` at the end. GLSL connects the two stages by the
names `v_<field>`, WGSL and SPIR-V by the locations, so a fragment shader takes the vertex
shader's result type (or the same fields in the same order). In WGSL and SPIR-V a uniform is a uniform buffer laid out as WGSL's rules say (a `Vec3`
takes 16 bytes; an array element at least 16).

## Running a shader on the CPU

A shader function is an ordinary function: the program can call it with ordinary values, on
every target. A `Sampler2D` made with `sampler2d(width, height, texels)` holds its texels, and
`discard()` stops with the error `discard`, which `catch` sees. This is how a shader is tested
without a GPU.

```aevium
import { Vec2, Vec4, vec2, vec4 } from internal.vec
import { Sampler2D, sampler2d, texture, discard } from internal.shader

shader fragment function cutoutFs(uv: Vec2, uniform tex: Sampler2D, uniform alphaLimit: number): Vec4 {
    const c = texture(tex, uv)
    if (c.w < alphaLimit) {
        discard()
    }
    return c
}

const tex = sampler2d(2, 1, [vec4(1, 0, 0, 1), vec4(0, 0, 1, 0)])
print(cutoutFs(vec2(0.25, 0.5), tex, 0.5))
try {
    cutoutFs(vec2(0.75, 0.5), tex, 0.5)
} catch (e) {
    print("no pixel:", e)
}
```

```text
(1.0, 0.0, 0.0, 1.0)
no pixel: Error { message: "discard" }
```

## CPU and GPU differ in

- **Number width.** `number` is 64 bits on the CPU and 32 on the GPU; results agree to about six
  digits. `integer` is 32 bits on the GPU.
- **`normalized()` of a zero vector** stays zero on the CPU; on the GPU it is undefined (usually
  NaN).
- **`texture`** on the CPU takes the nearest texel and repeats outside 0 ... 1; on the GPU it
  samples as the texture's settings say (filtering, wrapping).
- **`%` on numbers** keeps the sign of the left side everywhere (written out as `a - b * trunc(a
  / b)` in GLSL, whose `mod` does something else).

## Compute shaders

`shader compute(64) function` is a stage that computes instead of drawing: it runs once per
*invocation*, in workgroups of 64 (`compute(8, 8)` for two dimensions; 64 when no size is
written). Its parameters are:

- whole numbers (`integer` or `u32`, up to three): the invocation's global id, x then y then z;
- arrays without a size (`data: number[]`, `ps: Particle[]`): **storage arrays**, read and
  written, of numbers, vectors or `value class` types; `data.length` is their length;
- `uniform` parameters, as in the other stages.

It gives back nothing: it writes its results into its storage arrays. On the CPU it is an
ordinary function, called once per id:

```aevium
shader compute(64) function square(i: integer, data: number[]) {
    if (i < data.length) {
        data[i] = data[i] * data[i]
    }
}

const xs = [1.0, 2.0, 3.0]
for (const i of 0..xs.length) { square(i, xs) }
print(xs)
print(shaderSource(square, "wgsl"))
```

```text
[1.0, 4.0, 9.0]
// shader compute function square: made by av from Aevium.

@group(0) @binding(0) var<storage, read_write> data: array<f32>;

fn square(i: i32) {
    if (i < i32(arrayLength(&data))) {
        data[i] = data[i] * data[i];
    }
}

@compute @workgroup_size(64, 1, 1)
fn main(@builtin(global_invocation_id) av_id: vec3<u32>) {
    square(i32(av_id.x));
}

```

Storage arrays and uniforms are bind group 0, numbered in the order of the parameters. A
storage array holds its elements laid out by WGSL's storage rules (std430: a `Vec3` starts at a
multiple of 16, a struct at a multiple of its largest field); `number[]` is a plain array of
32-bit floats. A storage array can only be used in the compute function itself (indexed, written,
`length`): not passed to another function, nor looped over with `for (... of ...)` (loop over
`0..data.length`). Compute shaders are written as WGSL and SPIR-V (`shaderSource(f, "wgsl")`,
`shaderBinary(f, "spirv")`); OpenGL 3.3 and WebGL 2 have none (E0994 for the GLSL languages).
[internal.webgpu](internal-webgpu.md) runs them: a `ComputePipeline`, a bind group with the
buffers, `pass.dispatchWorkgroups((n + 63) / 64)`.

## Targets

The functions compile and run on every target like any other code. `shaderSource` and
`shaderBinary` are worked out by the compiler, so they need nothing from the target either.
The GLSL is checked by compiling it with the GPU driver (`internal.gpu`), and the SPIR-V by
loading it into Vulkan ([internal.gpuVk](internal-gpuVk.md): an Intel driver on Windows, Mesa's
lavapipe on Linux) and drawing or computing with it against the CPU run. The WGSL has not been
tried in a browser or checked by a WGSL validator.

## What is missing

- geometry and tessellation stages; textures, atomic operations and workgroup memory in compute shaders;
- textures other than `Sampler2D` (cube maps, arrays, 3D, depth comparison), and `texture`
  with a level or a gradient;
- fixed-size arrays of vectors or objects as fields of `value class` types: such a field holds only
  numbers or booleans. Pass such an array as a parameter of its own (`uniform lights: Light[4]`);
- `switch`, and a range with `step` in a `for`;
- swizzles other than `xyz()` (write `vec2(v.x, v.y)`);
- `Quat` (pass `q.toMat4()`), `Mat4.inverse()` and the `Mat4.translate` / `rotate` / ...
  constructors (make the matrices in the program and pass them as uniforms).

## Common mistakes

**Text or objects in a shader.** The error points at the first thing the GPU cannot do, and the
note at the shader that reaches it:

```aevium fails
import { Vec4, vec4 } from internal.vec

function boost(x: number): number {
    print("boosting")
    return x * 2.0
}

shader fragment function fs(uniform level: number): Vec4 => vec4(boost(level), 0, 0, 1)
```

```text
error[E0990]: `print` cannot run on the GPU
  --> main.av:4:5
   |
 4 |     print("boosting")
   |     ^^^^^^^^^^^^^^^^^ not available in a shader function
   |
   = note: a shader function may use numbers, booleans, `internal.vec` vectors and matrices, `value class` types and fixed-size arrays of these, `Math` functions, `internal.shader`, and other functions that do the same
   = note: called from the shader function `fs` at main.av:8:66
```

**A vertex shader without a position.** Its result needs `position: Vec4`:

```aevium fails
import { Vec3, Vec4 } from internal.vec

value class Varyings { declare { normal: Vec3 } }

shader vertex function vs(p: Vec3, n: Vec3): Varyings => Varyings { normal: n }
```

```text
error[E0993]: a vertex shader's result needs a field `position: Vec4`
  --> main.av:5:46
   |
 5 | shader vertex function vs(p: Vec3, n: Vec3): Varyings => Varyings { normal: n }
   |                                              ^^^^^^^^ no field `position`
   |
   = note: `position` is where the vertex lands on the screen (in clip space: `projection * view * model` times the point); the other fields go to the fragment shader
   = help: add `position: Vec4` to the type, or return just a `Vec4`
```

**An array that can grow.** Shaders take fixed-size arrays:

```aevium fails
shader function sum(xs: number[]): number {
    let s = 0.0
    for (const x of xs) {
        s += x
    }
    return s
}
```

```text
error[E0991]: `number[]` has no size the GPU knows
  --> main.av:1:21
   |
 1 | shader function sum(xs: number[]): number {
   |                     ^^ an array whose length can change
   |
   = help: use a fixed-size array: `number[4]`, `Vec3[LIGHTS]`
```

See also: [internal.shader](internal-shader.md), [internal.vec](internal-vec.md),
[value types](value-types.md), [compile time](compile-time.md).
