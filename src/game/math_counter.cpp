/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class MathCounter : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_currentValue = GetFloat("startvalue", 0.0f);
        m_min = GetFloat("min", 0.0f);
        m_max = GetFloat("max", 10.0f);
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(MathCounter, m_currentValue, FieldType::Float));
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        float val = param.empty() ? 1.0f : std::stof(param);

        if (input == "Add")
        {
            UpdateValue(m_currentValue + val);
        }
        else if (input == "Subtract")
        {
            UpdateValue(m_currentValue - val);
        }
        else if (input == "Multiply")
        {
            UpdateValue(m_currentValue * val);
        }
        else if (input == "Divide")
        {
            if (val == 0.0f)
                return;

            UpdateValue(m_currentValue / val);
        }
        else if (input == "SetValue")
        {
            UpdateValue(val);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    void UpdateValue(float newVal)
    {
        m_currentValue = newVal;
        FireOutput("OutValue");

        if (m_currentValue >= m_max)
            FireOutput("OnHitMax");

        if (m_currentValue <= m_min)
            FireOutput("OnHitMin");
    }

    float m_currentValue, m_min, m_max;
};

LINK_ENTITY_TO_CLASS("math_counter", MathCounter)