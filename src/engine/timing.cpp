/* SPDX-License-Identifier: 0BSD */
#include "timing.h"
#include "cvar.h"
#include <SDL3/SDL.h>
#include <algorithm>

namespace Time
{
    CVar host_timescale("host_timescale", "1.0", "Can be used to manipulate the time scale.", CVAR_SAVE);

    static uint64_t s_startTicks = 0;
    static uint64_t s_lastTicks = 0;
    static float s_deltaTime = 0.0f;
    static float s_totalTime = 0.0f;
    static unsigned int s_fps = 0;
    static int s_frameCount = 0;
    static float s_fpsTimer = 0.0f;

    void Update()
    {
        if (s_startTicks == 0)
        {
            s_startTicks = SDL_GetTicksNS();
            s_lastTicks = s_startTicks;
        }

        uint64_t currentTicks = SDL_GetTicksNS();
        uint64_t deltaNS = currentTicks - s_lastTicks;

        s_lastTicks = currentTicks;

        // Convert nanoseconds to float seconds
        float rawDelta = (float)((double)deltaNS / 1000000000.0);
        float unscaledDelta = std::clamp(rawDelta, 0.0001f, 0.066f);
        s_deltaTime = unscaledDelta * host_timescale.GetFloat();
        s_totalTime += s_deltaTime;

        // FPS Calculation
        s_frameCount++;
        s_fpsTimer += unscaledDelta;
        if (s_fpsTimer >= 1.0f)
        {
            s_fps = s_frameCount;
            s_frameCount = 0;
            s_fpsTimer -= 1.0f;
        }
    }

    float DeltaTime()
    {
        return s_deltaTime;
    }

    float TotalTime()
    {
        return s_totalTime;
    }

    unsigned int FPS()
    {
        return s_fps;
    }
} // namespace Time