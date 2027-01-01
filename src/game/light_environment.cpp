/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "dynamic_sky.h"

class LightEnvironment : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        glm::vec3 angles = GetVector("angles", {45, 45, 0});
        float p = glm::radians(angles.x);
        float y = glm::radians(angles.y);

        float hx = cos(p) * cos(y);
        float hy = cos(p) * sin(y);
        float hz = -sin(p);

        DynamicSky::SetSunDirection(glm::normalize(glm::vec3(-hx, -hz, -hy)));

        glm::vec4 lightData = GetVector4("color", glm::vec4(255, 255, 255, 200));
        glm::vec3 color = glm::vec3(lightData.x, lightData.y, lightData.z) / 255.0f;
        float intensity = lightData.w / 255.0f;

        DynamicSky::SetSunColor(color * intensity * 2.0f);
        DynamicSky::SetVolumetrics(GetFloat("volumetric_intensity", 0.0f), GetInt("volumetric_steps", 8));

        bool csm = GetInt("hascsm", 1) != 0;
        DynamicSky::SetHasSun(true);
        DynamicSky::SetCSM(csm);
    }

    bool IsCollidable() const override
    {
        return false;
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "Enable")
        {
            DynamicSky::SetHasSun(true);
            DynamicSky::SetEnabled(true);
        }
        if (input == "Disable")
        {
            DynamicSky::SetHasSun(false);
            DynamicSky::SetEnabled(false);
            DynamicSky::SetCSM(false);
        }
    }
};

LINK_ENTITY_TO_CLASS("light_environment", LightEnvironment)
