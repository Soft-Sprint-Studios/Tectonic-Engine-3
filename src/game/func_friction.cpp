/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class FuncFriction : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_modifier = GetFloat("friction", 1.0f);
    }

    void Touch(Entity* other) override
    {
        if (other && other->IsPlayer())
            static_cast<Player*>(other)->SetMoveMultiplier(m_modifier);
    }

    void EndTouch(Entity* other) override
    {
        if (other && other->IsPlayer())
            static_cast<Player*>(other)->SetMoveMultiplier(1.0f);
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_modifier = 1.0f;
};

LINK_ENTITY_TO_CLASS("func_friction", FuncFriction)