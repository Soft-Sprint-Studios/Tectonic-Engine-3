/* SPDX-License-Identifier: 0BSD */
#include "waters.h"
#include "resources.h"
#include "filesystem.h"
#include <sstream>
#include <algorithm>

std::unordered_map<std::string, WaterDef> Waters::m_defs;
WaterDef Waters::m_fallback;

void Waters::Init()
{
    m_fallback.normalMap = Resources::LoadTexture("textures/water_normal.dds", false);
    m_fallback.dudvMap = Resources::LoadTexture("textures/water_dudv.dds", false);
    m_fallback.flowMap = nullptr;
    m_fallback.flowSpeed = 0.05f;
}

void Waters::LoadDefinitions(const std::string& path)
{
    std::string content = Filesystem::ReadText(path);
    if (content.empty())
        return;

    std::stringstream ss(content);
    std::string token;

    while (ss >> token)
    {
        if (token.front() == '\"')
        {
            std::string matName = token.substr(1, token.size() - 2);
            std::transform(matName.begin(), matName.end(), matName.begin(), ::tolower);

            WaterDef def = m_fallback;
            ss >> token; // {

            while (ss >> token && token != "}")
            {
                if (token == "normal")
                {
                    ss >> token;
                    ss >> token;
                    def.normalMap = Resources::LoadTexture("textures/" + token.substr(1, token.size() - 2), false);
                }
                else if (token == "dudv")
                {
                    ss >> token;
                    ss >> token;
                    def.dudvMap = Resources::LoadTexture("textures/" + token.substr(1, token.size() - 2), false);
                }
                else if (token == "flow")
                {
                    ss >> token;
                    ss >> token;
                    def.flowMap = Resources::LoadTexture("textures/" + token.substr(1, token.size() - 2), false);
                }
                else if (token == "flowspeed")
                {
                    ss >> token;
                    ss >> def.flowSpeed;
                }
            }
            m_defs[matName] = def;
        }
    }
}

WaterDef* Waters::GetDefinition(const std::string& name)
{
    auto it = m_defs.find(name);
    if (it != m_defs.end())
        return &it->second;
    return &m_fallback;
}