#pragma once
#include "Views/View.h"
class ModuleD3D12;
class ModuleCamera;

class ViewScene : public View
{
public:
    ViewScene(ModuleD3D12* d3d12, ModuleCamera* camera);
    void render() override;

private:
    ModuleD3D12* d3d12 = nullptr;
    ModuleCamera* camera = nullptr;
};