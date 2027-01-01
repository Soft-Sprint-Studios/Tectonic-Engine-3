/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "screen_text.h"

class GameText : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_message = GetValue("message", "");
        m_x = GetFloat("x", -1.0f);
        m_y = GetFloat("y", -1.0f);

        glm::vec3 col = GetVector("color", {255, 255, 255});
        m_color = glm::vec4(col / 255.0f, 1.0f);

        m_fadeIn = GetFloat("fadein", 0.5f);
        m_holdTime = GetFloat("holdtime", 4.0f);
        m_fadeOut = GetFloat("fadeout", 0.5f);
        m_scale = GetFloat("scale", 1.0f);
    }

    void AcceptInput(const std::string& inputName, const std::string& parameter) override
    {
        Entity::AcceptInput(inputName, parameter);

        if (inputName == "Display")
        {
            if (IsEnabled() && !m_message.empty())
                ScreenText::Add(m_message, m_x, m_y, m_color, m_fadeIn, m_holdTime, m_fadeOut, m_scale);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    std::string m_message;
    float m_x, m_y;
    glm::vec4 m_color;
    float m_fadeIn, m_holdTime, m_fadeOut, m_scale;
};

LINK_ENTITY_TO_CLASS("game_text", GameText)