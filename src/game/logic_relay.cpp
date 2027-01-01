/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class LogicRelay : public Entity
{
public:
    void AcceptInput(const std::string& input, const std::string& param) override
    {
        Entity::AcceptInput(input, param);

        if (input == "Trigger" && IsEnabled())
        {
            FireOutput("OnTrigger");
            if (HasSpawnFlag(2))
                SetEnabled(false);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("logic_relay", LogicRelay)