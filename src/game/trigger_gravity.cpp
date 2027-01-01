/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class TriggerGravity : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_gravityValue = GetFloat("gravity", -9.81f);
    }

    void Touch(Entity* other) override
    {
        if (other && other->IsPlayer() && !m_playerInside)
        {
            m_playerInside = true;
            Player* player = static_cast<Player*>(other);
            player->SetGravity(m_gravityValue);
        }
    }

    void EndTouch(Entity* other) override
    {
        if (other && other->IsPlayer() && m_playerInside)
        {
            m_playerInside = false;
            Player* player = static_cast<Player*>(other);
            player->RestoreDefaultGravity();
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_gravityValue = -9.81f;
    bool m_playerInside = false;
};

LINK_ENTITY_TO_CLASS("trigger_gravity", TriggerGravity)