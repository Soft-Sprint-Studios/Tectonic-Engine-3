/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "timing.h"

class FuncButton : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_delay = GetFloat("wait", 0.0f);
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(FuncButton, m_delay, FieldType::Float));
        AddSaveField(DATA_FIELD(FuncButton, m_nextUseTime, FieldType::Float));
    }

    void OnPress(Entity* activator) override
    {
        if (!IsEnabled() || Time::TotalTime() < m_nextUseTime)
            return;

        FireOutput("OnPressed");
        m_nextUseTime = (float)Time::TotalTime() + m_delay;
    }

    bool IsCollidable() const override
    {
        return true;
    }

    bool IsRenderable() const override
    {
        return true;
    }

private:
    float m_delay = 0.0f;
    float m_nextUseTime = 0.0f;
};

LINK_ENTITY_TO_CLASS("func_button", FuncButton)