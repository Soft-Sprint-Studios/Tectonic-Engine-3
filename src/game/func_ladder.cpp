/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class FuncLadder : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_speed = GetFloat("speed", 3.0f);
    }

    void OnPress(Entity* activator) override
    {
        if (activator && activator->IsPlayer())
        {
            Player* p = static_cast<Player*>(activator);
            bool newState = !p->IsOnLadder();
            p->SetOnLadder(newState);

            if (!newState)
                p->RestoreDefaultGravity();
        }
    }

    void Touch(Entity* other) override
    {
        if (other && other->IsPlayer())
            static_cast<Player*>(other)->SetClimbSpeed(m_speed);
    }

    void EndTouch(Entity* other) override
    {
        if (other && other->IsPlayer())
        {
            Player* p = static_cast<Player*>(other);
            p->SetOnLadder(false);
            p->RestoreDefaultGravity();
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_speed = 3.0f;
};

LINK_ENTITY_TO_CLASS("func_ladder", FuncLadder)