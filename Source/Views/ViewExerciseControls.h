#pragma once

#include "View.h"

#include "Core/ToggleList.h"
#include "Exercises/Exercise.h"

/**
 * @brief View that builds the ImGui controls of every active exercise, so the exercises and the hub never touch ImGui
 * themselves. It has no window of its own: each exercise draws its own window in drawGui().
 */
class ViewExerciseControls : public View
{
public:

    /** @param exercises The hub's exercise list, whose active instances are asked for their controls. */
    explicit ViewExerciseControls(ToggleList<Exercise>& exercises);

    /** @brief Calls drawGui() on every active exercise; needs the ImGui frame ModuleEditor started in preRender(). */
    void render() override;

private:
    ToggleList<Exercise>& exercises;
};
