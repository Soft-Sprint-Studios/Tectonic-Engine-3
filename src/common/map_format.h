/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#include "entity_data.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <glm/glm.hpp>

namespace MapFormat
{
    struct MapDisplacement
    {
        int power = 2;
        std::string material2;
        std::vector<float> distances;
        std::vector<float> alphas;
    };

    struct MapFace
    {
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
        float distance = 0.0f;
        std::string material = "null";
        glm::vec3 uAxis{1.0f, 0.0f, 0.0f};
        glm::vec3 vAxis{0.0f, 0.0f, 1.0f};
        glm::vec2 scale{1.0f, 1.0f};
        glm::vec2 shift{0.0f, 0.0f};
        float rotation = 0.0f;
        float lightmapScale = 16.0f;
        uint32_t flags = 0;
        std::vector<glm::vec3> vertices;
        bool hasDisplacement = false;
        MapDisplacement displacement;
    };

    struct MapSolid
    {
        uint32_t id = 0;
        uint32_t visgroupId = 0;
        uint32_t groupId = 0;
        std::vector<MapFace> faces;
    };

    struct MapEntity
    {
        uint32_t id = 0;
        uint32_t visgroupId = 0;
        uint32_t groupId = 0;
        std::string className;
        glm::vec3 origin{0.0f};
        glm::vec3 angles{0.0f};
        std::unordered_map<std::string, std::string> keyvalues;
        std::vector<std::pair<std::string, EntityIO>> outputs;
        std::vector<MapSolid> solids;
    };

    struct MapVisgroup
    {
        uint32_t id = 0;
        std::string name;
        glm::ivec3 color{180, 180, 180};
        bool visible = true;
    };

    struct MapFile
    {
        int version = 1;
        std::unordered_map<std::string, std::string> properties;
        std::vector<MapVisgroup> visgroups;
        std::vector<MapEntity> entities;
        std::vector<MapSolid> worldSolids;
    };

    bool Parse(const std::string& text, MapFile& outMap, std::string& outError);
    std::string Serialize(const MapFile& map);
} // namespace MapFormat
