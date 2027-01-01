/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class FuncIllusionary : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    bool IsRenderable() const override
    {
        return true;
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("func_illusionary", FuncIllusionary)