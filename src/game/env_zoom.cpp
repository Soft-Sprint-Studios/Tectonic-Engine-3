/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"
#include "cvar.h"

class EnvZoom : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_targetFov = GetFloat("FOV", 75.0f);
        m_rate = GetFloat("Rate", 1.0f);
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        auto ent = EntityManager::FindEntityByClass("info_player_start");
        if (!ent)
            return;

        auto player = std::dynamic_pointer_cast<Player>(ent);
        if (!player)
            return;

        if (input == "Zoom")
            player->SetFOV(m_targetFov, m_rate);
        else if (input == "UnZoom")
            player->SetFOV(CVar::GetFloat("cl_fov"), m_rate);
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_targetFov = 75.0f;
    float m_rate = 1.0f;
};

LINK_ENTITY_TO_CLASS("env_zoom", EnvZoom)