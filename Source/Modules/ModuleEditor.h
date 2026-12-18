#pragma once

#include "Module.h"
#include "Core/ToggleList.h"

class ModuleD3D12;
class ModuleExerciseHub;
class ModuleCamera;
class ImGuiPass;
class Clock;

/**
 * @brief Owns the Dear ImGui context and its Win32/DX12 backends, brackets the frame's UI, and hosts the views
 * (ImGui windows such as the log or the timers), and owns the main menu bar: the hub's "Exercises" menu followed
 * by its own "Views" menu.
 *
 * Must be registered after every module that draws ImGui or scene content: ImGui calls can be made
 * from any module's render() (the context is global), and the UI is recorded last so it ends up
 * on top of the scene. It must also be registered after ModuleD3D12, whose preRender() has to
 * wait on the fence and open the command list first.
 */
class ModuleEditor : public Module
{
public:

    /**
     * @param d3d12 Provides the device and the frame's command list.
     * @param exerciseHub Its "Exercises" menu is drawn in the main menu bar.
     * @param camera Its settings window is a view.
     * @param hWnd Window that feeds input to ImGui.
     * @param time Handed to the views that show or control the timers.
     */
    ModuleEditor(ModuleD3D12* d3d12, ModuleExerciseHub* exerciseHub, ModuleCamera* camera, HWND hWnd, Clock* time);
    ~ModuleEditor() override;

    /**
     * @brief Creates the ImGui context and its backends, and registers the views.
     * @return false if the pass can't be created.
     */
    bool init() override;

    /** @brief Applies pending enable/disable changes, then updates the enabled views. */
    void update(const FrameTime& time) override;

    /**
     * @brief Starts the ImGui frame. ImGui calls are only valid from here on: modules registered before the editor
     * must not make them in their own preRender(), since it runs earlier in the same phase. render() is fine for everyone.
     */
    void preRender() override;

    /** @brief Builds the "Views" menu and the enabled views, ends the ImGui frame and records its draw data into the frame's command list. */
    void render() override;

    void postRender() override;
    void resize(unsigned width, unsigned height) override;

    /** @brief Destroys the views, waits for the GPU and destroys the ImGui context and backends. */
    bool cleanUp() override;

private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleExerciseHub* exerciseHub = nullptr;
    ModuleCamera* camera = nullptr;
    HWND hWnd = nullptr;
    Clock* time = nullptr;

    std::unique_ptr<ImGuiPass> imguiPass;
    ToggleList<Module> views;
};
