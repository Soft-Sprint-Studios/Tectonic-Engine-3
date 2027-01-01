/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "particles.h"
#include "physics.h"
#include <random>
#include <cmath>

class FuncPrecipitation : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        std::string type = "rain";
        if (GetInt("preciptype", 0) == 1)
            type = "snow";

        m_sys = Particles::CreateSystem(type, GetOrigin());

        if (HasPhysObject() && m_sys && GetPhysicsAABB(m_mins, m_maxs))
        {
            float height = m_maxs.y - m_mins.y;
            auto& def = m_sys->GetDef();
            float avgSpeed = (def.minSpeed + def.maxSpeed) * 0.5f;
            float g = 9.81f * def.gravity;

            if (g > 0.001f)
                def.lifetime = (-avgSpeed + std::sqrt(avgSpeed * avgSpeed + 2.0f * g * height)) / g;
            else
                def.lifetime = height / std::max(0.01f, avgSpeed);

            m_sys->SetAngles({-90, 0, 0});
            m_sys->SetActive(IsEnabled());
        }
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);
        if (m_sys)
            m_sys->SetActive(state);
    }

    void Think(float deltaTime) override
    {
        if (m_sys && m_sys->GetDef().rate > 0)
        {
            static std::mt19937 gen(std::random_device{}());
            std::uniform_real_distribution<float> distX(m_mins.x, m_maxs.x);
            std::uniform_real_distribution<float> distZ(m_mins.z, m_maxs.z);

            float x = distX(gen);
            float z = distZ(gen);
            m_sys->SetOrigin({x, m_maxs.y, z});
        }
    }

    bool IsRenderable() const override
    {
        return false;
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    std::shared_ptr<ParticleSystem> m_sys;
    glm::vec3 m_mins, m_maxs;
};

LINK_ENTITY_TO_CLASS("func_precipitation", FuncPrecipitation)