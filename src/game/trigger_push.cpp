/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class TriggerPush : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_speed = GetFloat("speed", 12.5f);

        glm::vec3 angles = GetVector("movedir", {0, 0, 0});

        float p = glm::radians(angles.x);
        float y = glm::radians(angles.y);
        float hX = cos(p) * cos(y);
        float hY = cos(p) * sin(y);
        float hZ = -sin(p);

        glm::vec3 dir;
        dir.x = hX;
        dir.y = hZ;
        dir.z = -hY;

        m_pushDir = glm::normalize(dir);
    }

    void Stay(Entity* other) override
    {
        if (IsEnabled() && other && other->IsPlayer())
        {
            Player* p = static_cast<Player*>(other);
            p->ApplyPushVelocity(m_pushDir * m_speed);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_speed = 0.0f;
    glm::vec3 m_pushDir;
};

LINK_ENTITY_TO_CLASS("trigger_push", TriggerPush)