/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <glm/glm.hpp>

class Renderer;

namespace ScreenText
{
    void Add(const std::string& text, float x, float y, const glm::vec4& color, float fadeIn, float hold, float fadeOut, float scale);
    void Update(float dt);
    void Draw(Renderer* renderer);
    void Clear();
} // namespace ScreenText