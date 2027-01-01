/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class EnvCubemapBox : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("env_cubemap_box", EnvCubemapBox)