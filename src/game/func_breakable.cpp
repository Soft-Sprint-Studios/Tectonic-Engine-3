/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "sound.h"

class FuncBreakable : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);
        m_health = GetFloat("health", 1.0f);
        m_breakSound = GetValue("break_sound", "sounds/glass_break.mp3");
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(FuncBreakable, m_health, FieldType::Float));
    }

    void TakeDamage(float damage, Entity* attacker) override
    {
        if (!IsEnabled())
            return;

        m_health -= damage;

        if (m_health <= 0)
            Break();
        else
            FireOutput("OnDamaged");
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        Entity::AcceptInput(input, param);
        if (input == "Break")
            Break();
    }

    bool IsRenderable() const override
    {
        return IsEnabled();
    }

    bool IsCollidable() const override
    {
        return IsEnabled();
    }

private:
    void Break()
    {
        FireOutput("OnBreak");

        Sound::AudioSource* snd = new Sound::AudioSource();
        snd->SetPosition(GetOrigin());
        snd->Play(m_breakSound);

        SetEnabled(false);
    }

    float m_health = 1.0f;
    std::string m_breakSound;
};

LINK_ENTITY_TO_CLASS("func_breakable", FuncBreakable)