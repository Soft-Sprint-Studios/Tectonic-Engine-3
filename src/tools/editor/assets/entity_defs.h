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
