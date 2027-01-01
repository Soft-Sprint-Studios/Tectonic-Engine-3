/* SPDX-License-Identifier: 0BSD */
#pragma once

namespace DSP
{
    struct ReverbParams
    {
        bool enabled = false;
        float roomSize = 0.0f;
        float damping = 0.5f;
        float wet = 0.0f;
        float dry = 1.0f;
        float width = 1.0f;
        float preDelayMs = 0.0f;
    };

    void Init();
    const ReverbParams& GetPreset(int id);
} // namespace DSP
