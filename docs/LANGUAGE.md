# BASIC-360 language reference

BASIC-360 is a compact interpreted language with Python-like syntax and indentation. It is not Python: there are no modules, classes, lists, dictionaries, exceptions, or imports.

## Values and variables

Numbers, quoted strings, booleans (`True` and `False`), and `None` are supported.

```python
lives = 3
player = "Player 1"
```

## Output and input

```python
print("Score: " + player)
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

## Graphics

Graphics commands draw into the IDE's live preview. The preview is cleared at the start of each run.

- `clear_screen()`: clear the drawing.
- `rect(x, y, width, height)`: draw a filled rectangle.
- `line(x1, y1, x2, y2)`: draw a line.
- `circle(x, y, radius)`: draw an outline circle.
- `cube(size)`: show a rotating 3D wireframe cube; size is clamped to a small safe range.

The 2D preview uses a simple 320-by-260-style coordinate area. Shapes are currently drawn with built-in preview colors; there is no user-selectable color API yet.

```python
clear_screen()
rect(20, 20, 100, 60)
line(0, 0, 220, 160)
circle(160, 100, 35)
cube(1.0)
```

## Other built-ins

- `sleep(milliseconds)`: pause for 0 to 60000 milliseconds.
- `clear()`: clear console output.
- `pass`: do nothing.
- `range(number)`: use with `for`.

Comments begin with `#`. Use spaces for indentation. A safety limit stops runaway loops.