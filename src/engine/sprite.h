/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <memory>
#include <vector>

struct SpriteDef
{
    std::string textureName;
    glm::vec2 scale{1.0f, 1.0f};
    glm::vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    bool cylindrical = false;
};

class Sprite
{
public:
    Sprite(const SpriteDef& def, const glm::vec3& position);

    void SetActive(bool active);
    void SetPosition(const glm::vec3& position);
    void SetColor(const glm::vec4& color);
    void SetScale(const glm::vec2& scale);

    bool IsActive() const;
    SpriteDef& GetDef();
    const glm::vec3& GetPosition() const;

private:
    SpriteDef m_def;
    glm::vec3 m_position;
    bool m_active;
};

namespace Sprites
{
    void Update();
    void Shutdown();
    void Clear();

    std::shared_ptr<Sprite> CreateSprite(const glm::vec3& position, const std::string& texture);
    const std::vector<std::shared_ptr<Sprite>>& GetActiveSprites();
} // namespace Sprites