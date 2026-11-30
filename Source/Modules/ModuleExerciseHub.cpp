#include "Globals.h"
#include "ModuleExerciseHub.h"

#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "Exercises/Exercise1.h"
#include "Exercises/Exercise2.h"
#include "Exercises/Exercise3.h"
#include "Exercises/Exercise4.h"

#include "imgui.h"

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------

ModuleExerciseHub::ModuleExerciseHub(ModuleD3D12* d3d12, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers, ModuleDebugDraw* debugDraw) : d3d12(d3d12), resources(resources), shaderDescriptors(shaderDescriptors), samplers(samplers), debugDraw(debugDraw), exercises(d3d12)
{
}

ModuleExerciseHub::~ModuleExerciseHub()
{
    cleanUp();
}

bool ModuleExerciseHub::init()
{
    // Order matters: it is the draw order, so later exercises paint over earlier ones.
    // Register exercises that clear the back buffer first, or they erase the ones before them
    exercises.add("Exercise 1: Clear", [this]() -> Module* { return new Exercise1(d3d12); });
    exercises.add("Exercise 2: Triangle", [this]() -> Module* { return new Exercise2(d3d12, resources); });
    exercises.add("Exercise 3: 3D Triangle", [this]() -> Module* { return new Exercise3(d3d12, resources, debugDraw); });
    exercises.add("Exercise 4: Textured Quad", [this]() -> Module* { return new Exercise4(d3d12, resources, shaderDescriptors, samplers, debugDraw); });
    return true;
}

void ModuleExerciseHub::update(float dt)
{
    exercises.sync();
    exercises.forEach([dt](Module& module) { module.update(dt); });
}

void ModuleExerciseHub::preRender()
{
    exercises.forEach([](Module& module) { module.preRender(); });
}

void ModuleExerciseHub::render()
{
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getCurrentRtvHandle();
    const float clearColor[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
    commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);

    // Between ModuleEditor's NewFrame (preRender) and Render (its render, registered last).
    // ModuleEditor opens the bar again to append its "Views" menu after this one
    if (ImGui::BeginMainMenuBar())
    {
        exercises.drawMenu("Exercises");
        ImGui::EndMainMenuBar();
    }

    exercises.forEach([](Module& module) { module.render(); });
}

void ModuleExerciseHub::postRender()
{
    exercises.forEach([](Module& module) { module.postRender(); });
}

void ModuleExerciseHub::resize(unsigned width, unsigned height)
{
    exercises.forEach([=](Module& module) { module.resize(width, height); });
}

bool ModuleExerciseHub::cleanUp()
{
    exercises.destroyAll();
    return true;
}
