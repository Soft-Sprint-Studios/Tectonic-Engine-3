/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class FuncGlass : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    // Must be false because we render in r_glass
    bool IsRenderable() const override
    {
        return false;
    }

    bool IsCollidable() const override
    {
        return IsEnabled();
    }
};

LINK_ENTITY_TO_CLASS("func_glass", FuncGlass)