/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class LogicBranch : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_state = GetInt("InitialValue", 0) != 0;
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(LogicBranch, m_state, FieldType::Bool));
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "SetValue")
        {
            m_state = (std::stoi(param) != 0);
        }
        else if (input == "SetValueTest")
        {
            m_state = (std::stoi(param) != 0);
            Test();
        }
        else if (input == "Toggle")
        {
            m_state = !m_state;
        }
        else if (input == "ToggleTest")
        {
            m_state = !m_state;
            Test();
        }
        else if (input == "Test")
        {
            Test();
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    void Test()
    {
        if (m_state)
            FireOutput("OnTrue");
        else
            FireOutput("OnFalse");
    }

    bool m_state = false;
};

LINK_ENTITY_TO_CLASS("logic_branch", LogicBranch)