/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QString>
#include <QStringList>
#include <map>
#include <string>
#include <vector>

namespace Editor
{
    struct SprinkleItemDef
    {
        std::string className = "env_model";
        float weight = 1.0f;
        std::string model;
        float scaleMin = 1.0f;
        float scaleMax = 1.0f;
        std::map<std::string, std::string> extraKeys;
    };

    struct SprinklePreset
    {
        std::string name;
        float gridSize = 2.0f;
        std::vector<SprinkleItemDef> items;
    };

    class SprinkleDefLibrary
    {
    public:
        void LoadFromGameDir(const QString& gameDir);
        const SprinklePreset* Find(const std::string& name) const;
        QStringList GetPresetNames() const;

    private:
        std::map<std::string, SprinklePreset> m_presets;
    };
} // namespace Editor
