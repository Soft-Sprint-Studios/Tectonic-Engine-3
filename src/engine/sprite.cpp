/* SPDX-License-Identifier: 0BSD */
#include "sprite.h"

Sprite::Sprite(const SpriteDef& def, const glm::vec3& position) : m_def(def), m_position(position), m_active(true)
{
}

namespace Sprites
{
    static std::vector<std::shared_ptr<Sprite>> s_sprites;

    void Update()
    {
        for (auto it = s_sprites.begin(); it != s_sprites.end();)
            if (it->use_count() <= 1)
                it = s_sprites.erase(it);
            else
                ++it;
    }

    void Shutdown()
    {
        Clear();
    }

    void Clear()
    {
        s_sprites.clear();
    }

    std::shared_ptr<Sprite> CreateSprite(const glm::vec3& position, const std::string& texture)
    {
        SpriteDef def;
        def.textureName = texture;
        auto sprite = std::make_shared<Sprite>(def, position);
        s_sprites.push_back(sprite);
        return sprite;
    }

    const std::vector<std::shared_ptr<Sprite>>& GetActiveSprites()
    {
        return s_sprites;
    }
} // namespace Sprites

void Sprite::SetActive(bool active)
{
    m_active = active;
}

void Sprite::SetPosition(const glm::vec3& position)
{
    m_position = position;
}

void Sprite::SetColor(const glm::vec4& color)
{
    m_def.color = color;
}

void Sprite::SetScale(const glm::vec2& scale)
{
    m_def.scale = scale;
}

bool Sprite::IsActive() const
{
    return m_active;
}

SpriteDef& Sprite::GetDef()
{
    return m_def;
}

const glm::vec3& Sprite::GetPosition() const
{
    return m_position;
}