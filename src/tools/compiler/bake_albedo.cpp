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
#include "bake_albedo.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace Compiler
{
    namespace
    {
        std::string ToLower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            std::replace(s.begin(), s.end(), '\\', '/');
            return s;
        }

        bool EndsWith(const std::string& s, const std::string& suffix)
        {
            return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        std::string Basename(const std::string& path)
        {
            size_t slash = path.find_last_of('/');
            return (slash == std::string::npos) ? path : path.substr(slash + 1);
        }

        bool TryLoadDDS(const std::string& path, BakeTexture& out)
        {
            std::ifstream f(path, std::ios::binary);
            if (!f.is_open())
                return false;
            std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            if (bytes.size() < 128 || std::memcmp(bytes.data(), "DDS ", 4) != 0)
                return false;
            auto rd = [&bytes](size_t offset) { return *reinterpret_cast<const uint32_t*>(bytes.data() + offset); };
            uint32_t w = rd(16);
            uint32_t h = rd(12);
            if (w == 0 || h == 0)
                return false;

            uint32_t fourCC = rd(84);
            uint32_t dataOffset = 128;
            uint32_t blockSize = 16;
            bool compressed = true;

            if (fourCC == 0x30315844) // 'DX10' extension header
            {
                if (bytes.size() < 148)
                    return false;
                dataOffset = 148;
                switch (rd(128))
                {
                case 71:
                case 72:
                    out.format = BakeTexFormat::BC1_SRGB;
                    blockSize = 8;
                    break;
                case 74:
                case 75:
                    out.format = BakeTexFormat::BC2_SRGB;
                    break;
                case 77:
                case 78:
                    out.format = BakeTexFormat::BC3_SRGB;
                    break;
                case 98:
                case 99:
                    out.format = BakeTexFormat::BC7_SRGB;
                    break;
                case 28:
                    out.format = BakeTexFormat::RGBA8;
                    compressed = false;
                    break;
                case 29:
                default:
                    out.format = BakeTexFormat::RGBA8_SRGB;
                    compressed = false;
                    break;
                }
            }
            else if (fourCC == 0x31545844)
            {
                out.format = BakeTexFormat::BC1_SRGB;
                blockSize = 8;
            }
            else if (fourCC == 0x33545844)
            {
                out.format = BakeTexFormat::BC2_SRGB;
            }
            else if (fourCC == 0x35545844)
            {
                out.format = BakeTexFormat::BC3_SRGB;
            }
            else
            {
                out.format = BakeTexFormat::RGBA8_SRGB;
                compressed = false;
            }

            size_t mip0Bytes =
                compressed ? (static_cast<size_t>((w + 3) / 4) * ((h + 3) / 4) * blockSize) : (static_cast<size_t>(w) * h * 4);
            if (dataOffset + mip0Bytes > bytes.size())
                return false;
            out.width = w;
            out.height = h;
            out.data.assign(bytes.begin() + static_cast<std::ptrdiff_t>(dataOffset),
                            bytes.begin() + static_cast<std::ptrdiff_t>(dataOffset + mip0Bytes));
            return true;
        }

    } // namespace

    void BakeTextureSet::Init(const std::string& dir)
    {
        if (assetDir == dir && !textures.empty())
            return;
        assetDir = dir;
        textures.clear();
        m_paths.clear();
        m_byKey.clear();
        m_byPath.clear();

        BakeTexture white;
        white.data = {255, 255, 255, 255};
        textures.push_back(std::move(white));

        namespace fs = std::filesystem;
        fs::path texRoot = fs::path(dir) / "textures";
        std::error_code ec;
        if (!fs::exists(texRoot, ec))
            return;
        for (auto it = fs::recursive_directory_iterator(texRoot, fs::directory_options::skip_permission_denied, ec);
             it != fs::recursive_directory_iterator(); it.increment(ec))
        {
            if (ec)
                break;
            if (!it->is_regular_file(ec))
                continue;
            std::string ext = ToLower(it->path().extension().string());
            if (ext != ".dds")
                continue;
            std::string rel = ToLower(fs::relative(it->path(), texRoot, ec).string());
            size_t dot = rel.find_last_of('.');
            if (dot == std::string::npos)
                continue;
            std::string stem = rel.substr(0, dot);
            std::string absPath = it->path().string();

            if (EndsWith(stem, "_diffuse"))
            {
                std::string base = stem.substr(0, stem.size() - 8);
                auto slot = m_paths.find(base);
                if (slot == m_paths.end() || ext == ".dds")
                    m_paths[base] = absPath;
            }
            else
            {
                auto slot = m_paths.find(stem);
                if (slot == m_paths.end() || ext == ".dds")
                    m_paths[stem] = absPath;
            }
        }
    }

    int BakeTextureSet::Add(BakeTexture tex)
    {
        if (textures.size() >= kMaxBakeTextures)
            return -1;
        textures.push_back(std::move(tex));
        return static_cast<int>(textures.size()) - 1;
    }

    int BakeTextureSet::LoadFile(const std::string& path)
    {
        auto byPath = m_byPath.find(path);
        if (byPath != m_byPath.end())
            return byPath->second;
        BakeTexture tex;
        bool ok = EndsWith(ToLower(path), ".dds") && TryLoadDDS(path, tex);
        int idx = ok ? Add(std::move(tex)) : -1;
        m_byPath[path] = idx;
        return idx;
    }

    int BakeTextureSet::LoadMaterial(const std::string& material)
    {
        std::string key = ToLower(material);
        if (key.empty() || key == "null")
            return -1;
        auto cached = m_byKey.find(key);
        if (cached != m_byKey.end())
            return cached->second;

        std::string resolved;
        for (const std::string& k : {key, Basename(key), "decals/" + key})
        {
            if (k.empty())
                continue;
            auto it = m_paths.find(k);
            if (it != m_paths.end())
            {
                resolved = it->second;
                break;
            }
        }

        int idx = resolved.empty() ? -1 : LoadFile(resolved);
        m_byKey[key] = idx;
        return idx;
    }

} // namespace Compiler
