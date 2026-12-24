# BASIC-360 language reference

BASIC-360 is a compact interpreted language with Python-like indentation. It is not Python: there are no modules, classes, lists, dictionaries, exceptions, or imports.

## Variables, output, and input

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

## Controller input

Programs can poll controller 0 with button("A"). It returns True while that button is held. The same function returns analog values for button("LX"), button("LY"), button("RX"), button("RY"), button("LT"), and button("RT"). Stick values are approximately -1 to 1; trigger values are 0 to 1.

Supported digital names: A, B, X, Y, UP, DOWN, LEFT, RIGHT, START, BACK. Read input inside a loop and use sleep(16) to avoid a busy loop. The IDE's controller navigation remains separate from a running program.

```python
if button("A"):
    print("Jump!")
steer = button("LX")
```

## 3D boxes and collision

The 3D renderer is limited to axis-aligned squares and rectangles, represented in 3D as rectangular boxes (rectangular prisms). It does not draw arbitrary polygons, circles, imported meshes, or rotated objects. Visible boxes are wireframe; hitboxes are invisible. Positions are box centers and dimensions must be positive.

- visible(name, x, y, z, width, height, depth): create a visible box that also collides.
- hitbox(name, x, y, z, width, height, depth): create an invisible collision box.
- move(name, dx, dy, dz): move an object.
- remove(name): delete an object.
- collides(name_a, name_b): return True when their axis-aligned bounds overlap.

Collision reports overlap; it does not automatically block movement.

## Optional manual physics

Physics is opt-in. A program must call physics_enable() before creating physics bodies. The physics module should be allocated only when requested; text-only programs and programs using only ordinary 2D drawing or 3D boxes should not initialize or step it.

Physics uses ordinary position-and-velocity integration, not Verlet integration. Bodies have mass, velocity, gravity, and drag/resistance. A push changes velocity according to force divided by mass. Gravity accelerates airborne bodies; ground contact stops downward motion. Physics is never advanced automatically: programs must call physics_step(seconds) themselves.

Planned API:
- physics_enable(): initialize the optional physics world.
- physics_body2d(name, x, y, width, height, mass): create a 2D rectangle body.
- physics_body3d(name, x, y, z, width, height, depth, mass): create a 3D box body.
- physics_push(name, force_x, force_y, force_z): push a body.
- physics_ground(y): set the flat ground line/floor.
- physics_step(dt): manually advance by seconds.

The physics system is basic: gravity, velocity, drag, manual stepping, and a flat ground plane. Body-to-body response, slopes, rotation, joints, and continuous collision detection are not included.

## 2D drawing and utilities

- clear_screen(): clear 2D drawing commands and the 3D scene.
- rect(x, y, width, height): filled rectangle.
- line(x1, y1, x2, y2): line.
- circle(x, y, radius): outline circle.
- cube(size): compatibility helper that creates a visible 3D box.
- sleep(milliseconds): pause for 0 to 60000 ms.
- clear(): clear console output.
- pass: do nothing.

Comments begin with #. Use spaces for indentation. A safety limit stops runaway loops.
