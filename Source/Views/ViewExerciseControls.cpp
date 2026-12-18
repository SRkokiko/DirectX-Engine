#include "Globals.h"
#include "ViewExerciseControls.h"


ViewExerciseControls::ViewExerciseControls(ToggleList<Module>& exercises) : exercises(exercises)
{
}

void ViewExerciseControls::render()
{
    exercises.forEach([](Module& module) { module.drawGui(); });
}
