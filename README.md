# BASIC-360

A small Python-shaped BASIC language and graphical IDE for the Xbox 360, with a modular 3D scene renderer and simple collision system.

BASIC-360 is a native C++ XEX targeting the Xbox 360 XDK (Visual Studio 2010 / Xbox 360 SDK). It does not embed Python or require external runtime assets.

## IDE

- Direct3D 9 graphical workspace with project pane, editor, graphics preview, console, and floating documentation.
- Type code with a USB keyboard; navigate panels with an Xbox 360 controller.
- F1 toggles the documentation popup; F5 runs the current program.
- The graphics preview hosts immediate 2D drawing and a separate 3D renderer module.

## 3D scene API

The renderer internals are explained in [docs/3D_RENDERER.md](docs/3D_RENDERER.md).

The 3D system is deliberately small: objects are named boxes. `visible()` creates a wireframe object that is drawn and participates in collision. `hitbox()` creates an invisible collision box. Both use the same axis-aligned bounding-box (AABB) collision system.

```python
# Create a visible player and an invisible wall
visible("player", 0, 0, 0, 1, 1, 1)
hitbox("wall", 3, 0, 0, 1, 3, 5)

step = 0
while step < 5:
    move("player", 1, 0, 0)
    if collides("player", "wall"):
        print("You hit the wall!")
        step = 5
    else:
        print("Still moving")
        step = step + 1
```

| Command | What it does |
|---|---|
| `visible(name, x, y, z, width, height, depth)` | Create a visible wireframe box with a hitbox. |
| `hitbox(name, x, y, z, width, height, depth)` | Create a collision-only box, not drawn. |
| `move(name, dx, dy, dz)` | Move an existing object by an offset. |
| `remove(name)` | Remove an object from the scene. |
| `collides(name_a, name_b)` | Return True when the two box bounds overlap. Use in `if` / `while`. |

Positions are object centers; dimensions must be positive. Objects can be moved whether visible or invisible. The scene supports up to 128 objects. Collision is an AABB overlap test, not mesh or physics simulation: there is no gravity, velocity, friction, rotation, or response/impulse solver yet. The renderer currently draws visible objects as wireframe boxes.

`cube(size)` remains as a small compatibility helper that creates a visible box at the origin. `clear_screen()` clears both the 2D drawing commands and the 3D scene.

## 2D drawing

- `clear_screen()`
- `rect(x, y, width, height)`
- `line(x1, y1, x2, y2)`
- `circle(x, y, radius)`

## Language

```python
name = input("What is your name? ")
print("Hello, " + name)
for i in range(5):
    print(i)
```

The language also supports variables, numbers, strings, booleans, arithmetic, comparisons, `print`, `input`, `if/else`, `while`, `for ... in range(...)`, `sleep`, `clear`, and comments.

## Build and status

Open `Basic360.sln` in Visual Studio 2010 with the Xbox 360 XDK installed. Select `Release | Xbox 360` and build; the expected output is `default.xex`.

**This revision has not been compiled or tested on an Xbox 360.** The proprietary XDK is required to build it. Keyboard input and the renderer's hardware behavior still need verification on a real console. The implementation is an early 3D game-programming foundation, not a full engine.