/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

namespace Importer
{
    enum class MipMode
    {
        Linear,
        SRGB,
        NormalMap
    };

    bool WriteDDS(const std::filesystem::path& path, int width, int height, const std::vector<uint8_t>& rgba, MipMode mipMode);
} // namespace Importer
