/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class LogicAuto : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        FireOutput("OnMapSpawn");
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("logic_auto", LogicAuto)