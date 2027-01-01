/* SPDX-License-Identifier: 0BSD */
#include "screen_overlay.h"

namespace ScreenOverlay
{
    static Settings s_settings;

    void Set(const std::string& texture, int mode, float alpha)
    {
        s_settings.textureName = texture;
        s_settings.renderMode = mode;
        s_settings.alpha = alpha;
        s_settings.active = true;
    }

    void SetEnabled(bool state)
    {
        s_settings.active = state;
    }

    void Clear()
    {
        s_settings = Settings();
    }

    const Settings& GetSettings()
    {
        return s_settings;
    }
} // namespace ScreenOverlay