#include "Globals.h"
#include "ModuleDebugDraw.h"

#include "Passes/DebugDrawPass.h"
#include "ModuleD3D12.h"
#include "ModuleCamera.h"

ModuleDebugDraw::ModuleDebugDraw(ModuleD3D12* d3d12, ModuleCamera* camera) : d3d12(d3d12), camera(camera)
{
    assert(d3d12 && camera);
}

ModuleDebugDraw::~ModuleDebugDraw() = default;

bool ModuleDebugDraw::init()
{
    debugDrawPass = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());
    return true;
}

void ModuleDebugDraw::render()
{
    UINT width, height;
    d3d12->getBackBufferSize(width, height);

    debugDrawPass->record(d3d12->getCommandList(), width, height, camera->getCamera().getView(), camera->getCamera().getProj());
}

bool ModuleDebugDraw::cleanUp()
{
    // The pass owns GPU resources (PSOs, vertex buffers), so make sure none are in flight
    d3d12->flush();

    debugDrawPass.reset();
    return true;
}
