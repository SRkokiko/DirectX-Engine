#include "Globals.h"
#include "ViewCamera.h"

#include "Modules/ModuleCamera.h"

ViewCamera::ViewCamera(ModuleCamera* camera) : camera(camera)
{
    assert(camera);
}

void ViewCamera::render()
{
    // Default layout (FirstUseEver: a saved imgui.ini wins): top-left, below the Exercise 4 window
    const ImVec2 workPos = ImGui::GetMainViewport()->WorkPos;
    ImGui::SetNextWindowPos(ImVec2(workPos.x + 10.0f, workPos.y + 210.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360.0f, 520.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Camera", &open))
        camera->drawGui();

    ImGui::End();
}
