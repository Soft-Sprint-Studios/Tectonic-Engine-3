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
