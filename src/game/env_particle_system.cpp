/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "particles.h"

class EnvParticleSystem : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_effect = GetValue("effect_name");
        m_sys = Particles::CreateSystem(m_effect, GetOrigin());
        if (m_sys)
        {
            glm::vec3 angles = GetVector("angles");
            m_sys->SetAngles(angles);
        }
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);
        if (m_sys)
            m_sys->SetActive(state);
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(EnvParticleSystem, m_effect, FieldType::String));
    }

private:
    std::string m_effect;
    std::shared_ptr<ParticleSystem> m_sys;
};

LINK_ENTITY_TO_CLASS("env_particle_system", EnvParticleSystem)