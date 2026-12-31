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
#include "baker.h"
#include <vector>
#include <glm/glm.hpp>

namespace Compiler
{
    bool BakeWithVulkanRT(const std::vector<glm::vec3>& rayPositions, const std::vector<uint32_t>& rayIndices,
                          const std::vector<BakeTriData>& triData, uint32_t lmWidth, uint32_t lmHeight,
                          const std::vector<BakeTexelInput>& texels, const std::vector<BakeLight>& lights, const BakeOptions& opts,
                          const BakeTextureSet& textureSet, std::vector<glm::vec4>& outColor, std::vector<glm::vec4>& outDir,
                          std::vector<glm::vec4>& outAlbedo);
}
