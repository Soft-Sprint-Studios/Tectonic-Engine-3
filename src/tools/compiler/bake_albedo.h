/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "bmap.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Compiler
{
    constexpr size_t kMaxBakeTextures = 512;

    enum class BakeTexFormat
    {
        RGBA8,
        RGBA8_SRGB,
        BC1,
        BC1_SRGB,
        BC2,
        BC2_SRGB,
        BC3,
        BC3_SRGB,
        BC7,
        BC7_SRGB
    };

    struct BakeTexture
    {
        uint32_t width = 1;
        uint32_t height = 1;
        BakeTexFormat format = BakeTexFormat::RGBA8_SRGB;
        std::vector<uint8_t> data;
    };

    struct BakeTextureSet
    {
        std::vector<BakeTexture> textures;
        std::string assetDir;

        void Init(const std::string& dir);
        int LoadMaterial(const std::string& material);
        int Add(BakeTexture tex);

    private:
        std::unordered_map<std::string, std::string> m_paths;
        std::unordered_map<std::string, int> m_byKey;
        std::unordered_map<std::string, int> m_byPath;

        int LoadFile(const std::string& path);
    };
} // namespace Compiler
