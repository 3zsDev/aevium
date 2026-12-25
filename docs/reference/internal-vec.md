# internal.vec

> **In short.** Vectors, matrices and quaternions for games and graphics: `Vec2`, `Vec3`,
> `Vec4`, `Mat3`, `Mat4` and `Quat`, with operators (`a + b`, `v * 2.0`, `m * n`, `==`), `dot`,
> `cross`, `length`, `normalized`, `lerp`, `distance`, and the matrices a 3D scene needs
> (`Mat4.translate`, `Mat4.rotate`, `Mat4.perspective`, `Mat4.lookAt`, ...). Written in Aevium;
> works on every target, including freestanding programs (it imports nothing).

**On this page**: [vectors](#vectors) · [matrices](#matrices) · [`Mat4`](#mat4) ·
[`Mat3`](#mat3) · [quaternions](#quat) · [making values](#making-values) ·
[conventions](#conventions) · [why `number` fields](#why-number-fields)

```aevium
import { Mat4, vec3, radians } from internal.vec

const model = Mat4.translate(vec3(0, 0, -5)) * Mat4.rotate(radians(90), vec3(0, 1, 0))
const camera = Mat4.lookAt(vec3(0, 2, 0), vec3(0, 0, -5), vec3(0, 1, 0))
const projection = Mat4.perspective(radians(60), 16.0 / 9.0, 0.1, 100.0)
const mvp = projection * camera * model
print(model.transformPoint(vec3(1, 0, 0)), mvp.transformPoint(vec3(0, 0, 0)))
```

```text
(0.0, 0.0, -6.0) (0.0, 0.0, 0.9648)
```

All six types are [`value class`](value-types.md) types: a value is copied whenever it is
assigned or passed, `==` compares the fields, and in native code an array of them holds the values
themselves, side by side (a `Vec3[]` of a million points is one block of 24 MB). Each prints
itself with `toString()`, rounded to 4 digits after the point.

## Vectors

`Vec2 { x, y }`, `Vec3 { x, y, z }` and `Vec4 { x, y, z, w }`: every field is a `number` and
defaults to `0.0`, so `Vec3 {}` is the zero vector and `Vec3 { y: 1 }` points up.

| Written | Gives | Notes |
|---|---|---|
| `a + b`, `a - b`, `-a` | a vector | component by component |
| `a * k`, `a / k` | a vector | `k` a number; write the vector first (`2.0 * a` is an error) |
| `a == b`, `a != b` | `boolean` | exact; use `a.near(b, tolerance)` after arithmetic |
| `a.mul(b)` | a vector | component by component (`*` is taken by the number) |
| `a.dot(b)` | `number` | |
| `a.cross(b)` | `Vec3`, or a `number` for `Vec2` | `Vec2`: the z of the 3D cross product |
| `a.length()`, `a.lengthSquared()` | `number` | |
| `a.normalized()` | a vector | length 1, same direction; a zero vector stays zero |
| `a.distance(b)` | `number` | |
| `a.lerp(b, t)` | a vector | `t` of the way from `a` to `b` |
| `a.near(b, tolerance)` | `boolean` | every component differs by at most `tolerance` |
| `v2.perpendicular()`, `v2.angle()` | `Vec2`, `number` | `Vec2` only: a quarter turn counterclockwise; the direction in radians |
| `v3.extend(w)` | `Vec4` | `Vec3` only: `w` 1 for a point, 0 for a direction |
| `v4.xyz()`, `v4.get(i)` | `Vec3`, `number` | `Vec4` only |

```aevium
import { Vec3, vec2, vec3 } from internal.vec

const a = vec3(1, 2, 3)
const b = vec3(4, 5, 6)
print(a + b, a * 2.0, -a, a == vec3(1, 2, 3))
print(a.dot(b), a.cross(b), vec3(3, 4, 0).length(), vec3(0, 0, 5).normalized())
print(a.lerp(b, 0.5), vec2(1, 0).cross(vec2(0, 1)), vec2(1, 2).perpendicular())

const points: Vec3[] = [Vec3 {}, vec3(1, 1, 1)]
for (ref p of points) {
    p.y += 10.0                     // changes the elements in place
}
print(points)
```

```text
(5.0, 7.0, 9.0) (2.0, 4.0, 6.0) (-1.0, -2.0, -3.0) true
32.0 (-3.0, 6.0, -3.0) 5.0 (0.0, 0.0, 1.0)
(2.5, 3.5, 4.5) 1.0 (-2.0, 1.0)
[(0.0, 10.0, 0.0), (1.0, 11.0, 1.0)]
```

## Matrices

A matrix is stored as its columns (`c0`, `c1`, ...), each a vector, the way OpenGL, Vulkan and
WebGPU expect it. `Mat4 {}` and `Mat3 {}` are the identity. `a * b` is the matrix that applies
`b` first, then `a`: a model is placed with `translate * rotate * scale`, and a point goes to the
screen with `projection * view * model`.

### `Mat4`

| Written | Gives |
|---|---|
| `a * b` | `Mat4`: `b` first, then `a` |
| `m.transform(v4)` | `Vec4`: `m` times the vector |
| `m.transformPoint(p)` | `Vec3`: the point moved (`w` 1), divided by `w` after a projection |
| `m.transformDirection(d)` | `Vec3`: the direction turned and scaled, not moved (`w` 0) |
| `m.get(row, col)`, `m.row(i)`, `m.column(i)` | `number`, `Vec4`, `Vec4` (from 0) |
| `m.transposed()`, `m.determinant()` | `Mat4`, `number` |
| `m.inverse()` | `Mat4 \|\| null`: `null` when there is no inverse |
| `m.near(o, tolerance)` | `boolean` |
| `m.toArray()`, `Mat4.fromArray(a)` | the 16 numbers column by column (for the GPU) and back |
| `Mat4.identity()` | the same as `Mat4 {}` |
| `Mat4.translate(v)` | a move by the `Vec3` `v` |
| `Mat4.scale(v)` | a scale by `v.x`, `v.y`, `v.z` |
| `Mat4.rotate(angle, axis)` | a turn by `angle` radians around `axis` (counterclockwise when the axis points at you) |
| `Mat4.perspective(fovY, aspect, near, far)` | a perspective projection: `fovY` in radians, `aspect` width / height, `near` and `far` above 0 |
| `Mat4.ortho(left, right, bottom, top, near, far)` | an orthographic projection of that box |
| `Mat4.lookAt(eye, target, up)` | a camera at `eye` looking at `target` |

```aevium
import { Mat4, vec3, radians } from internal.vec

const t = Mat4.translate(vec3(1, 2, 3))
const r = Mat4.rotate(radians(90), vec3(0, 0, 1))
print(t)
print((t * r).transformPoint(vec3(1, 0, 0)), (r * t).transformPoint(vec3(1, 0, 0)))
const m = t * r * Mat4.scale(vec3(2, 2, 2))
print(m.inverse()!.transformPoint(m.transformPoint(vec3(7, -3, 2))), Mat4.scale(vec3(1, 0, 1)).inverse())
const screen = Mat4.ortho(0, 800, 600, 0, -1, 1)
print(screen.transformPoint(vec3(400, 300, 0)), screen.transformPoint(vec3(800, 0, 0)))
```

```text
[1.0 0.0 0.0 1.0 | 0.0 1.0 0.0 2.0 | 0.0 0.0 1.0 3.0 | 0.0 0.0 0.0 1.0]
(1.0, 3.0, 3.0) (-2.0, 2.0, 3.0)
(7.0, -3.0, 2.0) null
(0.0, 0.0, 0.0) (1.0, 1.0, 0.0)
```

### `Mat3`

The same methods for 3x3 matrices (`transform` takes a `Vec3`), plus 2D transforms: a `Mat3` is
also a whole 2D transform, with `Mat3.translate(v)`, `Mat3.rotate(angle)` and `Mat3.scale(v)`
taking a `Vec2`, and `m.transformPoint(p)` / `m.transformDirection(d)` working on a `Vec2`.
`Mat3.fromMat4(m)` is the top-left part of a `Mat4` (its rotation and scale).

```aevium
import { Mat3, vec2, radians } from internal.vec

const turn = Mat3.rotate(radians(90))
print(turn, turn.transformPoint(vec2(1, 0)))
print((Mat3.translate(vec2(10, 0)) * turn).transformPoint(vec2(1, 0)), Mat3.scale(vec2(2, 3)).determinant())
```

```text
[0.0 -1.0 0.0 | 1.0 0.0 0.0 | 0.0 0.0 1.0] (0.0, 1.0)
(10.0, 1.0) 6.0
```

## `Quat`

A rotation as a quaternion: `Quat {}` (or `Quat.identity()`) is no rotation,
`Quat.axisAngle(axis, angle)` a turn around an axis. `a * b` turns by `b` first, then by `a`;
`q.rotate(v)` turns a `Vec3`; `q.slerp(o, t)` blends two rotations at an even speed (what three
separate angles cannot do smoothly); `q.toMat4()` gives the same rotation as a matrix. Also
`dot`, `length`, `normalized`, `conjugate` (the opposite rotation) and `near`.

```aevium
import { Quat, vec3, radians } from internal.vec

const q = Quat.axisAngle(vec3(0, 0, 1), radians(90))
print(q, q.rotate(vec3(1, 0, 0)), (q * q).rotate(vec3(1, 0, 0)))
print(Quat {}.slerp(q, 0.5).rotate(vec3(1, 0, 0)), q.toMat4().transformPoint(vec3(1, 0, 0)))
```

```text
Quat(0.0, 0.0, 0.7071, 0.7071) (0.0, 1.0, 0.0) (-1.0, 0.0, 0.0)
(0.7071, 0.7071, 0.0) (0.0, 1.0, 0.0)
```

## Making values

A field literal works for every type (`Vec3 { x: 1, y: 2, z: 3 }`, `Mat4 { c3: ... }`); these
functions are shorter.

### `vec.vec2(x, y)`, `vec.vec3(x, y, z)`, `vec.vec4(x, y, z, w)`

`vec2(x: number, y: number): Vec2`, and the same with three and four numbers. Whole numbers are
accepted: `vec3(1, 2, 3)`.

### `vec.radians(degrees)`

`radians(degrees: number): number`: an angle in degrees as radians, which every function here
takes: `radians(180)` is `Math.PI`.

## Conventions

- Column-major storage, column vectors: `m * v`, never `v * m`. `toArray()` gives the order a
  GPU expects.
- Right-handed coordinates, as OpenGL: x to the right, y up, and the camera of `lookAt` looks
  down -z. `perspective` and `ortho` map depth to -1 ... 1 (OpenGL); for Direct3D, Vulkan or
  WebGPU (depth 0 ... 1), use
  `Mat4.translate(vec3(0, 0, 0.5)) * Mat4.scale(vec3(1, 1, 0.5)) * projection`.
- Angles in radians, counterclockwise when the axis points at you.
- `==` is exact. After `sin`, `cos` or a division, compare with `near(other, 1e-9)`.

## Why `number` fields

The fields are `number` (64-bit), not `f32`, because every Aevium target computes `number` the
same way and literals, `Math` and the operators need no conversions: `v * 2.0` works as written.
A GPU usually wants 32-bit floats: convert when uploading (`toArray()` and then `f32(x)` into a
`f32[]`). The price is memory: a `Vec3` is 24 bytes instead of 12.

## Targets

Every target, including freestanding programs. Results agree to the last digit except after
`sin`, `cos`, `tan`, `acos` and `atan2`, which may differ in the last digit between targets;
`toString()` rounds to 4 digits, so printed values agree.

See also: [value types](value-types.md), [operators of your own](objects-and-define.md#operators-of-your-own-operator),
[Math](internal-math.md).
