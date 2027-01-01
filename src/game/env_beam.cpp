/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "beams.h"

class EnvBeam : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        BeamDef def;
        def.endEntity = GetValue("LightningEnd");
        def.width = GetFloat("width", 0.1f);

        glm::vec3 col = GetVector("rendercolor", {255, 255, 255});
        def.color = col / 255.0f;

        m_beam = Beams::CreateBeam(def);
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);
        if (m_beam)
            m_beam->SetActive(state);
    }

    void Think(float deltaTime) override
    {
        Entity::Think(deltaTime);

        if (m_beam)
        {
            m_beam->GetDef().startPos = GetOrigin();

            auto target = EntityManager::FindEntityByName(m_beam->GetDef().endEntity);
            if (target)
                m_beam->GetDef().endPos = target->GetOrigin();
            else
                m_beam->GetDef().endPos = GetOrigin();
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    std::shared_ptr<Beam> m_beam;
};

LINK_ENTITY_TO_CLASS("env_beam", EnvBeam)