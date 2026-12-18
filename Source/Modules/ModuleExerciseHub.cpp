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

ModuleExerciseHub::ModuleExerciseHub(ModuleD3D12* d3d12, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers, ModuleCamera* camera) : context{ d3d12, resources, shaderDescriptors, samplers, camera }, exercises(d3d12)
{
    assert(d3d12 && resources && shaderDescriptors && samplers && camera);
}

ModuleExerciseHub::~ModuleExerciseHub()
{
    cleanUp();
}

bool ModuleExerciseHub::init()
{
    // Order matters: it is the draw order, so later exercises paint over earlier ones.
    // Register exercises that clear the back buffer first, or they erase the ones before them
    exercises.add("Exercise 1: Clear", [this]() -> std::unique_ptr<Exercise> { return std::make_unique<Exercise1>(context); });
    exercises.add("Exercise 2: Triangle", [this]() -> std::unique_ptr<Exercise> { return std::make_unique<Exercise2>(context); });
    exercises.add("Exercise 3: 3D Triangle", [this]() -> std::unique_ptr<Exercise> { return std::make_unique<Exercise3>(context); });
    exercises.add("Exercise 4: Textured Quad", [this]() -> std::unique_ptr<Exercise> { return std::make_unique<Exercise4>(context); }, true);
    return true;
}

void ModuleExerciseHub::update(const FrameTime& time)
{
    exercises.sync();
    exercises.forEach([&time](Exercise& exercise) { exercise.update(time); });
}

void ModuleExerciseHub::render()
{
    ID3D12GraphicsCommandList* commandList = context.d3d12->getCommandList();

    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = context.d3d12->getCurrentRtvHandle();
    const float* clearColor = &context.camera->getBackgroundColor().x;
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = context.d3d12->getDsvHandle();
    commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    exercises.forEach([commandList](Exercise& exercise) { exercise.render(commandList); });
}

bool ModuleExerciseHub::cleanUp()
{
    exercises.destroyAll();
    return true;
}
