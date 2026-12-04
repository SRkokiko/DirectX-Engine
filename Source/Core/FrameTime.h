#pragma once

/**
 * @brief What every Module::update() receives: the two durations of the last frame, in seconds.
 * Clock builds it once per frame (Clock::getFrameTime()).
 */
struct FrameTime
{
    float dt = 0.0f;      // Game dt: the last frame's duration while playing, 0 while stopped. Use it for anything the simulation drives
    float realDt = 0.0f;  // Real duration of the last frame, whatever the play state. Use it for editor tools (the fly camera, the UI)
};
