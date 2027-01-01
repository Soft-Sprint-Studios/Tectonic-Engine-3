/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "bmap.h"
#include <string>

namespace Compiler
{
    bool WriteBMAP(const BMAP::MapData& map, const std::string& outputPath);
}
