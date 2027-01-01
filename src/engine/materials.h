/* SPDX-License-Identifier: 0BSD */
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
