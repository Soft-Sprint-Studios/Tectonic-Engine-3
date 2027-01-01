/* SPDX-License-Identifier: 0BSD */
#include "resources.h"

std::unordered_map<std::string, std::shared_ptr<R_Texture>> Resources::s_textures;

std::shared_ptr<R_Texture> Resources::LoadTexture(const std::string& path, bool srgb)
{
    auto it = s_textures.find(path);
    if (it != s_textures.end())
        return it->second;

    auto tex = std::make_shared<R_Texture>();
    if (tex->Load(path, srgb))
    {
        s_textures[path] = tex;
        return tex;
    }

    return nullptr;
}

void Resources::UnloadUnused()
{
    for (auto it = s_textures.begin(); it != s_textures.end();)
        if (it->second.use_count() <= 1)
            it = s_textures.erase(it);
        else
            ++it;
}

void Resources::Clear()
{
    s_textures.clear();
}