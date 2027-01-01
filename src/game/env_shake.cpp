/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "shake.h"

class EnvShake : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_amplitude = GetFloat("amplitude", 4.0f) * (1.0f / 32.0f);
        m_frequency = GetFloat("frequency", 2.5f);
        m_duration = GetFloat("duration", 1.0f);
        m_radius = GetFloat("radius", 500.0f) * (1.0f / 32.0f);
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "StartShake")
            Shake::AddShake(GetOrigin(), m_amplitude, m_frequency, m_duration, m_radius);
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_amplitude = 0.0f;
    float m_frequency = 0.0f;
    float m_duration = 0.0f;
    float m_radius = 0.0f;
};

LINK_ENTITY_TO_CLASS("env_shake", EnvShake)