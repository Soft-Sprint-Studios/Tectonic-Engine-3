/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class TriggerTeleport : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_targetNameStr = GetValue("target");
        m_enabled = !HasSpawnFlag(1);
    }

    void Touch(Entity* other) override
    {
        if (IsEnabled() && other && other->IsPlayer())
        {
            auto dest = EntityManager::FindEntityByName(m_targetNameStr);
            if (dest)
            {
                other->SetOrigin(dest->GetOrigin());
                FireOutput("OnTeleport");
            }
        }
    }

private:
    std::string m_targetNameStr;
};

LINK_ENTITY_TO_CLASS("trigger_teleport", TriggerTeleport)