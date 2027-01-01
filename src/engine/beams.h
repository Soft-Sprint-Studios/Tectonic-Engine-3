/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <memory>

struct BeamDef
{
    std::string endEntity;
    glm::vec3 startPos;
    glm::vec3 endPos;
    glm::vec3 color{1.0f};
    float width = 0.1f;
    bool active = true;
};

class Beam
{
public:
    Beam(const BeamDef& def) : m_def(def)
    {
    }

    BeamDef& GetDef()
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
    BeamDef m_def;
};

namespace Beams
{
    void Update();
    void Clear();

    std::shared_ptr<Beam> CreateBeam(const BeamDef& def);
    const std::vector<std::shared_ptr<Beam>>& GetActiveBeams();
} // namespace Beams