# BASIC-360 3D renderer module

The renderer is intentionally separate from the IDE and interpreter.

## Source files

- `src/renderer.h` declares the small public interface.
- `src/renderer.cpp` owns the scene-object list, draws visible boxes, and performs collision tests.
- `src/interpreter.cpp` translates BASIC commands into calls to the renderer through callbacks.
- `src/main.cpp` connects the renderer to the Direct3D device and gives it the preview viewport.

`Renderer3D` does not create or own the Direct3D device. The IDE creates the device and passes it to `SetDevice()`. The renderer stores scene objects and draws them when `Draw(viewport)` is called.

## Object model

Each object has:

- a unique string name;
- a center position (`x`, `y`, `z`);
- positive dimensions (`width`, `height`, `depth`);
- a visibility flag.

A visible object is drawn as a wireframe box. A hitbox object is not drawn. Both object types participate in collision checks.

## Collision

Collision is an axis-aligned bounding-box (AABB) overlap test. For each axis, the distance between the two centers is compared with half the sum of their dimensions. The objects collide only when their bounds overlap on all three axes.

This is deliberately not a physics solver. It reports overlap but does not automatically block movement, apply gravity, bounce, or calculate forces. Your program decides what to do:

```python
move("player", 1, 0, 0)
if collides("player", "wall"):
    print("Blocked!")
```

## Limits and future extensions

The scene currently supports 128 objects. Visible geometry is limited to wireframe boxes; there are no imported meshes, textures, materials, lighting, object rotation, camera controls, or automatic physics. The simple design leaves room to add those later without putting rendering code into the BASIC interpreter.