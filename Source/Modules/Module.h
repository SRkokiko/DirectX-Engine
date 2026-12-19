#pragma once

#include "Globals.h"
#include "Core/FrameTime.h"

class Module
{
public:

    Module() = default;

    virtual ~Module() = default;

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

    virtual bool cleanUp()
    { 
        return true; 
    }
};
