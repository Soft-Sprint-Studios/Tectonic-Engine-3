/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>

namespace DynamicSky
{
    struct Settings
    {
        glm::vec3 sunDir = glm::vec3(0.0f, 1.0f, 0.01f);
        glm::vec3 sunColor = glm::vec3(1.0f);
        float sunVolIntensity = 0.0f;
        int sunVolSteps = 8;
        bool useDynamic = false;
        bool hasCSM = false;
        bool hasSun = false;
    };

    void SetSunDirection(const glm::vec3& dir);
    void SetSunColor(const glm::vec3& color);
    void SetVolumetrics(float intensity, int steps);
    void SetEnabled(bool enabled);
    void SetCSM(bool enabled);
    void SetHasSun(bool hasSun);
    void Reset();

    const Settings& GetSettings();
} // namespace DynamicSky
