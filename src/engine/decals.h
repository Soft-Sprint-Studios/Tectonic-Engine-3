/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <memory>

struct DecalDef
{
    glm::vec3 position;
    glm::vec3 normal;
    float size = 0.2f;
    std::string textureName;
    float lifetime = -1.0f;
};

class Decal
{
public:
    Decal(const DecalDef& def);
    const DecalDef& GetDef() const;
    glm::mat4 GetModelMatrix() const;
    bool Update(float dt);

private:
    DecalDef m_def;
    float m_elapsed = 0.0f;
};

namespace Decals
{
    void Update(float dt);
    void Clear();
    void Shutdown();

    void CreateDecal(const DecalDef& def);
    const std::vector<std::shared_ptr<Decal>>& GetActiveDecals();
} // namespace Decals