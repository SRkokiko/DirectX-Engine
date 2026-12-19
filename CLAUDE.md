# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Layout
- `Source/`: engine code, `Engine.sln`, `Engine.vcxproj` and `Source/3rdParty/`. Subfolders: `Modules/` (every `Module` subclass, incl. `ModuleInput`), `Passes/` (standalone render passes: `ImGuiPass`, `DebugDrawPass`), `Core/` (non-Module helpers: `Camera`, `Clock`, `Timer`, `LogBuffer`, `ToggleList`), `Views/` (ImGui views), `Exercises/` (one class per exercise), `Shaders/` (`.hlsl`). The vendored DirectXTK files (Keyboard, Mouse, GamePad, SimpleMath, ReadData.h) stay at the `Source/` root.
- Keep VS filters mirroring disk folders; include subfolder headers as `"Modules/X.h"` (`Source` is an include dir) and keep `.cpp` names unique (shared obj dir). Files inside a folder include their siblings without the prefix.
- `Game/`: runtime working directory (`WinPixEventRuntime.dll`, `Assets/`).
- `TODO.md`: planned structural improvements. Entries that come from a `TODO` comment name its file: remove the comment and the entry together when done.
- `.editorconfig`: 4-space indentation and a final newline for code and shaders; no tabs (except the VS-generated `Resource.h`). Line endings are mixed (mostly CRLF) and not enforced.

## Build & run
- Windows only, Visual Studio 2022 (toolset v143), C++20, x64 only. Solution: `Source/Engine.sln` (projects: `Engine`, `DirectXTex`; configs Debug|x64, Release|x64).
- Build: `msbuild Source\Engine.sln /p:Configuration=Debug /p:Platform=x64`
- Output: `Source/build/out/x64/<Config>/`, intermediates `Source/build/tmp/` (gitignored).
- Run with working directory `Game/` (set in Engine.vcxproj.user); assets go in `Game/Assets/`.
- No tests, lint, CMake or CI.
- Rebuilding DirectXTex modifies tracked binaries under `Source/3rdParty/DirectXTex/Bin/` (.lib/.dll files are intentionally tracked).

## Build gotchas
- `Source/Engine.vcxproj` lists every file explicitly: add new files by hand.
- `Source/Globals.h` is the PCH (created by `Globals.cpp`); new engine .cpp files must `#include "Globals.h"` first. Third-party-style files (SimpleMath.cpp, Passes/DebugDrawPass.cpp) are marked NotUsing.
- tinygltf is present in `3rdParty` and on the include path but not compiled yet.
- Debug defines `USE_PIX 1` enabling `BEGIN_EVENT/END_EVENT/SET_MARKER` macros (Globals.h); compiled out in Release.
- Don't edit vendored code: `Source/3rdParty/`, DirectXTK files (Keyboard, Mouse, GamePad, SimpleMath, ReadData.h), `par_shapes.h`, `debug_draw.hpp`.

## Architecture
- Entry: `wWinMain` in `Engine.cpp` creates global `Application* app`. Frames are driven by `WM_PAINT` -> `app->update()` (plain `GetMessage` loop, no idle pump yet). WndProc forwards to ImGui, then Keyboard/Mouse, and calls `Application::resize` (never with a zero size).
- `Application` owns the modules as `std::vector<std::unique_ptr<Module>>` (destroyed in reverse registration order) and a `Clock` (not a Module; passed by reference to the modules that need it). Registration order: `ModuleD3D12`, `ModuleInput`, `ModuleResources`, `ModuleShaderDescriptors`, `ModuleSampler`, `ModuleCamera`, `ModuleExerciseHub`, `ModuleDebugDraw`, `ModuleEditor` (ModuleEditor last so the UI draws on top). `init` in order, `cleanUp` reversed; per frame: `update(dt)` -> `preRender` -> `render` -> `postRender` across all modules. Modules get their dependencies through constructors, by reference (`ModuleD3D12&`), not through `app` getters; keep it that way.
- `ModuleD3D12` owns device, queue, swap chain, RTVs, per-frame allocators/command list and fence; `preRender` opens the frame and `postRender` submits and presents. `ModuleShaderDescriptors` is a shader-visible CBV/SRV/UAV heap with no slot freeing yet (exercises created/destroyed at runtime leak slots). `ModuleSampler` is a dynamic sampler heap. `ModuleResources` creates buffers and loads textures (DirectXTex).
- `ModuleExerciseHub` hosts the exercises (`Exercises/`) and `ModuleEditor` the views (`Views/`), each in a `ToggleList<T>` toggled from the main menu bar. All exercises draw into the one back buffer in registration order; they are created/destroyed in `update()`, never while the command list is open.
- `Module` is only for app-lifetime services. Exercises derive from `Exercise` (constructed from one `ExerciseContext`, `render(commandList)`, `drawGui()`) and views from `View` (`update`, `render`, `isOpen`); neither is a Module.
- Public APIs carry doc comments stating when calls and return values are valid; Debug builds check those preconditions with `assert(cond && "message")`. Runtime D3D12 failures are not asserts: check `FAILED`, log with `LOG_ERROR` and return false.
- `Globals.h`: `LOG(fmt, ...)`, `FRAMES_IN_FLIGHT = 2`, `alignUp`, common includes/namespaces.
- Shaders: `Source/Shaders/*.hlsl` are compiled at build time by `FxCompile` into `.cso` next to the exe and loaded with `DX::ReadData` (fails if the `.cso` isn't next to the exe or in the working directory). `DebugDrawPass` still compiles inline HLSL via `D3DCompile` (vs_5_0/ps_5_0) at runtime.
- Legacy name "EngineDX" still appears in code (e.g. `IDC_ENGINEDX`).
