# BASIC-360

A small Python-shaped BASIC language and graphical IDE for the Xbox 360.

BASIC-360 is a native C++ XEX targeting the Xbox 360 XDK (Visual Studio 2010 / Xbox 360 SDK). It does not embed Python or require external runtime assets.

## IDE

The interface is a Direct3D 9 desktop-style workspace:
- **Project pane** on the left, with project/workspace focus.
- **Code editor** in the center. Type with a connected USB keyboard; automatic indentation is applied after a line ending in `:`.
- **Graphics preview** on the right/bottom. Programs can draw simple 2D primitives and a rotating 3D wireframe cube.
- **Documentation popup** on the right/top. It can remain open while you edit; F1 or controller X toggles it.
- **Console** at the bottom of the editor area.

The UI is navigable with an Xbox 360 controller while the keyboard remains the code-entry device. D-pad and shoulder buttons move focus; A activates the focused pane; B closes the documentation popup or returns from preview mode; X toggles docs; Y toggles the console.

## Controller and keyboard

| Input | Action |
|---|---|
| USB keyboard | Type and edit source |
| F1 | Toggle documentation popup |
| F2 / Ctrl+S | Save |
| F3 / Ctrl+O | Load current file |
| Ctrl+N | New source file |
| F5 | Run program |
| Ctrl+Q | Quit |
| Esc | Return from preview/run mode |
| D-pad | Navigate editor caret / move panel focus |
| LB / RB | Cycle project, editor, graphics, and console focus |
| A | Activate focused pane |
| B | Close docs / return |
| X | Toggle docs |
| Y | Toggle console |

The current project pane is a UI scaffold with the active source file and example entry shown; a full multi-file browser and Save As dialog are not implemented yet. Save/load currently use `Hdd1:\Basic360\untitled.bas`.

## Language

```python
name = input("What is your name? ")
print("Hello, " + name)

for i in range(5):
    print(i)

clear_screen()
rect(10, 10, 80, 40)
line(0, 0, 120, 80)
circle(160, 80, 25)
cube(1.2)
```

Supported core features include numbers, strings, booleans, variables, arithmetic, comparisons, `print`, `input`, `if/else`, `while`, `for ... in range(...)`, `sleep`, `clear`, comments, and the graphics commands documented in [docs/LANGUAGE.md](docs/LANGUAGE.md).

## Build and status

Open `Basic360.sln` in Visual Studio 2010 with the Xbox 360 XDK installed. Select `Release | Xbox 360` and build; the expected output is `default.xex`.

**This revision has not been compiled or tested on an Xbox 360.** The proprietary XDK is required to produce the XEX, and a hosted GitHub runner cannot be assumed to have it. The XDK keystroke path is used for keyboard input, but actual USB-keyboard behavior must be verified on console hardware. Controller navigation uses the XInput gamepad state API.

This is an early IDE implementation: the graphics preview currently supports simple immediate-mode shapes and a rotating wireframe cube, not a full 3D engine, model loader, or scene editor.