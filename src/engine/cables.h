/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <memory>

struct CableDef
{
    std::string targetEntity;
    glm::vec3 startPos;
    glm::vec3 endPos;
    float width = 0.05f;
    float slack = 1.0f;
    int segments = 16;
    bool active = true;
};

class Cable
{
public:
    Cable(const CableDef& def) : m_def(def)
    {
    }

    CableDef& GetDef()
    {
        return m_def;
    }

    bool IsActive() const
    {
        return m_def.active;
    }

    void SetActive(bool state)
    {
        m_def.active = state;
    }

private:
    CableDef m_def;
};

namespace Cables
{
    void Update();
    void Clear();

    std::shared_ptr<Cable> CreateCable(const CableDef& def);
    const std::vector<std::shared_ptr<Cable>>& GetActiveCables();
} // namespace Cables