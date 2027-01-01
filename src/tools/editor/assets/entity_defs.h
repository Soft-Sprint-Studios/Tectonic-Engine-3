/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QColor>
#include <QString>
#include <QStringList>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Editor
{
    struct EntityKeyDef
    {
        std::string name;
        std::string type = "string";
        std::string label;
        std::string defaultValue;
        std::vector<std::pair<std::string, std::string>> options;
    };

    struct EntityFlagDef
    {
        int bit = 1;
        std::string label;
    };

    struct EntityDef
    {
        std::string className;
        std::string base;
        bool isBase = false;
        bool isSolid = false;
        QColor color{80, 220, 110};
        float halfSize = 0.3f;
        std::vector<EntityKeyDef> keys;
        std::vector<EntityFlagDef> flags;
        QStringList inputs;
        QStringList outputs;
    };

    class EntityDefLibrary
    {
    public:
        void LoadFromGameDir(const QString& gameDir);
        const EntityDef* Find(const std::string& className) const;
        QStringList GetPointClassNames() const;
        QStringList GetSolidClassNames() const;

    private:
        std::map<std::string, EntityDef> m_defs;
    };
} // namespace Editor
