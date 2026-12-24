# BASIC-360 3D renderer

The renderer is a small, separate module. Its geometry is intentionally restricted to axis-aligned squares and rectangles, represented in 3D as rectangular boxes (rectangular prisms). It draws wireframe edges only. There are no arbitrary meshes, polygons, circles, rotation, textures, or lighting.

## Source and ownership

- src/renderer.h declares the renderer API.
- src/renderer.cpp stores named scene boxes, draws their edges, and performs AABB collision tests.
- src/physics.h and src/physics.cpp implement optional manual physics for 2D rectangles and 3D boxes.
- The IDE owns the Direct3D device and passes it to Renderer3D::SetDevice(). The renderer does not create the device.

## Scene objects

Every scene object has a unique name, center position, positive dimensions, and a visibility flag. visible() creates a wireframe box; hitbox() creates an invisible collision-only box. Both participate in AABB collision. The renderer supports up to 128 scene objects.

Collision reports overlap only. It does not automatically stop, slide, or bounce objects.

## Optional physics

Physics is not initialized for ordinary programs. The physics code is linked into the XEX, but the interpreter allocates a PhysicsWorld object only after a program explicitly executes physics_enable(). The same physics module supports 2D rectangle bodies and 3D box bodies.

The integrator updates velocity from gravity, applies simple drag/resistance, then updates position. 2D gravity points down; 3D gravity points toward negative Y. physics_ground(y) sets the floor coordinate. Ground contact clamps a body and cancels velocity into the floor. The system uses ordinary position/velocity integration, not Verlet integration. No simulation occurs until the program calls physics_step(dt).

See LANGUAGE.md for the complete API and examples. Current limitations: no body-to-body collision response, slopes, rotation, joints, or imported meshes.
