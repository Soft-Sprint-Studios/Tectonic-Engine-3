/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>

namespace Shake
{
    void Update(float dt);
    void AddShake(const glm::vec3& center, float amplitude, float frequency, float duration, float radius);

    glm::vec3 GetPositionOffset();
    glm::vec3 GetAngleOffset();
} // namespace Shake