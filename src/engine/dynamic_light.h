/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <vector>

enum class LightType
{
    Point,
    Spot
};

struct DynamicLightDef
{
    LightType type;
    glm::vec3 color;
    float radius;
    float innerAngle;
    float outerAngle;

    float volumetricIntensity = 0.0f;
    int volumetricSteps = 32;

    bool castsShadows = false;
    bool isStaticShadow = false;
    bool shadowRendered = false;
    int shadowLayer = -1;

    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);
};

class DynamicLight
{
public:
    DynamicLight(const DynamicLightDef& def, const glm::vec3& position);

    void SetActive(bool active);
    void SetPosition(const glm::vec3& position);
    void SetDirection(const glm::vec3& direction);

    bool IsActive() const;
    DynamicLightDef& GetDef();
    const glm::vec3& GetPosition() const;
    const glm::vec3& GetDirection() const;

private:
    DynamicLightDef m_def;
    glm::vec3 m_position;
    glm::vec3 m_direction;
    bool m_active;
};

namespace DynamicLights
{
    void Update();
    void Shutdown();
    void Clear();

    std::shared_ptr<DynamicLight> CreatePointLight(const glm::vec3& position, const glm::vec3& color, float radius);
    std::shared_ptr<DynamicLight> CreateSpotLight(const glm::vec3& position, const glm::vec3& direction, const glm::vec3& color,
                                                  float radius, float innerAngle, float outerAngle);

    const std::vector<std::shared_ptr<DynamicLight>>& GetActiveLights();
} // namespace DynamicLights