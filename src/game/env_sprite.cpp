/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "sprite.h"

class EnvSprite : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_texturePath = GetValue("texture");
        m_sprite = Sprites::CreateSprite(GetOrigin(), m_texturePath);

        if (m_sprite)
        {
            auto& def = m_sprite->GetDef();
            def.cylindrical = (GetInt("rendermode") == 1);
            def.scale = glm::vec2(GetFloat("scale", 1.0f));

            glm::vec3 color = GetVector("rendercolor", {255, 255, 255});
            float alpha = GetFloat("renderamt", 255.0f);
            def.color = glm::vec4(color / 255.0f, alpha / 255.0f);
        }
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);
        if (m_sprite)
            m_sprite->SetActive(state);
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(EnvSprite, m_texturePath, FieldType::String));
    }

private:
    std::shared_ptr<Sprite> m_sprite;
    std::string m_texturePath;
};

LINK_ENTITY_TO_CLASS("env_sprite", EnvSprite)