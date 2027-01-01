/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class LogicCompare : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_value = GetFloat("InitialValue", 0.0f);
        m_compareValue = GetFloat("CompareValue", 0.0f);
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(LogicCompare, m_value, FieldType::Float));
        AddSaveField(DATA_FIELD(LogicCompare, m_compareValue, FieldType::Float));
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "SetValue")
            m_value = std::stof(param);
        else if (input == "SetCompareValue")
            m_compareValue = std::stof(param);
        else if (input == "Compare")
            DoCompare();
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    void DoCompare()
    {
        if (m_value == m_compareValue)
            FireOutput("OnEqualTo");
        else
            FireOutput("OnNotEqualTo");

        if (m_value > m_compareValue)
            FireOutput("OnGreaterThan");

        if (m_value < m_compareValue)
            FireOutput("OnLessThan");

        if (m_value >= m_compareValue)
            FireOutput("OnGreaterOrEqual");

        if (m_value <= m_compareValue)
            FireOutput("OnLessOrEqual");
    }

    float m_value = 0.0f;
    float m_compareValue = 0.0f;
};

LINK_ENTITY_TO_CLASS("logic_compare", LogicCompare)