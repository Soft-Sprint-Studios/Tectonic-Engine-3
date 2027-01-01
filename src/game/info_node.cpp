/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "nodegraph.h"

class InfoNode : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        Nodegraph::Get()->AddNode(GetOrigin());
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("info_node", InfoNode)