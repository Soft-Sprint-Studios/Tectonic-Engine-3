/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class FuncClip : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    bool IsRenderable() const override
    {
        return false;
    }

    bool IsCollidable() const override
    {
        return true;
    }
};

LINK_ENTITY_TO_CLASS("func_clip", FuncClip)