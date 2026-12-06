# DirectX Engine

A small DirectX 12 rendering engine with an ImGui-based editor, written in C++20 for Visual Studio 2022.
Assignment 1 for the UPC Master: Advanced Programming for AAA Video Games.

GitHub: https://github.com/SRkokiko/DirectX-Engine

Author: Pau Bermudez Valle

## How to use

Run `DirectXEngine/DirectXEngine.exe` (keep the `.cso` files, the `.dll` and the `Assets` folder next to it).
The texture `Assets/Textures/dog.dds` (with mipmaps) is loaded at start and shown on a quad at the world origin,
together with a grid and the XYZ axes.

### Camera (Unity-like)

| Input | Action |
|---|---|
| Right mouse button (hold) | Free look |
| Right mouse button + `W` `A` `S` `D` | Fly forward / left / back / right |
| Right mouse button + `Q` / `E` | Fly down / up |
| `Shift` (hold) | Doubles the movement speed |
| Mouse wheel | Zoom in / out (dolly along the view direction) |
| `Alt` + Left mouse button (drag) | Orbit around the origin |
| `F` | Focus the camera on the geometry at the origin |

Clicks that start over an ImGui window are ignored by the camera.

### Editor windows

Windows can be opened and closed from the main menu bar (`Exercises` and `Views` menus).

- **Exercise 4: Samplers**: changes how the texture is sampled. The four combinations asked by the assignment are:

  | Combination | Filter | Address mode |
  |---|---|---|
  | Wrap with Bilinear | `Linear` | `Wrap` |
  | Clamp with Bilinear | `Linear` | `Clamp` |
  | Wrap with Point | `Point` | `Wrap` |
  | Clamp with Point | `Point` | `Clamp` |

  `Linear` also blends between mipmap levels, so shrinking the quad (`Quad scale` below 1) shows the mipmaps working, while `Point` shows hard
  jumps between levels. `UV range` pushes the UVs outside [0, 1] so the address modes become visible.
- **Camera**: `Show grid` and `Show axes` checkboxes, background colour, field of view, near/far planes, speeds and a pose reset.
- **Timers**: `FPS` and the frame time graph, plus the other engine timers.

## Additional functionality

- Exercises 1 to 3 of the course (clear, triangle, 3D triangle) are still in the `Exercises` menu. Only Exercise 4 is enabled at start.
- `Timers` view: play / stop / step of the simulation clock, FPS cap, frame time graph, dt, frame count and engine init time.
- `Log` view (engine console), `About` view (engine info and third-party libraries) and the `ImGui demo`.
- Extra sampler options: `Anisotropic` filter and `Mirror` / `Border` address modes.
- Camera settings view: vertical and horizontal FOV, near/far planes, movement, sprint, wheel and rotation speeds, and the background colour.
- Debug builds label resources and mark events for PIX (`WinPixEventRuntime`). The markers are compiled out in Release.

## Notes for the teachers

- **Modules.** `Application` owns a list of `Module`s and runs `update`, `preRender`, `render` and `postRender` on all of them every frame.
  Registration order: `ModuleD3D12`, `ModuleInput`, `ModuleResources`, `ModuleShaderDescriptors`, `ModuleSampler`, `ModuleCamera`,
  `ModuleExerciseHub`, `ModuleDebugDraw`, `ModuleEditor`. Modules get their dependencies through their constructors, not through global getters.
- **Exercise hub.** `ModuleExerciseHub` hosts the course exercises (`Source/Exercises/`, one class per exercise). It binds the back buffer and the
  depth buffer and draws every enabled exercise in order. The textured quad of this assignment is `Exercise4`, enabled by default.
  Exercises are created and destroyed from the `Exercises` menu (`Core/ToggleList`) between frames, never while the command list is open.
- **Editor and ImGui.** `ModuleEditor` owns `ImGuiPass`, the main menu bar and the views (`Source/Views/`: Camera, Timers, Log, About, ...).
  A view is a small class that draws one ImGui window; the `Views` menu creates and destroys them.
- **Debug draw.** `ModuleDebugDraw` owns `DebugDrawPass` and renders everything emitted with the `dd::` functions during the frame.
  `ModuleCamera` emits the grid and the axes; the `Show grid` / `Show axes` options only switch those calls on and off.
- **Camera.** `ModuleCamera` owns the camera and reads the keyboard and mouse state each frame (DirectX Tool Kit `Keyboard` / `Mouse`).
  It ignores the mouse and the keys when ImGui wants them.
- **Descriptors and samplers.** `ModuleShaderDescriptors` is the shader-visible SRV heap and `ModuleSampler` holds one prebuilt sampler per
  filter / address mode pair, so switching sampler at runtime is just selecting another descriptor.
- **Shaders.** HLSL files in `Source/Shaders/` are compiled at build time into `.cso` files, which must stay next to the executable.
- **Window layout.** The ImGui windows have default positions and sizes for the first run. The viewer then stores your layout in an `imgui.ini`
  in its working directory.

## Building from source

Visual Studio 2022 (toolset v143), Windows, x64.
Open `Source/Engine.sln`, choose `Release | x64` and build. The output is `Source/build/out/x64/Release/DirectXEngine.exe`.

## Licence

MIT, see `LICENCE.md`. Third-party licences are in the `Licences` folder.
