#include "Globals.h"
#include "Application.h"
#include "Modules/ModuleInput.h"
#include "Modules/ModuleD3D12.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Modules/ModuleSampler.h"
#include "Modules/ModuleExerciseHub.h"
#include "Modules/ModuleDebugDraw.h"
#include "Modules/ModuleCamera.h"
#include "Modules/ModuleEditor.h"
#include "Core/Clock.h"


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    // Modules are owned by `modules`; the raw pointers below are non-owning, handed to the constructors of the modules that depend on them
    // TODO: take those dependencies by reference (ModuleD3D12&, ...) instead of pointer. They are never null nor reseated, so the type
    // would say so and the members could drop the null-ability.
    auto d3d12Owned = std::make_unique<ModuleD3D12>((HWND)hWnd);
    ModuleD3D12* d3d12 = d3d12Owned.get();
    modules.push_back(std::move(d3d12Owned));

    modules.push_back(std::make_unique<ModuleInput>((HWND)hWnd));

    auto resourcesOwned = std::make_unique<ModuleResources>(d3d12);
    ModuleResources* resources = resourcesOwned.get();
    modules.push_back(std::move(resourcesOwned));

    auto shaderDescriptorsOwned = std::make_unique<ModuleShaderDescriptors>(d3d12);
    ModuleShaderDescriptors* shaderDescriptors = shaderDescriptorsOwned.get();
    modules.push_back(std::move(shaderDescriptorsOwned));

    auto samplersOwned = std::make_unique<ModuleSampler>(d3d12);
    ModuleSampler* samplers = samplersOwned.get();
    modules.push_back(std::move(samplersOwned));

    auto cameraOwned = std::make_unique<ModuleCamera>(d3d12);
    ModuleCamera* camera = cameraOwned.get();
    modules.push_back(std::move(cameraOwned));

    // Registered after the exercises, but they need a pointer to it
    auto debugDrawOwned = std::make_unique<ModuleDebugDraw>(d3d12);
    ModuleDebugDraw* debugDraw = debugDrawOwned.get();

    // Hosts the exercises; they are toggled from its "Exercises" menu, which ModuleEditor draws
    auto exerciseHubOwned = std::make_unique<ModuleExerciseHub>(d3d12, resources, shaderDescriptors, samplers, debugDraw, camera);
    ModuleExerciseHub* exerciseHub = exerciseHubOwned.get();
    modules.push_back(std::move(exerciseHubOwned));

    // After the exercises that emit dd:: primitives and before the UI: records them once
    modules.push_back(std::move(debugDrawOwned));

    // Last: hosts the views and records the UI on top of everything the other modules drew
    modules.push_back(std::make_unique<ModuleEditor>(d3d12, exerciseHub, camera, (HWND)hWnd, &clock));
}

Application::~Application()
{
    cleanUp();

    // Destroy in reverse registration order (a vector destroys its elements front to back)
    while (!modules.empty())
        modules.pop_back();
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

    if (!paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update(clock.getFrameTime());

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

    for (auto& module : modules)
        module->resize(width, height);
}

bool Application::cleanUp()
{
	bool ret = true;

	// Every module is cleaned up even if one fails, or the ones registered before it would leak their GPU objects
	for (auto it = modules.rbegin(); it != modules.rend(); ++it)
		ret &= (*it)->cleanUp();

	return ret;
}
