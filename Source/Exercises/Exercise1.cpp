#include "Globals.h"
#include "Exercise1.h"

#include "Modules/ModuleD3D12.h"

Exercise1::Exercise1(const ExerciseContext& context) : d3d12(context.d3d12)
{
    assert(d3d12);
}

void Exercise1::render(ID3D12GraphicsCommandList* commandList)
{
    BEGIN_EVENT(commandList, "Exercise 1");

    const float clearColor[4] = { 1.0f, 0.41f, 0.71f, 1.0f };
    commandList->ClearRenderTargetView(d3d12->getCurrentRtvHandle(), clearColor, 0, nullptr);
    END_EVENT(commandList);
}
