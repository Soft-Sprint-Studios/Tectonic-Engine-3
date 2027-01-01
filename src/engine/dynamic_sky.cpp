/* SPDX-License-Identifier: 0BSD */
#include "dynamic_sky.h"

namespace DynamicSky
{
    static Settings s_settings;

    void SetSunDirection(const glm::vec3& dir)
    {
        s_settings.sunDir = dir;
    }

    void SetSunColor(const glm::vec3& color)
    {
        s_settings.sunColor = color;
    }

    void SetVolumetrics(float intensity, int steps)
    {
        s_settings.sunVolIntensity = intensity;
        s_settings.sunVolSteps = steps;
    }

    void SetEnabled(bool enabled)
    {
        s_settings.useDynamic = enabled;
    }

    void SetCSM(bool enabled)
    {
        s_settings.hasCSM = enabled;
        if (enabled)
            s_settings.useDynamic = true;
    }

    void SetHasSun(bool hasSun)
    {
        s_settings.hasSun = hasSun;
    }

    void Reset()
    {
        s_settings = Settings();
    }

    const Settings& GetSettings()
    {
        return s_settings;
    }
} // namespace DynamicSky
