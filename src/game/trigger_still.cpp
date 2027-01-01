/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "player.h"

class TriggerStill : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_waitTime = GetFloat("waittime", 3.0f);
        m_timer = 0.0f;
        m_fired = false;
    }

    void Think(float deltaTime) override
    {
        if (!m_playerInside || m_fired)
            return;

        auto ent = EntityManager::FindEntityByClass("info_player_start");
        if (!ent)
            return;

        auto player = std::dynamic_pointer_cast<Player>(ent);

        float distMoved = glm::distance(player->GetOrigin(), m_lastPlayerPos);

        if (distMoved < 0.01f)
        {
            m_timer += deltaTime;
            if (m_timer >= m_waitTime)
            {
                FireOutput("OnStill");
                m_fired = true;
            }
        }
        else
        {
            if (m_timer > 0.0f)
                FireOutput("OnMoving");
            m_timer = 0.0f;
        }

        m_lastPlayerPos = player->GetOrigin();
    }

    void Touch(Entity* other) override
    {
        if (other && other->IsPlayer())
        {
            m_playerInside = true;
            m_lastPlayerPos = other->GetOrigin();
        }
    }

    void EndTouch(Entity* other) override
    {
        if (other && other->IsPlayer())
        {
            m_playerInside = false;
            m_timer = 0.0f;
            m_fired = false;
        }
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(TriggerStill, m_timer, FieldType::Float));
        AddSaveField(DATA_FIELD(TriggerStill, m_fired, FieldType::Bool));
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    float m_waitTime = 3.0f;
    float m_timer = 0.0f;
    bool m_playerInside = false;
    bool m_fired = false;
    glm::vec3 m_lastPlayerPos{0.0f};
};

LINK_ENTITY_TO_CLASS("trigger_still", TriggerStill)