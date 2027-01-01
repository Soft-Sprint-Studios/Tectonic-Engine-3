/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "bake_albedo.h"
#include "brush_builder.h"
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

namespace Compiler
{
    struct BakeLight
    {
        glm::vec3 position{0.0f};
        int type = 0;
        glm::vec3 color{1.0f};
        float radius = 15.0f;
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        float innerCos = 0.866f;
        float outerCos = 0.707f;
    };

    struct BakeTexelInput
    {
        glm::vec4 posValid{0.0f};
        glm::vec4 normalPad{0.0f};
        glm::vec4 uvTex{0.0f, 0.0f, -1.0f, 0.0f};
        glm::vec4 uvTex2{0.0f, 0.0f, -1.0f, 0.0f};
    };

    struct BakeTriData
    {
        glm::vec4 normalHasLM{0.0f};
        glm::vec4 albedo{0.5f, 0.5f, 0.5f, 0.0f};
        glm::vec4 lmUV01{0.0f};
        glm::vec4 lmUV2Pad{0.0f};
    };

    struct BakeOptions
    {
        uint32_t giSamples = 64;
        uint32_t bounces = 2;
        uint32_t csmSun = 0;
    };

    bool BakeLightmaps(BuildResult& build, const BakeOptions& opts, BakeTextureSet& texSet);
} // namespace Compiler
