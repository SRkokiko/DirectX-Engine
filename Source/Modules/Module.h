#pragma once

#include "Globals.h"
#include "Core/FrameTime.h"

class Module
{
public:

	Module() = default;

    virtual ~Module() = default;

	/**
	 * @brief Whether the module wants to stay alive. Only views close themselves (X button); everything else stays open.
	 * ToggleList owners poll it to disable the entry, without needing a dynamic_cast to View.
	 */
	virtual bool isOpen() const
	{
		return true;
	}

	virtual bool init() 
	{
		return true; 
	}

	/**
	 * @brief Called when the window's client area changes size.
	 * Never called with a zero width or height (minimized window).
	 */
	virtual void resize(unsigned width, unsigned height)
	{
	}

	/**
	 * @brief Called once per frame before rendering.
	 * @param time Duration of the last frame in seconds. Multiply simulation movement by time.dt (0 while the clock is stopped);
	 * editor tools that must keep working while stopped use time.realDt.
	 */
	virtual void update(const FrameTime& time)
	{
	}

    virtual void preRender()
    {
    }

    virtual void postRender()
	{
	}

    virtual void render()
    {
    }

    /**
     * @brief Builds the module's ImGui controls: its own window, or the contents of the window its view opened (ViewCamera).
     * Only called by views (ViewExerciseControls, ViewCamera), from ModuleEditor::render(), so it runs inside the ImGui frame.
     * Modules without controls leave it empty.
     */
    virtual void drawGui()
    {
    }

    virtual bool cleanUp()
	{ 
		return true; 
	}
};
