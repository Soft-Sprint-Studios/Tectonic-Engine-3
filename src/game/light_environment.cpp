/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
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
