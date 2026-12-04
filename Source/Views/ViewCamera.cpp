#include "Globals.h"
#include "ViewCamera.h"

#include "Modules/ModuleCamera.h"

ViewCamera::ViewCamera(ModuleCamera* camera) : camera(camera)
{
}

void ViewCamera::render()
{
    if (ImGui::Begin("Camera", &open))
        camera->drawGui();

    ImGui::End();
}
