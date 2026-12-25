# internal.gpu3d

> **In short.** A small 3D layer on [internal.gpu](internal-gpu.md), for a small game: meshes
> (`cube`, `sphere`, `plane`, OBJ files), a `Camera`, `Material`s, one point `Light`, and a
> `Renderer` whose Phong shader draws a mesh where a model matrix puts it. Plain Aevium: it
> draws wherever a `gpu.Context` does (native OpenGL, WebGL 2 in a browser, an app's canvas);
> the meshes and OBJ reading work on every target.

```text
import * as gpuGl from internal.gpuGl
import * as gpu3d from internal.gpu3d
import * as image from internal.image
import * as fs from internal.fs
import { Mat4, vec3 } from internal.vec

const gl = gpuGl.headless(320, 240)
const r = new gpu3d.Renderer(gl)
const ball = r.upload(gpu3d.sphere(1.0))
const floor = r.upload(gpu3d.plane(10.0, 10.0))
r.begin(gpu3d.Camera { position: vec3(0.0, 0.5, 4.0) }, gpu3d.Light { position: vec3(4.0, 4.0, 4.0) })
r.draw(floor, Mat4.translate(vec3(0.0, -1.0, 0.0)), gpu3d.Material { color: vec3(0.5, 0.5, 0.5), specular: 0.0 })
r.draw(ball, Mat4.identity(), gpu3d.Material { color: vec3(0.9, 0.1, 0.1) })
fs.writeBytes("ball.png", image.encodePng(gpuGl.readImage(gl)))
```

## Meshes

### `class Mesh`

Triangles: `vertices` (`f32[]`, per vertex a position, a normal and a texture coordinate: 8
floats) and `indices` (`u32[]`, three per triangle). `m.add(position, normal, uv)` adds a vertex
and gives its index, `m.triangle(a, b, c)` a triangle (counterclockwise seen from outside),
`vertexCount()`, `triangleCount()`. `Mesh {}` is an empty one.

### `gpu3d.cube(size)`

`cube(size: number = 1.0): Mesh`: a cube of `size` around the origin, four vertices per face
(flat normals), each face showing the whole texture upright: 24 vertices, 12 triangles.

### `gpu3d.sphere(radius, segments, rings)`

`sphere(radius: number = 1.0, segments: integer = 24, rings: integer = 16): Mesh`: a sphere
around the origin, `segments` around and `rings` from top to bottom; u goes around, v from the
top (0) to the bottom (1).

### `gpu3d.plane(width, depth, repeat)`

`plane(width: number = 1.0, depth: number = 1.0, repeat: number = 1.0): Mesh`: a rectangle in
the x-z plane facing up, the texture `repeat` times over it (with a `REPEAT` texture).

### `gpu3d.parseObj(text)`

`parseObj(text: string): Mesh`: a mesh from a Wavefront OBJ file's text: `v`, `vt`, `vn` and
`f` lines (faces of three or more corners as `v`, `v/vt`, `v//vn` or `v/vt/vn`; negative numbers
count from the end; a face of more corners becomes a fan of triangles). Other lines (`o`, `g`,
`s`, `usemtl`, `mtllib`, comments) are skipped, so materials are not read. A corner without a
normal gets its face's (flat shading); v of a texture coordinate is turned, because OBJ's 0 is
the bottom of the picture. A mistake is a `gpu.GpuError` naming the line.

```aevium
import * as gpu3d from internal.gpu3d

const m = gpu3d.parseObj("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n")
print(m.vertexCount(), m.triangleCount(), m.indices)
try {
    gpu3d.parseObj("v 0 0 0\nf 1 2 3\n")
} catch (e) {
    print(e.message)
}
```

```text
4 2 [0, 1, 2, 0, 2, 3]
gpu: obj line 2: index 2 is outside the 1 given so far
```

(The file itself is read with `fs.readFile`, or built in with `embed("ship.obj")`.)

## The scene

### `class Camera`

`position` (default `(0, 0, 5)`), `target` (the origin), `up` (+y), `fov` (vertical, radians,
0.8), `near` (0.1), `far` (100). `view()` and `projection(aspect)` are its matrices;
`cam.orbit(yaw, pitch, distance)` puts it `distance` away from `target`, turned by `yaw` around
y and `pitch` up (a camera dragged around a model).

### `class Material`

`color` (`Vec3`, multiplied with the texture's colors; white), `texture` (`gpu.Texture || null`),
`ambient` (0.2: the light a side away from the light still gets), `specular` (0.35: how bright
the highlight is) and `shininess` (32: how small it is).

### `class Light`

A point light: `position` and `color` (white).

### `class Renderer`

`new gpu3d.Renderer(gl)` compiles the shader (per pixel: ambient, diffuse, a Phong highlight;
the texture times the material's color).

- `r.upload(mesh)`: the mesh in buffers of the GPU, with a vertex array: a `GpuMesh`;
  `r.free(m)` frees them.
- `r.begin(camera, light, sky)`: starts a frame: the drawing buffer cleared to `sky` (a dark
  blue), depth testing on, back faces culled, the camera and the light set.
- `r.draw(m, model, material)`: draws a mesh placed by the `model` matrix (normals turned by its
  inverse transpose, so a scaled mesh is lit right).

### `class GpuMesh`

A mesh on the GPU: `vertexArray`, `vertices`, `indices` (the buffers) and `count` (indices).

## What is missing

Several lights, shadows, normal maps, materials of OBJ files (`.mtl`), skinned meshes,
instancing of a mesh, frustum culling, a scene graph: a game builds what it needs on
`internal.gpu`.

See also: [internal.gpu](internal-gpu.md), [internal.vec](internal-vec.md),
`examples/web/cube` (the same lighting written with `internal.gpu` directly).
