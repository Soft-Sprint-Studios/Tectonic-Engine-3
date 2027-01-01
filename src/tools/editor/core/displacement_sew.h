/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "map_format.h"
#include <vector>

namespace Editor
{
    struct SewResult
    {
        int seams = 0;
    };

    SewResult SewDisplacementFaces(std::vector<MapFormat::MapFace*> faces);
} // namespace Editor
