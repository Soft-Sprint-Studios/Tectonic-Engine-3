/* SPDX-License-Identifier: 0BSD */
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
