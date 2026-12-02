#include "Globals.h"
#include "ViewExerciseControls.h"

#include "Core/ToggleList.h"

ViewExerciseControls::ViewExerciseControls(ToggleList& exercises) : exercises(exercises)
{
}

void ViewExerciseControls::render()
{
    exercises.forEach([](Module& module) { module.drawGui(); });
}
