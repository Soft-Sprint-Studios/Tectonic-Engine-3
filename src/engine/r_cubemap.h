/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <cstdint>

class Renderer;
class Camera;

namespace R_Cubemap
{
    uint32_t CreateFromFiles(const std::string& basePath);
    void BuildProbes(const std::string& mapName, Renderer* renderer);
    void Release(uint32_t id);
} // namespace R_Cubemap