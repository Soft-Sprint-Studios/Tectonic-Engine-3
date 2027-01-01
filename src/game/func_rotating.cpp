/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class FuncRotating : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_maxSpeed = GetFloat("speed", 100.0f);
        m_friction = GetFloat("fan_friction", 1.0f);

        if (HasSpawnFlag(4))
            m_axis = glm::vec3(1, 0, 0);
        else if (HasSpawnFlag(8))
            m_axis = glm::vec3(0, 0, 1);
        else
            m_axis = glm::vec3(0, 1, 0);

        if (HasSpawnFlag(2))
            m_maxSpeed *= -1.0f;

        if (IsEnabled())
            m_targetSpeed = m_maxSpeed;

        m_currentSpeed = m_targetSpeed;
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(FuncRotating, m_currentSpeed, FieldType::Float));
        AddSaveField(DATA_FIELD(FuncRotating, m_targetSpeed, FieldType::Float));
    }

    void Think(float deltaTime) override
    {
        // Acceleration/Deceleration
        if (m_currentSpeed != m_targetSpeed)
        {
            float accel = m_friction * 100.0f * deltaTime;

            if (m_currentSpeed < m_targetSpeed)
                m_currentSpeed = std::min(m_currentSpeed + accel, m_targetSpeed);
            else
                m_currentSpeed = std::max(m_currentSpeed - accel, m_targetSpeed);
        }

        if (std::abs(m_currentSpeed) > 0.01f)
        {
            glm::vec3 ang = GetAngles();
            ang += m_axis * m_currentSpeed * deltaTime;

            // Wrap angles
            ang = glm::mod(ang + 360.0f, 360.0f);
            SetAngles(ang);

            UpdatePhysicsTransform();
        }
    }

    void AcceptInput(const std::string& inputName, const std::string& parameter) override
    {
        if (inputName == "Start")
        {
            m_targetSpeed = m_maxSpeed;
            FireOutput("OnStarted");
        }
        else if (inputName == "Stop")
        {
            m_targetSpeed = 0.0f;
            FireOutput("OnStopped");
        }
        else if (inputName == "Toggle")
        {
            if (std::abs(m_targetSpeed) > 0.01f)
                AcceptInput("Stop", "");
            else
                AcceptInput("Start", "");
        }
        else if (inputName == "Reverse")
        {
            m_maxSpeed *= -1.0f;

            if (std::abs(m_targetSpeed) > 0.01f)
                m_targetSpeed = m_maxSpeed;
        }
    }

    bool IsRenderable() const override
    {
        return true;
    }

private:
    float m_currentSpeed = 0.0f;
    float m_targetSpeed = 0.0f;
    float m_maxSpeed = 0.0f;
    float m_friction = 1.0f;
    glm::vec3 m_axis;
};

LINK_ENTITY_TO_CLASS("func_rotating", FuncRotating)