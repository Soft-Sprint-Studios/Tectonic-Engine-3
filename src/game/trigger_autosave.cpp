/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "saveload.h"

class TriggerAutosave : public Entity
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
        if (other && other->IsPlayer())
        {
            FireOutput("OnTrigger");
            Save::Write("autosave");
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("trigger_autosave", TriggerAutosave)