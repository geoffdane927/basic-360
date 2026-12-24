# BASIC-360

A compact Python-shaped language and graphical IDE for the Xbox 360, built as a native C++ XEX for the Xbox 360 XDK (Visual Studio 2010).

## IDE appearance\n\nThe IDE renders its interface text with the repository's `Montserrat-Regular.ttf`. A compact ASCII bitmap atlas is generated from the TTF during the Visual Studio pre-build step and embedded in the XEX, so the font does not need to be copied to the console. The build PC needs Python 3 and Pillow (`py -m pip install Pillow`).\n\n## IDE and input

- Direct3D 9 workspace with project pane, editor, preview, console, and quick reference.
- USB keyboard editing and Xbox controller panel navigation.
- Programs can poll controller 0 using button("A"), button("UP"), button("LX"), button("LT"), and the other documented digital/analog names. See docs/LANGUAGE.md.
- F1 toggles documentation; F5 runs the current program.

## 3D renderer

The 3D renderer is restricted to axis-aligned square/rectangular boxes (rectangular prisms). visible() creates a wireframe box; hitbox() creates an invisible collision box. Both use AABB collision. See docs/3D_RENDERER.md.

## Optional manual physics

Physics is opt-in: its code is linked into the XEX, but a PhysicsWorld object is allocated only after physics_enable() executes. It supports 2D rectangles and 3D boxes, gravity, velocity, drag/resistance, pushes, a flat ground plane, and explicit physics_step(dt) calls. It is not Verlet integration and is never advanced automatically. Text-only programs and programs that do not request physics do not allocate the physics world.

Example:

```python
physics_enable()
physics_ground(220)
physics_body2d("box", 80, 30, 20, 20, 1)
physics_push("box", 30, 0, 0)
while True:
    physics_step(0.016)
    sleep(16)
```

## Build status

Open Basic360.sln in Visual Studio 2010 with the Xbox 360 XDK. Select Release | Xbox 360; expected output is default.xex.

**This revision has not been compiled or tested on an Xbox 360.** The proprietary XDK is required. Controller polling, rendering, and physics behavior still need hardware verification.
