/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "timing.h"
#include <random>

class TriggerChance : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_chance = GetFloat("chance", 50.0f);
        m_wait = GetFloat("wait", 1.0f);
        m_nextFireTime = 0.0f;
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(TriggerChance, m_nextFireTime, FieldType::Float));
    }

    void Touch(Entity* other) override
    {
        if (IsEnabled() && other && other->IsPlayer())
        {
            if (Time::TotalTime() >= m_nextFireTime)
            {
                CalculateChance();

                if (m_wait < 0.0f)
                    SetEnabled(false);
                else
                    m_nextFireTime = (float)Time::TotalTime() + m_wait;
            }
        }
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "Trigger")
        {
            if (IsEnabled())
                CalculateChance();
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    void CalculateChance()
    {
        static std::mt19937 gen(std::random_device{}());
        std::uniform_real_distribution<float> dist(0.0f, 100.0f);

        if (dist(gen) <= m_chance)
            FireOutput("OnPass");
        else
            FireOutput("OnFail");
    }

    float m_chance = 50.0f;
    float m_wait = 1.0f;
    float m_nextFireTime = 0.0f;
};

LINK_ENTITY_TO_CLASS("trigger_chance", TriggerChance)