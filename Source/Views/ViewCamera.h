#pragma once

#include "View.h"

class ModuleCamera;

/**
 * @brief View that hosts the main camera's settings window; the controls themselves are built by ModuleCamera::drawGui(),
 * so the view only provides the window (and its X button).
 */
class ViewCamera : public View
{
public:

    /** @param camera Whose controls are shown; must outlive the view. */
    explicit ViewCamera(ModuleCamera* camera);

    /** @brief Builds the Camera window; needs the ImGui frame ModuleEditor started in preRender(). */
    void render() override;

private:
    ModuleCamera* camera = nullptr;
};
