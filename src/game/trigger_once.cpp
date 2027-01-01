/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class TriggerOnce : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    void OnSave() override
    {
        Entity::OnSave();
    }

    void Touch(Entity* other) override
    {
        if (IsEnabled() && other && other->IsPlayer())
        {
            FireOutput("OnTrigger");
            SetEnabled(false);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("trigger_once", TriggerOnce)