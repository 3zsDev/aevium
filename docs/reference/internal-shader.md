# internal.shader

> **In short.** What a [shader](shaders.md) needs besides `internal.vec` and `Math`: the texture
> type `Sampler2D` and `texture(s, uv)`, `discard()`, and `mix`, `fract`, `step`, `smoothstep`,
> `reflect`. In a `shader` function each becomes the GPU's own function; called by the program,
> each computes the same on the CPU, so a shader can be run and tested as ordinary code. Written
> in Aevium; works on every target.

**On this page**: [`Sampler2D`](#sampler2d) · [functions](#functions)

```aevium
import { vec2, vec3, vec4 } from internal.vec
import { sampler2d, texture, mix, fract, step, smoothstep, reflect } from internal.shader

const checker = sampler2d(2, 2, [vec4(1, 1, 1, 1), vec4(0, 0, 0, 1), vec4(0, 0, 0, 1), vec4(1, 1, 1, 1)])
print(texture(checker, vec2(0.25, 0.25)), texture(checker, vec2(0.75, 0.25)), texture(checker, vec2(1.25, 0.25)))
print(mix(10, 20, 0.25), fract(-1.25), step(0.5, 0.4), smoothstep(0.0, 1.0, 0.5), reflect(vec3(1, -1, 0), vec3(0, 1, 0)))
```

```text
(1.0, 1.0, 1.0, 1.0) (0.0, 0.0, 0.0, 1.0) (1.0, 1.0, 1.0, 1.0)
12.5 0.75 0.0 0.5 (1.0, 1.0, 0.0)
```

## `Sampler2D`

A texture that a shader reads, always a parameter of a shader stage (a uniform): on the GPU it
is the texture the program binds under that name. On the CPU it holds `width`, `height` and
`texels`, a `Vec4[]` of `width * height` colors, row by row, starting with the row at `v` 0 (the
bottom, as in OpenGL). `Sampler2D {}` has no texels.

## Functions

### `shader.sampler2d(width, height, texels)`

`sampler2d(width: integer, height: integer, texels: Vec4[]): Sampler2D`: a sampler for the CPU.
Not available in a shader (a shader gets its samplers as uniforms).

### `shader.texture(s, uv)`

`texture(s: Sampler2D, uv: Vec2): Vec4`: the color of `s` at `uv` (0 ... 1 across the texture).
On the GPU: GLSL's `texture`, WGSL's `textureSample` (in a vertex shader `textureSampleLevel`
with level 0), filtered and wrapped as the texture is set up. On the CPU: the nearest texel,
with coordinates outside 0 ... 1 repeating the texture; a sampler without texels gives
`Vec4 {}`.

### `shader.discard()`

`discard()`: the pixel being drawn is dropped (fragment shaders). On the CPU it stops with the
error `discard`, which `catch` sees.

### `shader.mix(a, b, t)`

`mix(a: number, b: number, t: number): number`: `a` when `t` is 0, `b` when `t` is 1, the
straight line between. For vectors, `a.lerp(b, t)` of `internal.vec` is the same (and becomes
`mix` on the GPU).

### `shader.fract(x)`

`fract(x: number): number`: `x - floor(x)`, from 0 up to 1, also for negative numbers.

### `shader.step(edge, x)`

`step(edge: number, x: number): number`: 0.0 when `x` is below `edge`, otherwise 1.0.

### `shader.smoothstep(edge0, edge1, x)`

`smoothstep(edge0: number, edge1: number, x: number): number`: 0 below `edge0`, 1 above `edge1`,
and a smooth curve (`t * t * (3 - 2 * t)`) between.

### `shader.reflect(i, n)`

`reflect(i: Vec3, n: Vec3): Vec3`: the direction `i` mirrored at a surface with the normal `n`
(of length 1): `i - n * 2 * dot(n, i)`.

See also: [shaders](shaders.md), [internal.vec](internal-vec.md).
