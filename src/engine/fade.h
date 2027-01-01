/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>

namespace Fade
{
    void Update(float dt);
    void Start(const glm::vec4& color, float duration, float holdTime, bool fadeIn);

    glm::vec4 GetCurrentFade();
} // namespace Fade