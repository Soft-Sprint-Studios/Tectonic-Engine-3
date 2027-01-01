/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "maps.h"

class GameEnd : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "EndGame")
            Maps::Disconnect();
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("game_end", GameEnd)