/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "dynamic_light.h"
#include "lightstyles.h"

class LightDynamicPoint : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        glm::vec4 colorData = GetVector4("color", glm::vec4(255.0f, 255.0f, 255.0f, 200.0f));
        m_baseColor = glm::vec3(colorData.x, colorData.y, colorData.z) / 255.0f;
        m_baseColor *= (colorData.w / 255.0f) * 2.0f;

        float radius = GetFloat("radius", 15.0f);

        m_light = DynamicLights::CreatePointLight(GetOrigin(), m_baseColor, radius);
        if (m_light)
        {
            m_light->SetActive(IsEnabled());
            auto& def = const_cast<DynamicLightDef&>(m_light->GetDef());
            def.castsShadows = HasSpawnFlag(2);
            def.isStaticShadow = HasSpawnFlag(4);
            def.volumetricIntensity = GetFloat("volumetric_intensity", 0.0f);
            def.volumetricSteps = GetInt("volumetric_steps", 32);
        }
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(LightDynamicPoint, m_baseColor, FieldType::Vec3));
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);
        if (m_light)
            m_light->SetActive(state);
    }

    void Think(float deltaTime) override
    {
        Entity::Think(deltaTime);
        if (m_light)
        {
            m_light->SetPosition(GetOrigin());

            int styleIndex = GetInt("style", 0);
            float mod = LightStyles::GetModifier(styleIndex);
            m_light->GetDef().color = m_baseColor * mod;
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    std::shared_ptr<DynamicLight> m_light;
    glm::vec3 m_baseColor;
};

LINK_ENTITY_TO_CLASS("light_dynamic_point", LightDynamicPoint)