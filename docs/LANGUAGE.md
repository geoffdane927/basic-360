# BASIC-360 language reference

BASIC-360 is a compact interpreted language with Python-like syntax and indentation. It is not Python: there are no modules, classes, lists, dictionaries, exceptions, or imports.

## Values and variables

Numbers, quoted strings, booleans (`True` and `False`), and `None` are supported.

```python
lives = 3
player_name = "Player 1"
```

## Output and input

```python
print("Score: " + player_name)
name = input("Name? ")
```

`input(prompt)` pauses for keyboard input. Assign its result to a variable.

## Decisions and loops

```python
if lives > 0:
    print("Keep playing")
else:
    print("Game over")

for i in range(10):
    print(i)

while lives > 0:
    lives = lives - 1
```

`range(n)` counts from zero to n-1.

## Operators

Arithmetic: `+ - * / %`; comparisons: `== != < > <= >=`; logic: `and or not`. Parentheses group expressions. Plus also joins strings.

## 3D objects and collisions

The scene is a collection of named axis-aligned boxes. Positions are each object's center. Width, height, and depth must be positive.

- `visible(name, x, y, z, width, height, depth)`: create a wireframe box that is also collidable.
- `hitbox(name, x, y, z, width, height, depth)`: create an invisible collision box.
- `move(name, dx, dy, dz)`: move an object by an offset.
- `remove(name)`: delete an object.
- `collides(name_a, name_b)`: expression returning `True` if the boxes overlap; usable in `if` and `while` conditions.

Names are strings. Object names must be unique. There is a 128-object scene limit. Visible objects and hitboxes both take part in collision checks. `clear_screen()` clears the scene as well as the 2D drawing layer.

```python
visible("player", 0, 0, 0, 1, 1, 1)
hitbox("wall", 3, 0, 0, 1, 3, 5)

step = 0
while step < 5:
    move("player", 1, 0, 0)
    if collides("player", "wall"):
        print("Collision!")
        step = 5
    else:
        step = step + 1
```

Collision uses axis-aligned bounding boxes (AABB). It is not mesh collision and does not automatically stop or bounce objects. The language does not yet have physics, gravity, rotation, velocity, or per-frame gamepad input.

## 2D graphics

- `clear_screen()`: clear 2D drawing commands and the 3D scene.
- `rect(x, y, width, height)`: filled rectangle.
- `line(x1, y1, x2, y2)`: line.
- `circle(x, y, radius)`: outline circle.
- `cube(size)`: compatibility helper that adds a visible box at the origin.

## Other built-ins

- `sleep(milliseconds)`: pause for 0 to 60000 milliseconds.
- `clear()`: clear console output.
- `pass`: do nothing.
- `range(number)`: use with `for`.

Comments begin with `#`. Use spaces for indentation. A safety limit stops runaway loops.