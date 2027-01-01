/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class TriggerProximity : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_radius = GetFloat("radius", 4.0f);
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(TriggerProximity, m_radius, FieldType::Float));
        AddSaveField(DATA_FIELD(TriggerProximity, m_playerInside, FieldType::Bool));
    }

    void Think(float deltaTime) override
    {
        Entity::Think(deltaTime);

        auto ent = EntityManager::FindEntityByClass("info_player_start");
        if (!ent)
            return;

        auto player = std::dynamic_pointer_cast<Player>(ent);
        float dist = glm::distance(GetOrigin(), player->GetOrigin());

        if (dist <= m_radius)
        {
            if (!m_playerInside)
            {
                m_playerInside = true;
                FireOutput("OnNearest");
            }
        }
        else if (m_playerInside)
        {
            m_playerInside = false;
            FireOutput("OnFarther");
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_radius = 0.0f;
    bool m_playerInside = false;
};

LINK_ENTITY_TO_CLASS("trigger_proximity", TriggerProximity)