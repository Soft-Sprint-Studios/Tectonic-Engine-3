/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"
#include "timing.h"

class TriggerLook : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_targetNameLook = GetValue("target");
        m_threshold = GetFloat("looktime", 0.9f);
        m_lookTimeRequired = GetFloat("lookduration", 0.5f);
        m_lookDist = GetFloat("lookdist", 15.0f);
        m_curLookTime = 0.0f;
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(TriggerLook, m_curLookTime, FieldType::Float));
        AddSaveField(DATA_FIELD(TriggerLook, m_targetNameLook, FieldType::String));
    }

    void Stay(Entity* other) override
    {
        if (other && other->IsPlayer())
        {
            auto targetEnt = EntityManager::FindEntityByName(m_targetNameLook);
            if (!targetEnt)
                return;

            Player* p = static_cast<Player*>(other);
            glm::vec3 targetOrigin = targetEnt->GetOrigin();
            glm::vec3 playerOrigin = p->GetOrigin();

            // Distance check
            float dist = glm::distance(targetOrigin, playerOrigin);
            if (dist > m_lookDist)
            {
                m_curLookTime = 0.0f;
                return;
            }

            // Gaze check
            glm::vec3 forward = p->GetViewForward();
            glm::vec3 toTarget = glm::normalize(targetOrigin - playerOrigin);
            float dot = glm::dot(forward, toTarget);

            if (dot >= m_threshold)
            {
                m_curLookTime += Time::DeltaTime();
                if (m_curLookTime >= m_lookTimeRequired)
                {
                    FireOutput("OnLookingAt");

                    if (HasSpawnFlag(2))
                        SetEnabled(false);
                    m_curLookTime = 0.0f;
                }
            }
            else
            {
                m_curLookTime = 0.0f;
            }
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    std::string m_targetNameLook;
    float m_threshold;
    float m_lookTimeRequired;
    float m_lookDist;
    float m_curLookTime;
};

LINK_ENTITY_TO_CLASS("trigger_look", TriggerLook)