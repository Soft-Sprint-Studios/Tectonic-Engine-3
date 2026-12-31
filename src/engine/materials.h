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
#include "r_texture.h"
#include <unordered_map>
#include <string>
#include <memory>

class Materials
{
public:
    static void Init();
    static void Clear();
    static std::shared_ptr<R_Texture> GetTexture(const std::string& name);
    static std::shared_ptr<R_Texture> GetNormalMap(const std::string& name);
    static std::shared_ptr<R_Texture> GetMRAOMap(const std::string& name);
    static std::shared_ptr<R_Texture> GetDefaultNormalMap();
    static std::shared_ptr<R_Texture> GetDefaultMRAOMap();

private:
    struct MaterialPaths
    {
        std::string diffusePath;
        std::string normalPath;
        std::string mraoPath;
    };

    static void CreateFallbackTexture();
    static void ScanTextures();
    static const MaterialPaths* FindEntry(const std::string& name);

    static std::unordered_map<std::string, MaterialPaths> m_entries;
    static std::shared_ptr<R_Texture> m_fallback;
    static std::shared_ptr<R_Texture> m_defaultNormal;
    static std::shared_ptr<R_Texture> m_defaultMrao;
};
