/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include "r_texture.h"

class Resources
{
public:
    static std::shared_ptr<R_Texture> LoadTexture(const std::string& path, bool srgb = true);
    static void UnloadUnused();
    static void Clear();

private:
    static std::unordered_map<std::string, std::shared_ptr<R_Texture>> s_textures;
};