/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"
#include <set>

class FuncConveyor : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_speed = GetFloat("speed", 3.0f);

        glm::vec3 angles = GetVector("movedir", {0, 0, 0});

        float p = glm::radians(angles.x);
        float y = glm::radians(angles.y);
        float hX = cos(p) * cos(y);
        float hY = cos(p) * sin(y);
        float hZ = -sin(p);

        m_direction = glm::normalize(glm::vec3(hX, hZ, -hY));
    }

    void Touch(Entity* other) override
    {
        if (other)
            m_targets.insert(other);
    }

    void EndTouch(Entity* other) override
    {
        if (other)
            m_targets.erase(other);
    }

    void Think(float dt) override
    {
        for (auto* ent : m_targets)
            if (ent->IsPlayer())
                static_cast<Player*>(ent)->ApplyPushVelocity(m_direction * m_speed);
            else
                ent->SetOrigin(ent->GetOrigin() + (m_direction * m_speed * dt));
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_speed;
    glm::vec3 m_direction;
    std::set<Entity*> m_targets;
};

LINK_ENTITY_TO_CLASS("func_conveyor", FuncConveyor)