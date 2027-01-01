/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_texture.h"
#include <unordered_map>
#include <string>
#include <memory>

struct WaterDef
{
    std::shared_ptr<R_Texture> normalMap;
    std::shared_ptr<R_Texture> dudvMap;
    std::shared_ptr<R_Texture> flowMap;
    float flowSpeed = 0.05f;
};

class Waters
{
public:
    static void Init();
    static void LoadDefinitions(const std::string& path);
    static WaterDef* GetDefinition(const std::string& name);

private:
    static std::unordered_map<std::string, WaterDef> m_defs;
    static WaterDef m_fallback;
};