/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "console.h"

class PointCommand : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
    }

    void AcceptInput(const std::string& input, const std::string& parameter) override
    {
        Entity::AcceptInput(input, parameter);

        if (input == "Command")
            Console::Execute(parameter);
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("point_command", PointCommand)