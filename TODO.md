# TODO

Improvements to the engine's structure, code organization and habits, plus the TODOs left as comments in the code
(those entries name the file, so the comment and this list can be removed together).

## Now

Small, cheap tasks: they get harder the more code builds on top of them.

- [ ] **Raise the warning level to `/W4`** in `Engine.vcxproj`, and fix the warnings while the codebase is small. Leave `3rdParty` and the DirectXTK files out of it (or suppress them per file).
- [ ] **Move the vendored DirectXTK files** (Keyboard, Mouse, GamePad, SimpleMath, ReadData.h, PlatformHelpers.h) and `par_shapes.h` / `debug_draw.hpp`
  into `Source/3rdParty/`, so `Source/` only holds engine code. Update the include paths, the filters and `CLAUDE.md`.
- [ ] **Name every D3D12 object** (`SetName`) through a helper macro in `Globals.h` (e.g. `NAME_D3D12_OBJECT`), compiled out in Release. Makes PIX captures and debug layer messages readable.
- [ ] **Doc comments for `Passes/`**: `ImGuiPass` and `DebugDrawPass` have none, unlike the modules.
- [ ] **Free descriptor slots in `ModuleShaderDescriptors`.** Exercises created and destroyed at runtime leak slots today; this will matter as soon as textures or scenes load and unload
  (TODO in `Modules/ModuleShaderDescriptors.h`). Hand out slots as RAII handles that free themselves, only once the GPU is done with them, so nobody frees by hand.
- [ ] **One owner for per-frame GPU memory.** Before the exercises need per-draw constants, give one module the job of handing out per-frame upload memory,
  instead of each exercise or pass managing its own upload buffers and frames in flight (the `DebugDrawPass` bug below is what that leads to).
- [ ] **Per-module CPU timings**: time `update/preRender/render/postRender` per module in `Application` and show them in `ViewTimers`. `Clock` already has the pieces.
- [ ] **Fix the `DebugDrawPass` vertex buffers** (TODO in `Passes/DebugDrawPass.cpp`). One upload buffer per type is rewritten every frame while the GPU may still read it,
  and every batch is written at offset 0 because `memoryOffset` is never applied. Use one buffer per frame in flight, write at `memoryOffset`, offset the view's
  `BufferLocation`, and change the `freeSpace > count` check to `>=`.
- [ ] **Forward debug layer messages to `ViewLog`** (TODO in `Modules/ModuleD3D12.cpp`). They only reach the debugger output today; register
  `ID3D12InfoQueue1::RegisterMessageCallback` and route them to `LOG_WARN` / `LOG_ERROR`.
- [ ] **Fix the window size in `InitInstance`** (`Engine.cpp`). `SetWindowPos` gets `rect.left + rect.right` / `rect.top + rect.bottom` as width/height instead of
  `right - left` / `bottom - top`, so the window is too big on any monitor that isn't at (0, 0). It is also called twice with the same arguments.
- [ ] **Make a failed `Application::init` fail cleanly.** `InitInstance` deletes `app` without setting it to `nullptr` (WndProc checks `if (app)`), shows no error,
  and the destructor then calls `cleanUp()` on modules whose `init()` never ran. Only clean up the modules that were initialized, show a message box,
  and log which module failed (give `Module` a name, which the per-module timings need too).
- [ ] **Handle device removal.** `ModuleD3D12::postRender` ignores the `Present` result. On `DXGI_ERROR_DEVICE_REMOVED`/`RESET`, log `GetDeviceRemovedReason()`
  instead of carrying on with a dead device, and enable DRED (auto-breadcrumbs + page fault reporting) in Debug so a GPU crash says which command failed.
- [ ] **Remove the Win32 wizard leftovers in `Engine.cpp`** (TODO in `Engine.cpp`): the "Place code here" comment, the About dialog, `IDM_ABOUT`/`IDM_EXIT`
  and the accelerator table (the window has no menu, so the About dialog is only reachable through the Alt+? / Alt+/ accelerators
  and `IDM_EXIT` never fires), and the empty Alt+Enter branch.
- [ ] **Small `Globals.h` fixes:** make `FRAMES_IN_FLIGHT` a `constexpr` instead of a macro, and drop `imgui_internal.h` (nothing uses it).

## Later

Bigger changes: they need more engine features to exist first, or only pay off once the engine grows.

- [ ] **Render passes owned by one `ModuleRender`.** Start with plain pass classes whose `record(...)` takes exactly the inputs they need, so dependencies stay
  visible (same idea as constructor injection). Add a common pass interface only when passes need to be reordered or toggled at runtime.
