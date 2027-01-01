/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "timing.h"

class FuncPendulum : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_speed = GetFloat("speed", 50.0f);
        m_distance = GetFloat("distance", 90.0f);

        if (HasSpawnFlag(4))
            m_axis = glm::vec3(1, 0, 0);
        else if (HasSpawnFlag(8))
            m_axis = glm::vec3(0, 1, 0);
        else
            m_axis = glm::vec3(0, 0, 1);

        m_baseAngles = GetAngles();
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(FuncPendulum, m_baseAngles, FieldType::Vec3));
    }

    void Think(float deltaTime) override
    {
        float time = (float)Time::TotalTime();
        float currentSwing = m_distance * sin(time * (m_speed * 0.1f));

        SetAngles(m_baseAngles + (m_axis * currentSwing));

        UpdatePhysicsTransform();
    }

    bool IsRenderable() const override
    {
        return true;
    }

private:
    float m_speed = 0.0f;
    float m_distance = 0.0f;
    glm::vec3 m_axis;
    glm::vec3 m_baseAngles;
};

LINK_ENTITY_TO_CLASS("func_pendulum", FuncPendulum)