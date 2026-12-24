# BASIC-360

A lightweight Python-shaped BASIC interpreter and full-screen text editor for Xbox 360.

This repository targets the Xbox 360 XDK (Visual Studio 2010 / Xbox 360 SDK). It is a native C++ XEX application: no Python runtime, scripting VM, or external assets are required.

## Language

```python
name = input("What is your name? ")
print("Hello, " + name)

count = 0
while count < 5:
    print(count)
    count = count + 1

if count == 5:
    print("Done!")
```

The interpreter is intentionally small and beginner-friendly: numbers, strings, variables, arithmetic, comparisons, print, input, if/else, while, for ... in range(...), sleep, clear, and comments. It uses Python-like indentation and syntax, but has a tiny BASIC-style built-in library rather than Python's runtime or standard library.

## Build

Open Basic360.sln in Visual Studio 2010 with the Xbox 360 XDK installed. Select Release | Xbox 360 and build. The output is default.xex.

The XEX uses a Direct3D 9 text interface with a Nano-inspired editor, status bar, output view, and help screen. Keyboard events are read through the Xbox 360 XDK XInput keystroke API. The exact USB-keyboard behavior still needs to be verified on the target console and XDK; this is not yet hardware-tested.

## Editor keys

- F5: run the current program
- F2: save
- F3: open file
- Ctrl+S: save
- Ctrl+O: open
- Ctrl+N: new file
- Ctrl+Q: quit
- F1: help
- Esc: return from run/output view

Programs are stored in the title's writable content area under game:\ where supported; the file browser also supports mounted Hdd1:\ and Usb0:\ roots.

## Notes

This is a native Xbox 360 title, not a Linux terminal application. The interface is drawn with Direct3D 9 and uses XDK font rendering. This repository has not been compiled or tested against a local Xbox 360 XDK installation; the proprietary XDK is required to produce default.xex, and a hosted GitHub runner cannot be assumed to have it. Verify keyboard input on hardware before relying on it.
