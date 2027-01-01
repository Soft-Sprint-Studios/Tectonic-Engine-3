/* SPDX-License-Identifier: 0BSD */
#include "cvar.h"
#include "filesystem.h"
#include <fstream>
#include <sstream>

std::unordered_map<std::string, CVar*>& CVar::GetRegistry()
{
    static std::unordered_map<std::string, CVar*> s_registry;
    return s_registry;
}

CVar::CVar(const std::string& name, const std::string& defaultValue, const std::string& description, int flags, CVarCallback callback)
    : m_name(name), m_value(defaultValue), m_description(description), m_flags(flags), m_callback(callback)
{
    GetRegistry()[name] = this;
}

CVar* CVar::Find(const std::string& name)
{
    auto& registry = GetRegistry();
    auto it = registry.find(name);
    return (it != registry.end()) ? it->second : nullptr;
}

void CVar::Set(const std::string& name, const std::string& value)
{
    if (CVar* var = Find(name))
        var->SetValue(value);
}

int CVar::GetInt(const std::string& name, int defaultVal)
{
    CVar* var = Find(name);
    return var ? var->GetInt() : defaultVal;
}

float CVar::GetFloat(const std::string& name, float defaultVal)
{
    CVar* var = Find(name);
    return var ? var->GetFloat() : defaultVal;
}

std::string CVar::GetString(const std::string& name, const std::string& defaultVal)
{
    CVar* var = Find(name);
    return var ? var->GetString() : defaultVal;
}

void CVar::Init()
{
    std::string content = Filesystem::ReadText("cvars.txt");
    if (content.empty())
        return;

    std::stringstream ss(content);
    std::string line;
    while (std::getline(ss, line))
    {
        if (line.empty())
            continue;

        std::stringstream lineStream(line);
        std::string name, value;

        if (lineStream >> name >> value)
            Set(name, value);
    }
}

void CVar::Save()
{
    std::ofstream file(std::filesystem::path(Filesystem::GetFullPath("cvars.txt")));
    if (!file.is_open())
        return;

    for (auto const& [name, cvar] : GetRegistry())
        if (cvar->m_flags & CVAR_SAVE)
            file << name << " " << cvar->m_value << "\n";
}