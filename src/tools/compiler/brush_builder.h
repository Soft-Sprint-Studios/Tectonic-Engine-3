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
#include "bake_albedo.h"
#include "bmap.h"
#include "map_format.h"
#include <string>
#include <vector>
#include <glm/glm.hpp>

namespace Compiler
{
    struct StaticModelGeometry
    {
        uint32_t staticModelIndex = 0;
        std::vector<glm::vec3> positions;
        std::vector<glm::vec3> normals;
        std::vector<glm::vec2> uvs;
        std::vector<uint32_t> indices;
        std::vector<int> triTexIndex;
        bool hasUVs = false;
        bool hasNormals = false;
    };

    struct BuildResult
    {
        BMAP::MapData map;
        std::vector<float> drawCallLightmapScale;
        std::vector<float> staticModelLightmapScale;
        std::vector<StaticModelGeometry> staticModelGeoms;
        float smoothAngle = 46.0f;
    };

    glm::vec3 ForwardFromAngles(const glm::vec3& angles);
    BuildResult BuildGeometry(const MapFormat::MapFile& src, const std::string& assetBaseDir, float smoothAngle = 46.0f,
                              BakeTextureSet* textureSet = nullptr);

    glm::mat4 BrushModelWorldTransform(const BMAP::MapData& map, uint32_t index);
} // namespace Compiler
