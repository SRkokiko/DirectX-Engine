#include "Globals.h"
#include "Application.h"
#include "Modules/ModuleInput.h"
#include "Modules/ModuleD3D12.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Modules/ModuleSampler.h"
#include "Modules/ModuleExerciseHub.h"
#include "Modules/ModuleDebugDraw.h"
#include "Modules/ModuleEditor.h"
#include "Core/Clock.h"


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    ModuleD3D12* d3d12 = new ModuleD3D12((HWND)hWnd);

    modules.push_back(d3d12);
    modules.push_back(new ModuleInput((HWND)hWnd));
    ModuleResources* resources = new ModuleResources(d3d12);
    modules.push_back(resources);
    ModuleShaderDescriptors* shaderDescriptors = new ModuleShaderDescriptors(d3d12);
    modules.push_back(shaderDescriptors);
    ModuleSampler* samplers = new ModuleSampler(d3d12);
    modules.push_back(samplers);

    ModuleDebugDraw* debugDraw = new ModuleDebugDraw(d3d12);

    // Hosts the exercises; they are toggled from its "Exercises" menu, which ModuleEditor draws
    ModuleExerciseHub* exerciseHub = new ModuleExerciseHub(d3d12, resources, shaderDescriptors, samplers, debugDraw);
    modules.push_back(exerciseHub);

    // After the exercises that emit dd:: primitives and before the UI: records them once
    modules.push_back(debugDraw);

    // Last: hosts the views and records the UI on top of everything the other modules drew
    modules.push_back(new ModuleEditor(d3d12, exerciseHub, (HWND)hWnd, &clock));
}

Application::~Application()
{
    cleanUp();

	for(auto it = modules.rbegin(); it != modules.rend(); ++it)
    {
        delete *it;
    }
}
 
bool Application::init()
{
	bool ret = true;

    Timer initTimer;
    initTimer.start();

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    clock.markInitDone(initTimer.stop());

	return ret;
}

void Application::update()
{
    clock.beginFrame();

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update(clock.getDeltaTime());

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }

    clock.endFrame();
}

void Application::resize(unsigned width, unsigned height)
{
    if (width == 0 || height == 0)
        return;

    for (Module* module : modules)
        module->resize(width, height);
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}
