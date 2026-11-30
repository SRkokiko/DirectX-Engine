#include "Globals.h"
#include "ModuleEditor.h"

#include "Passes/ImGuiPass.h"
#include "ModuleD3D12.h"
#include "ModuleExerciseHub.h"
#include "Views/View.h"
#include "Views/ViewAbout.h"
#include "Views/ViewImGuiDemo.h"
#include "Views/ViewLog.h"
#include "Views/ViewTimers.h"

#include "imgui.h"

ModuleEditor::ModuleEditor(ModuleD3D12* d3d12, ModuleExerciseHub* exerciseHub, HWND hWnd, Clock* time) : d3d12(d3d12), exerciseHub(exerciseHub), hWnd(hWnd), time(time), views(d3d12)
{
}

ModuleEditor::~ModuleEditor()
{
    delete imguiPass;
}

bool ModuleEditor::init()
{
    imguiPass = new ImGuiPass(d3d12->getDevice(), hWnd);

    views.add("ImGui demo", []() -> Module* { return new ViewImGuiDemo(); });
    views.add("Timers", [this]() -> Module* { return new ViewTimers(time); });
    views.add("Log", []() -> Module* { return new ViewLog(); });
    views.add("About", []() -> Module* { return new ViewAbout(); });
    return true;
}

void ModuleEditor::update(float dt)
{
    views.sync();
    views.forEach([dt](Module& module) { module.update(dt); });
}

void ModuleEditor::preRender()
{
    // Once per frame, after ModuleD3D12::preRender() waited on the fence and before any ImGui call
    imguiPass->startFrame();
    views.forEach([](Module& module) { module.preRender(); });
}

void ModuleEditor::render()
{
    if (ImGui::BeginMainMenuBar())
    {
        exerciseHub->getExercises().drawMenu("Exercises");
        views.drawMenu("Views");
        ImGui::EndMainMenuBar();
    }

    views.forEach([](Module& module) { module.render(); });

    // A view closed with its X button: clear the flag so sync() destroys it and the menu check mark goes away
    views.disableWhere([](const Module& module)
    {
        const View* view = dynamic_cast<const View*>(&module);
        return view && !view->isOpen();
    });

    // Registered last, so every module's ImGui calls and draws are already recorded.
    // The list is still open: ModuleD3D12::postRender() closes it
    imguiPass->record(d3d12->getCommandList());
}

void ModuleEditor::postRender()
{
    views.forEach([](Module& module) { module.postRender(); });
}

void ModuleEditor::resize(unsigned width, unsigned height)
{
    views.forEach([=](Module& module) { module.resize(width, height); });
}

bool ModuleEditor::cleanUp()
{
    // Views may use ImGui in their cleanUp, so they go before the backends
    views.destroyAll();

    // The backends own GPU resources (font texture, PSO), so make sure none are in flight
    d3d12->flush();

    delete imguiPass;
    imguiPass = nullptr;
    return true;
}
