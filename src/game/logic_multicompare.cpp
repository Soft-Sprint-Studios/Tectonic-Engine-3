/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class LogicMulticompare : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_numInputs = GetInt("numinputs", 2);
        m_targetValue = GetFloat("TargetValue", 1.0f);
        m_modeAnd = (GetInt("ShouldSatisfyAll", 1) == 1);

        for (int i = 0; i < 16; ++i)
            m_currentValues[i] = 0.0f;

        m_lastFullState = false;
    }

    void OnSave() override
    {
        Entity::OnSave();
        for (int i = 0; i < 16; ++i)
        {
            AddSaveField(
                {FieldType::Float, "val_" + std::to_string(i), (size_t)(&((LogicMulticompare*)0)->m_currentValues[i]), sizeof(float)});
        }
        AddSaveField(DATA_FIELD(LogicMulticompare, m_lastFullState, FieldType::Bool));
    }

    void AcceptInput(const std::string& inputName, const std::string& parameter) override
    {
        Entity::AcceptInput(inputName, parameter);

        if (inputName.find("SetInput") == 0)
        {
            std::string indexStr = inputName.substr(8);
            int index = std::stoi(indexStr) - 1;

            if (index >= 0 && index < 16)
            {
                m_currentValues[index] = std::stof(parameter);
                EvaluateLogic();
            }
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    void EvaluateLogic()
    {
        bool currentState = false;

        if (m_modeAnd)
        {
            currentState = true;
            for (int i = 0; i < m_numInputs; ++i)
            {
                if (m_currentValues[i] != m_targetValue)
                {
                    currentState = false;
                    break;
                }
            }
        }
        else
        {
            currentState = false;
            for (int i = 0; i < m_numInputs; ++i)
            {
                if (m_currentValues[i] == m_targetValue)
                {
                    currentState = true;
                    break;
                }
            }
        }

        if (currentState != m_lastFullState)
        {
            if (currentState)
                FireOutput("OnTrue");
            else
                FireOutput("OnFalse");
            m_lastFullState = currentState;
        }
    }

    int m_numInputs;
    float m_targetValue;
    bool m_modeAnd;
    bool m_lastFullState;
    float m_currentValues[16];
};

LINK_ENTITY_TO_CLASS("logic_multicompare", LogicMulticompare)