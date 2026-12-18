#include "Globals.h"
#include "ToggleList.h"

#include "Modules/ModuleD3D12.h"

void ToggleListDetail::flush(ModuleD3D12* d3d12)
{
    d3d12->flush();
}

bool ToggleListDetail::isFrameOpen(const ModuleD3D12* d3d12)
{
    return d3d12->isFrameOpen();
}
