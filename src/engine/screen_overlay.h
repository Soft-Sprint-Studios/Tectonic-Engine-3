/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>

namespace ScreenOverlay
{
    struct Settings
    {
        std::string textureName = "";
        int renderMode = 1;
        float alpha = 1.0f;
        bool active = false;
    };

    void Set(const std::string& texture, int mode, float alpha);
    void SetEnabled(bool state);
    void Clear();

    const Settings& GetSettings();
} // namespace ScreenOverlay