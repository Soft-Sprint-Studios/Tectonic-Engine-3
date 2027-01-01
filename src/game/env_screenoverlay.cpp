/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "screen_overlay.h"

class EnvScreenOverlay : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_overlayName = GetValue("overlayname1");
        m_renderMode = GetInt("rendermode", 1);

        if (IsEnabled())
            ScreenOverlay::Set(m_overlayName, m_renderMode, 1.0f);
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);

        if (state)
            ScreenOverlay::Set(m_overlayName, m_renderMode, 1.0f);
        else if (ScreenOverlay::GetSettings().textureName == m_overlayName)
            ScreenOverlay::SetEnabled(false);
    }

private:
    std::string m_overlayName;
    int m_renderMode;
};

LINK_ENTITY_TO_CLASS("env_screenoverlay", EnvScreenOverlay)