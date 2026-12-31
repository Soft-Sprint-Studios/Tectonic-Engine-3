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
