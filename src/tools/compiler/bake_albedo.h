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
