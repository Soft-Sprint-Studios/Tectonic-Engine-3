/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "cables.h"

class EnvCable : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        CableDef def;
        def.targetEntity = GetValue("CableEnd");
        def.width = GetFloat("width", 0.05f);
        def.slack = GetFloat("slack", 0.5f);
        def.segments = GetInt("segments", 16);

        m_cable = Cables::CreateCable(def);
    }

    void Think(float deltaTime) override
    {
        if (!m_cable)
            return;

        m_cable->GetDef().startPos = GetOrigin();
        auto target = EntityManager::FindEntityByName(m_cable->GetDef().targetEntity);
        if (target)
            m_cable->GetDef().endPos = target->GetOrigin();
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    std::shared_ptr<Cable> m_cable;
};

LINK_ENTITY_TO_CLASS("env_cable", EnvCable)