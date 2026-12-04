#include "Globals.h"
#include "ModuleExerciseHub.h"

#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "ModuleCamera.h"
#include "Exercises/Exercise1.h"
#include "Exercises/Exercise2.h"
#include "Exercises/Exercise3.h"
#include "Exercises/Exercise4.h"

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------

ModuleExerciseHub::ModuleExerciseHub(ModuleD3D12* d3d12, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers, ModuleCamera* camera) : d3d12(d3d12), resources(resources), shaderDescriptors(shaderDescriptors), samplers(samplers), camera(camera), exercises(d3d12)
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
    exercises.add("Exercise 1: Clear", [this]() -> std::unique_ptr<Module> { return std::make_unique<Exercise1>(d3d12); });
    exercises.add("Exercise 2: Triangle", [this]() -> std::unique_ptr<Module> { return std::make_unique<Exercise2>(d3d12, resources); });
    exercises.add("Exercise 3: 3D Triangle", [this]() -> std::unique_ptr<Module> { return std::make_unique<Exercise3>(d3d12, resources, camera); });
    exercises.add("Exercise 4: Textured Quad", [this]() -> std::unique_ptr<Module> { return std::make_unique<Exercise4>(d3d12, resources, shaderDescriptors, samplers, camera); }, true);
    return true;
}

void ModuleExerciseHub::update(const FrameTime& time)
{
    exercises.sync();
    exercises.forEach([&time](Module& module) { module.update(time); });
}

void ModuleExerciseHub::preRender()
{
    exercises.forEach([](Module& module) { module.preRender(); });
}

void ModuleExerciseHub::render()
{
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getCurrentRtvHandle();
    const float* clearColor = &camera->getBackgroundColor().x;
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDsvHandle();
    commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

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
