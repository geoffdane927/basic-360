# BASIC-360 language reference

BASIC-360 is a small interpreted language with Python-like spelling and indentation. It is not Python and does not implement modules, classes, lists, dictionaries, exceptions, or imports.

## Values and variables
Numbers, quoted strings, booleans (True and False), and None are supported.
```python
lives = 3
player = "Player 1"
```

## Output and input
```python
print("Score: " + player)
name = input("Name? ")
```
input(prompt) pauses for keyboard input. Assign its result to a variable.

## Decisions
```python
if lives > 0:
    print("Keep playing")
else:
    print("Game over")
```

## Loops
```python
for i in range(10):
    print(i)

while lives > 0:
    lives = lives - 1
```
range(n) counts from zero to n-1.

## Operators
Arithmetic: + - * / %; comparisons: == != < > <= >=; logic: and or not. Parentheses group expressions. Plus also joins strings.

## Built-ins
- print(expression): display a value.
- input(prompt): read keyboard input; assign the returned value to a variable.
- sleep(milliseconds): pause for 0 to 60000 milliseconds.
- clear(): clear the output screen.
- pass: do nothing.
- range(number): use with for.

Comments begin with #. Use spaces for indentation. A safety limit stops runaway loops.
