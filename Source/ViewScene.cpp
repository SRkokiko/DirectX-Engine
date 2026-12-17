#include "Globals.h"
#include "ViewScene.h"
#include "Modules/ModuleD3D12.h"
#include "Modules/ModuleCamera.h"

ViewScene::ViewScene(ModuleD3D12* d3d12, ModuleCamera* camera) : d3d12(d3d12), camera(camera)
{}

void ViewScene::render()
{
    ImGui::Begin("Scene");

    ImVec2 avail = ImGui::GetContentRegionAvail();
    const UINT w = (UINT)avail.x;
    const UINT h = (UINT)avail.y;

    UINT width, height;
    d3d12->getSceneBufferSize(width, height);
    if (w > 0 && h > 0 && (w != width || h != height))
    {
        d3d12->sceneResize(w, h);
        camera->setSceneSize(w, h);
    }

    ImGui::Image((ImTextureID)d3d12->getCurrentsceneSRVGPU().ptr, avail);
    camera->setSceneHovered(ImGui::IsWindowHovered());
    ImGui::End();
}