- [ ] **Same ownership rule for every GPU resource kind.** As render targets and loaded meshes appear, give each kind of descriptor or buffer one owning module that hands out
  RAII handles, as with the shader descriptors, rather than raw slots or one-off resources created ad hoc.
- [ ] **Shared HLSL includes.** When shaders start sharing code, move it into `Shaders/*.hlsli` and keep each exercise's shaders as thin entry points.
- [ ] **Keep constructor injection when dependency lists grow.** `ModuleEditor` already takes 5 parameters and `ExerciseContext` keeps growing.
  When this gets long, group dependencies into small purpose-specific context structs (like `ExerciseContext`), **not** a global `app->getModuleX()` service locator
  (it hides dependencies and leaves an init order that only works by convention).
- [ ] **Command pattern for editor actions** (`ICommand { execute(); undo(); }` + a command queue/history). Plan for it as soon as the editor edits a scene, since retrofitting undo/redo is painful.
  The same idea covers input: `ModuleCamera` reads `Keyboard::Get()`/`Mouse::Get()` with hard-coded keys. When a second module needs input, have `ModuleInput`
  map keys to named actions (rebindable) and let modules query actions, so the Keyboard/Mouse singletons stay inside the input layer.
- [ ] **Asset pipeline split into importers.** When glTF (tinygltf is already in `3rdParty`) and more texture formats arrive, use one importer per format
  behind a common interface, plus a registry, instead of growing `ModuleResources`.
  `ModuleResources` also waits for the GPU (`flush()`) after every texture or buffer upload: batch the uploads of a load into one command list and one fence wait.
- [ ] **Shader hot reload (Debug only).** Watch `Shaders/`, recompile a changed `.hlsl` with DXC at runtime and rebuild the PSOs that use it, logging compile errors
  to `ViewLog` instead of failing. Build-time `FxCompile` stays the path for Release.
- [ ] **Serialization interface** (`ISerializable` / archive classes) once scenes or settings need saving. Decide JSON for editor data vs binary for runtime data early.
- [ ] **Scene / GameObject / Component model** when the exercises turn into actual content. Keep components out of `Module`, as is already done for Exercises and Views.
  Cache each node's world transform behind a dirty flag: recompute it (and its children's) only when a local transform changes, not every frame.
- [ ] **Thread pool / job system** for asset loading, when loading times start to matter.
- [ ] **Release-only startup config** (startup scene, etc.) in its own class, not inside `Application::init()`. Keep `Application` a thin loop.
- [ ] **Keep files small and `Globals.h` lean.** Split a file when it passes ~800-1000 lines or does more than one thing, and don't let `Globals.h` collect unrelated
  constants and helpers (particle limits, random helpers, shader loading). Put them in the module that owns them.
- [ ] **Idle message pump.** Frames are driven by `WM_PAINT` with a plain `GetMessage` loop; switch to a `PeekMessage` loop when continuous rendering is needed.
- [ ] **Fixed timestep for the simulation.** `Clock` only gives a variable `dt`, so physics, particles or animation would behave differently at different frame rates.
  Before the first real simulation code, add a fixed-step update driven by an accumulator (`Clock::STEP_DT` already exists), and keep the variable `dt`/`realDt`
  for rendering and editor tools. Interpolate between the last two simulation states when rendering if the stepping shows.
- [ ] **Render the exercises into an offscreen texture** shown with `ImGui::Image` in one window (TODO in `Modules/ModuleExerciseHub.h`). Needs a render target + SRV
  and resize handling; the hub would then own the depth buffer (sized to that texture) and the one in `ModuleD3D12` would move there.
- [ ] **Camera focus on the selection** (TODO in `Modules/ModuleCamera.h`): "F" frames a fixed point and radius; use the selected object's bounds once there is selection.
- [ ] **Test two-step buffer loading in `DebugDrawPass`** (TODO in `Passes/DebugDrawPass.cpp`): upload heap + copy to a default heap on the graphics queue, and check UMA/NUMA behaviour.

## Keep doing

What the engine already does well; don't lose it as it grows.

- Real folders on disk, with VS filters mirroring them.
- `std::unique_ptr` ownership of modules, destroyed in reverse registration order.
- Dependencies through constructors, by reference, not global getters.
- No new singletons: the global `app` is only touched by `Engine.cpp` (WndProc and the loop); keep it that way.
- `Module` only for app-lifetime services; transient things (Exercises, Views) are their own types.
- Shared services (`ModuleEditor`, `ModuleDebugDraw`) instead of each exercise owning its own copy.
- `update(const FrameTime&)` and `resize()` in the `Module` interface.
- Doc comments stating when calls and return values are valid, checked with `assert` in Debug builds.
- Explicit `FAILED` checks that log and return false (they also work in Release, unlike a `__debugbreak` macro).
- Small, descriptive commits.
