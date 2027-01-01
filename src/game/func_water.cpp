/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class FuncWater : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }
};

LINK_ENTITY_TO_CLASS("func_water", FuncWater);
