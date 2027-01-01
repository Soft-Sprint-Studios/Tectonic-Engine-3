/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>

class Renderer;

namespace Cubemap
{
    struct Probe
    {
        uint32_t id = 0;
        glm::vec3 origin{0.0f};
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    void Shutdown();
    void Clear();
    void LoadForMap(const std::string& mapName);
    void BuildCubemaps(const std::string& mapName, Renderer* renderer);

    const Probe* FindClosest(const glm::vec3& position);
    const std::vector<Probe>& GetProbes();
    void AddProbe(const Probe& probe);
} // namespace Cubemap