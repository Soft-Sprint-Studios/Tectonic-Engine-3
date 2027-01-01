/* SPDX-License-Identifier: 0BSD */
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
