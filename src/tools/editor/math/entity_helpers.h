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
#include "entity_defs.h"
#include "map_format.h"
#include <QColor>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <sstream>
#include <string>

namespace Editor
{
    inline glm::vec3 ForwardFromAngles(const glm::vec3& angles)
    {
        float p = glm::radians(angles.x);
        float y = glm::radians(angles.y);
        return glm::normalize(glm::vec3(std::cos(p) * std::cos(y), -std::sin(p), std::cos(p) * std::sin(y)));
    }

    inline bool IsLightEntity(const MapFormat::MapEntity& e, const EntityDefLibrary& defs)
    {
        if (const EntityDef* def = defs.Find(e.className))
        {
            for (const auto& kd : def->keys)
                if (kd.type == "color_light")
                    return true;
        }
        return false;
    }

    inline glm::vec3 ParseLightColor(const MapFormat::MapEntity& e)
    {
        auto it = e.keyvalues.find("color");
        if (it == e.keyvalues.end())
            return glm::vec3(1.0f, 0.88f, 0.45f);
        float r = 255.0f, g = 255.0f, b = 255.0f;
        std::stringstream ss(it->second);
        ss >> r >> g >> b;
        return glm::clamp(glm::vec3(r, g, b) / 255.0f, glm::vec3(0.0f), glm::vec3(1.0f));
    }

    inline QColor ParseLightQColor(const MapFormat::MapEntity& e)
    {
        auto it = e.keyvalues.find("color");
        if (it == e.keyvalues.end())
            return QColor(255, 225, 110);
        float r = 255.0f, g = 255.0f, b = 255.0f;
        std::stringstream ss(it->second);
        ss >> r >> g >> b;
        return QColor(std::clamp(static_cast<int>(r), 0, 255), std::clamp(static_cast<int>(g), 0, 255),
                      std::clamp(static_cast<int>(b), 0, 255));
    }

    inline float ParseEntityFloat(const MapFormat::MapEntity& e, const std::string& key, float def)
    {
        auto it = e.keyvalues.find(key);
        if (it == e.keyvalues.end() || it->second.empty())
            return def;
        try
        {
            return std::stof(it->second);
        }
        catch (...)
        {
            return def;
        }
    }
} // namespace Editor
