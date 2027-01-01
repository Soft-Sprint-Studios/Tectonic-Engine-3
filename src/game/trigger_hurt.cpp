/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"
#include "timing.h"

class TriggerHurt : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_damage = GetFloat("damage", 10.0f);
        m_delay = GetFloat("damagewait", 0.5f);
    }

    void Stay(Entity* other) override
    {
        if (IsEnabled() && other && other->IsPlayer())
        {
            if (Time::TotalTime() >= m_nextDamageTime)
            {
                static_cast<Player*>(other)->TakeDamage(m_damage);
                m_nextDamageTime = (float)Time::TotalTime() + m_delay;
                FireOutput("OnHurtPlayer");
            }
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_damage = 0.0f;
    float m_delay = 0.0f;
    float m_nextDamageTime = 0.0f;
};

LINK_ENTITY_TO_CLASS("trigger_hurt", TriggerHurt)