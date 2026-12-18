#include "Globals.h"
#include "ViewExerciseControls.h"


ViewExerciseControls::ViewExerciseControls(ToggleList<Exercise>& exercises) : exercises(exercises)
{
}

void ViewExerciseControls::render()
{
    exercises.forEach([](Exercise& exercise) { exercise.drawGui(); });
}
