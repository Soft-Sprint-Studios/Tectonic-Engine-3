/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "timing.h"

class LogicTimer : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_refireTime = GetFloat("refire", 1.0f);
        m_nextFire = (float)Time::TotalTime() + m_refireTime;
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(LogicTimer, m_nextFire, FieldType::Float));
    }

    void Think(float deltaTime) override
    {
        if (Time::TotalTime() >= m_nextFire)
        {
            FireOutput("OnTimer");
            m_nextFire = (float)Time::TotalTime() + m_refireTime;
        }
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        Entity::AcceptInput(input, param);

        if (input == "SetTimer" && !param.empty())
            m_refireTime = std::stof(param);
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_refireTime = 1.0f;
    float m_nextFire = 0.0f;
};

LINK_ENTITY_TO_CLASS("logic_timer", LogicTimer)