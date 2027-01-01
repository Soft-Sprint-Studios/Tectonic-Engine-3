/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "fade.h"

class EnvFade : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_duration = GetFloat("duration", 2.0f);
        m_holdTime = GetFloat("holdtime", 0.0f);

        glm::vec3 col = GetVector("rendercolor", {0, 0, 0});
        float alpha = GetFloat("renderamt", 255.0f) / 255.0f;
        m_fadeColor = glm::vec4(col / 255.0f, alpha);
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        Entity::AcceptInput(input, param);
        if (input == "Fade")
        {
            bool fadeIn = HasSpawnFlag(2);
            Fade::Start(m_fadeColor, m_duration, m_holdTime, fadeIn);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_duration = 2.0f;
    float m_holdTime = 0.0f;
    glm::vec4 m_fadeColor{0, 0, 0, 1};
};

LINK_ENTITY_TO_CLASS("env_fade", EnvFade)