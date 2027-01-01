/* SPDX-License-Identifier: 0BSD */
#include "postprocess.h"
#include <algorithm>

namespace PostProcess
{
    static Settings s_currentSettings;

    void SetVignette(float strength)
    {
        s_currentSettings.vignetteStrength = std::max(0.0f, strength);
    }

    void SetChroma(float strength)
    {
        s_currentSettings.chromaStrength = std::max(0.0f, strength);
    }

    void SetGrain(float strength)
    {
        s_currentSettings.grainStrength = std::max(0.0f, strength);
    }

    void SetBW(float strength)
    {
        s_currentSettings.bwStrength = std::clamp(strength, 0.0f, 1.0f);
    }

    void SetNegative(float strength)
    {
        s_currentSettings.negativeStrength = std::clamp(strength, 0.0f, 1.0f);
    }

    void SetSepia(float strength)
    {
        s_currentSettings.sepiaStrength = std::clamp(strength, 0.0f, 1.0f);
    }

    void SetFog(bool enabled, const glm::vec3& color, float start, float end, bool affectsSky)
    {
        s_currentSettings.fogEnabled = enabled;
        s_currentSettings.fogColor = color;
        s_currentSettings.fogStart = start;
        s_currentSettings.fogEnd = end;
        s_currentSettings.fogAffectsSky = affectsSky;
    }

    const Settings& GetCurrentSettings()
    {
        return s_currentSettings;
    }
} // namespace PostProcess