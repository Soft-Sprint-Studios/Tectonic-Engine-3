/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class PointViewCamera : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);

        auto ent = EntityManager::FindEntityByClass("info_player_start");
        if (!ent)
            return;

        auto player = std::dynamic_pointer_cast<Player>(ent);
        if (state)
            player->SetViewOverride(this);
        else if (player->GetViewOverride() == this)
            player->SetViewOverride(nullptr);
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("point_viewcamera", PointViewCamera)