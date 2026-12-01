#pragma once

#include "Globals.h"
#include "Core/Clock.h"

#include <memory>
#include <vector>

class Module;

class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	void         resize(unsigned width, unsigned height);
	bool         cleanUp();

    Clock&                      getClock() { return clock; }
    const Clock&                getClock() const { return clock; }

    // Skips the whole frame (update and render); used while the window is minimized.
    // Not the Play/Stop of the simulation, which is Clock::play()/stop() and keeps rendering.
    bool                        isPaused() const { return paused; }
    void                        setPaused(bool p) { paused = p; }

private:
    std::vector<std::unique_ptr<Module>> modules;

    Clock       clock;   // Not a Module: Application drives it explicitly. Built before the constructor body, so the clock covers the init of every module
    bool        paused = false;
};

extern Application* app;
