# BASIC-360 language reference

BASIC-360 is a compact interpreted language with Python-like indentation. It is not Python: there are no modules, classes, lists, dictionaries, exceptions, or imports.

## IDE file management

The IDE saves \`.bas\` source files in \`Hdd1:\Basic360\`. Use F3 or Ctrl+O to open the file browser, F2 or Ctrl+S to save the current file, F4 for Save As, and Ctrl+N for a new unnamed source file. Save As accepts a simple filename and adds \`.bas\` when omitted.

## Values, output, and input

Numbers, quoted strings, booleans (True and False), and None are supported.

```python
lives = 3
player_name = "Player 1"
print("Hello, " + player_name)
name = input("Name? ")
```

## Decisions, loops, and operators

```python
if lives > 0:
    print("Keep playing")
else:
    print("Game over")

for i in range(10):
    print(i)
```

Arithmetic: + - * / %; comparisons: == != < > <= >=; logic: and or not. Parentheses group expressions. Plus joins strings. range(n) counts from zero to n-1.

## Xbox controller input

Use button(name) to poll controller 0 while a program is running. Digital names return 1 while held and 0 otherwise: A, B, X, Y, UP, DOWN, LEFT, RIGHT, START, BACK. Analog names return normalized values: LX, LY, RX, RY (approximately -1 to 1), and LT, RT (0 to 1).

```python
if button("A"):
    print("Jump!")
steer = button("LX")
```

Poll in a loop and sleep briefly (for example sleep(16)) to avoid a busy loop. The IDE's controller navigation is separate from a program's controller polling.

## 3D boxes and collision

The 3D renderer only draws axis-aligned square/rectangular box shapes (rectangular prisms) as wireframes. It does not draw arbitrary polygons, circles, imported meshes, or rotated objects. Visible boxes and invisible hitboxes both take part in AABB collision. Positions are box centers and dimensions must be positive.

- visible(name, x, y, z, width, height, depth): create a visible box.
- hitbox(name, x, y, z, width, height, depth): create an invisible collision box.
- move(name, dx, dy, dz): move an object.
- remove(name): delete an object.
- collides(name_a, name_b): return a boolean for AABB overlap.

Collision only reports overlap; it does not automatically stop movement.

## Optional manual physics for 2D and 3D

Physics is opt-in. Call physics_enable() before creating physics bodies. The physics implementation is part of the XEX, but its PhysicsWorld object is allocated only when that statement executes. Text-only programs and programs using only ordinary 2D drawing or ordinary 3D scene boxes do not allocate or step a physics world.

The same simple physics module supports both 2D rectangle bodies and 3D box bodies. It uses position-and-velocity integration, not Verlet integration. Bodies have mass, velocity, gravity, and fixed drag/resistance. physics_push() changes velocity according to force divided by mass. Airborne bodies accelerate under gravity. Ground contact clamps the body to the floor and cancels velocity into it. Physics is never automatic: your program must call physics_step(seconds).

- physics_enable(): lazily create the optional physics world.
- physics_body2d(name, x, y, width, height, mass): create a 2D rectangle body; x/y are its center.
- physics_body3d(name, x, y, z, width, height, depth, mass): create a visible 3D box body; x/y/z are its center.
- physics_push(name, force_x, force_y, force_z): apply a push. The Z component is ignored for 2D bodies.
- physics_ground(y): set the shared ground coordinate. In 2D it is a screen-space floor line (positive Y points down); in 3D it is the world-space floor height.
- physics_step(dt): manually advance by seconds. dt must be greater than 0 and at most 0.25.

```python
physics_enable()
physics_ground(220)
physics_body2d("crate", 80, 40, 24, 24, 2)
physics_push("crate", 30, 0, 0)

while True:
    physics_step(0.016)
    sleep(16)
```

2D physics bodies appear as filled rectangles in the preview; 3D physics bodies appear as wireframe boxes. The physics world has a 128-body limit. It currently has a flat ground plane and basic drag; it does not yet have body-to-body collision response, slopes, rotation, joints, or continuous collision detection.

## 2D drawing and utilities

- clear_screen(): clear 2D drawing commands, the 3D scene, and any active physics world.
- rect(x, y, width, height): filled rectangle.
- line(x1, y1, x2, y2): line.
- circle(x, y, radius): outline circle (2D preview only).
- cube(size): compatibility helper that creates a visible 3D box.
- sleep(milliseconds): pause for 0 to 60000 ms.
- clear(): clear console output.
- pass: do nothing.

Comments begin with #. Use spaces for indentation. A safety limit stops runaway loops.
