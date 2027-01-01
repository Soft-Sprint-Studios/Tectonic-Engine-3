/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <glm/vec3.hpp>

namespace PostProcess
{
    struct Settings
    {
        float vignetteStrength = 0.0f;
        float chromaStrength = 0.0f;
        float grainStrength = 0.0f;
        float bwStrength = 0.0f;
        float negativeStrength = 0.0f;
        float sepiaStrength = 0.0f;
        bool fogEnabled = false;
        glm::vec3 fogColor{0.5f, 0.6f, 0.7f};
        float fogStart = 50.0f;
        float fogEnd = 200.0f;
        bool fogAffectsSky = false;
    };

    void SetVignette(float strength);
    void SetChroma(float strength);
    void SetGrain(float strength);
    void SetBW(float strength);
    void SetNegative(float strength);
    void SetSepia(float strength);
    void SetFog(bool enabled, const glm::vec3& color, float start, float end, bool affectsSky);

    const Settings& GetCurrentSettings();
} // namespace PostProcess