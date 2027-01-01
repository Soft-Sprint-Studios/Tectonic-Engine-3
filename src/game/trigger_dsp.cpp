/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "sound.h"

class TriggerDSP : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_styleID = GetInt("dsp", 0);
    }

    void Touch(Entity* other) override
    {
        if (other && other->IsPlayer())
            Sound::SetRoomStyle(m_styleID);
    }

    void EndTouch(Entity* other) override
    {
        if (other && other->IsPlayer())
            Sound::SetRoomStyle(0);
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    int m_styleID = 0;
};

LINK_ENTITY_TO_CLASS("trigger_dsp", TriggerDSP)