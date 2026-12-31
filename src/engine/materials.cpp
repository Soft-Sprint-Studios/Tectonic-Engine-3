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
#include "materials.h"
#include "resources.h"
#include "filesystem.h"
#include "console.h"
#include <vector>
#include <algorithm>
#include <cctype>

std::unordered_map<std::string, Materials::MaterialPaths> Materials::m_entries;
std::shared_ptr<R_Texture> Materials::m_fallback;
std::shared_ptr<R_Texture> Materials::m_defaultNormal;
std::shared_ptr<R_Texture> Materials::m_defaultMrao;

namespace
{
    std::string ToLowerNorm(std::string s)
    {
        std::replace(s.begin(), s.end(), '\\', '/');
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    bool EndsWith(const std::string& s, const std::string& suffix)
    {
        return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
    }
} // namespace

void Materials::Init()
{
    CreateFallbackTexture();
    ScanTextures();
}

void Materials::Clear()
{
    m_entries.clear();
    CreateFallbackTexture();
}

void Materials::CreateFallbackTexture()
{
    const int size = 32;
    const int checkSize = 4;
    std::vector<uint8_t> data(size * size * 4);

    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            bool isPink = ((x / checkSize) + (y / checkSize)) % 2 == 0;
            int idx = (y * size + x) * 4;
            data[idx + 0] = isPink ? 255 : 0;
            data[idx + 1] = 0;
            data[idx + 2] = isPink ? 255 : 0;
            data[idx + 3] = 255;
        }
    }

    m_fallback = std::make_shared<R_Texture>();
    m_fallback->Create(size, size, data.data(), true);

    uint8_t normalData[] = {128, 128, 255, 255};
    m_defaultNormal = std::make_shared<R_Texture>();
    m_defaultNormal->Create(1, 1, normalData, false);

    uint8_t mraoData[] = {0, 128, 255, 255};
    m_defaultMrao = std::make_shared<R_Texture>();
    m_defaultMrao->Create(1, 1, mraoData, false);
}

void Materials::ScanTextures()
{
    m_entries.clear();
    const std::vector<std::string> files = Filesystem::ListAllFiles("textures/");

    for (const std::string& path : files)
    {
        std::string low = ToLowerNorm(path);
        if (low.rfind("textures/", 0) != 0)
            continue;

        size_t dot = low.find_last_of('.');
        if (dot == std::string::npos)
            continue;

        std::string ext = low.substr(dot);
        if (ext != ".dds")
            continue;

        std::string stem = low.substr(9, dot - 9);

        if (EndsWith(stem, "_diffuse"))
        {
            std::string base = stem.substr(0, stem.size() - 8);
            if (m_entries[base].diffusePath.empty() || ext == ".dds")
                m_entries[base].diffusePath = path;
        }
        else if (EndsWith(stem, "_normal"))
        {
            std::string base = stem.substr(0, stem.size() - 7);
            if (m_entries[base].normalPath.empty() || ext == ".dds")
                m_entries[base].normalPath = path;
        }
        else if (EndsWith(stem, "_mrao"))
        {
            std::string base = stem.substr(0, stem.size() - 5);
            if (m_entries[base].mraoPath.empty() || ext == ".dds")
                m_entries[base].mraoPath = path;
        }
        else if (EndsWith(stem, "_dudv") || EndsWith(stem, "_specular") || EndsWith(stem, "_height") || EndsWith(stem, "_flow"))
        {
            continue;
        }
        else
        {
            if (m_entries[stem].diffusePath.empty() || ext == ".dds")
                m_entries[stem].diffusePath = path;
        }
    }
}

const Materials::MaterialPaths* Materials::FindEntry(const std::string& name)
{
    if (name.empty())
        return nullptr;

    std::string key = ToLowerNorm(name);
    if (auto it = m_entries.find(key); it != m_entries.end())
        return &it->second;

    size_t slash = key.find_last_of('/');
    if (slash != std::string::npos)
    {
        std::string base = key.substr(slash + 1);
        if (auto it = m_entries.find(base); it != m_entries.end())
            return &it->second;
    }
    else
    {
        std::string decalKey = "decals/" + key;
        if (auto it = m_entries.find(decalKey); it != m_entries.end())
            return &it->second;
    }

    return nullptr;
}

std::shared_ptr<R_Texture> Materials::GetTexture(const std::string& name)
{
    if (name.empty())
        return m_fallback;

    if (const MaterialPaths* e = FindEntry(name))
    {
        if (!e->diffusePath.empty())
        {
            auto tex = Resources::LoadTexture(e->diffusePath, true);
            if (tex)
                return tex;
        }
    }

    std::string key = ToLowerNorm(name);
    const std::string candidates[] = {"textures/" + key + "_diffuse.dds", "textures/" + key + ".dds"};
    for (const auto& c : candidates)
    {
        if (Filesystem::Exists(c))
        {
            auto tex = Resources::LoadTexture(c, true);
            if (tex)
                return tex;
        }
    }

    Console::Warn("Texture missing in textures/: [" + name + "] - using fallback.");
    return m_fallback;
}

std::shared_ptr<R_Texture> Materials::GetNormalMap(const std::string& name)
{
    if (const MaterialPaths* e = FindEntry(name))
    {
        if (!e->normalPath.empty())
        {
            auto tex = Resources::LoadTexture(e->normalPath, false);
            if (tex)
                return tex;
        }
    }
    return m_defaultNormal;
}

std::shared_ptr<R_Texture> Materials::GetMRAOMap(const std::string& name)
{
    if (const MaterialPaths* e = FindEntry(name))
    {
        if (!e->mraoPath.empty())
        {
            auto tex = Resources::LoadTexture(e->mraoPath, false);
            if (tex)
                return tex;
        }
    }
    return m_defaultMrao;
}

std::shared_ptr<R_Texture> Materials::GetDefaultNormalMap()
{
    return m_defaultNormal;
}

std::shared_ptr<R_Texture> Materials::GetDefaultMRAOMap()
{
    return m_defaultMrao;
}
