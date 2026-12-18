#include "Globals.h"
#include "ModuleEditor.h"

#include "Passes/ImGuiPass.h"
#include "ModuleD3D12.h"
#include "ModuleExerciseHub.h"
#include "Views/View.h"
#include "Views/ViewAbout.h"
#include "Views/ViewCamera.h"
#include "Views/ViewImGuiDemo.h"
#include "Views/ViewExerciseControls.h"
#include "Views/ViewLog.h"
#include "Views/ViewTimers.h"

#include "imgui.h"

ModuleEditor::ModuleEditor(ModuleD3D12* d3d12, ModuleExerciseHub* exerciseHub, ModuleCamera* camera, HWND hWnd, Clock* time) : d3d12(d3d12), exerciseHub(exerciseHub), camera(camera), hWnd(hWnd), time(time), views(d3d12)
{
    assert(d3d12 && exerciseHub && camera && hWnd && time);
}

ModuleEditor::~ModuleEditor() = default;

bool ModuleEditor::init()
{
    imguiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    views.add("Exercise controls", [this]() -> std::unique_ptr<View> { return std::make_unique<ViewExerciseControls>(exerciseHub->getExercises()); }, true);
    views.add("Camera", [this]() -> std::unique_ptr<View> { return std::make_unique<ViewCamera>(camera); }, true);
    views.add("ImGui demo", []() -> std::unique_ptr<View> { return std::make_unique<ViewImGuiDemo>(); });
    views.add("Timers", [this]() -> std::unique_ptr<View> { return std::make_unique<ViewTimers>(time); }, true);
    views.add("Log", []() -> std::unique_ptr<View> { return std::make_unique<ViewLog>(); });
    views.add("About", []() -> std::unique_ptr<View> { return std::make_unique<ViewAbout>(); });
    return true;
}

void ModuleEditor::update(const FrameTime& time)
{
    views.sync();
    views.forEach([&time](View& view) { view.update(time); });
}

void ModuleEditor::preRender()
{
    // Once per frame, after ModuleD3D12::preRender() waited on the fence and before any ImGui call
    imguiPass->startFrame();
}

void ModuleEditor::render()
{
    if (ImGui::BeginMainMenuBar())
    {
        exerciseHub->getExercises().drawMenu("Exercises");
        views.drawMenu("Views");
        ImGui::EndMainMenuBar();
    }

    views.forEach([](View& view) { view.render(); });

    // A view closed with its X button: clear the flag so sync() destroys it and the menu check mark goes away
    views.disableWhere([](const View& view)
    {
        return !view.isOpen();
    });

    // Registered last, so every module's ImGui calls and draws are already recorded.
    // The list is still open: ModuleD3D12::postRender() closes it
    imguiPass->record(d3d12->getCommandList());
}

bool ModuleEditor::cleanUp()
{
    // Views may use ImGui in their cleanUp, so they go before the backends
    views.destroyAll();

    // The backends own GPU resources (font texture, PSO), so make sure none are in flight
    d3d12->flush();

    imguiPass.reset();
    return true;
}
