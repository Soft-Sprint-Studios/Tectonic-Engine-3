/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "brush_builder.h"
#include <cstdint>

namespace Compiler
{
    struct AtlasOptions
    {
        float texelsPerUnit = 4.0f;
        uint32_t maxResolution = 4096;
        uint32_t padding = 4;
    };

    bool GenerateLightmapAtlas(BuildResult& build, const AtlasOptions& opts);
} // namespace Compiler
