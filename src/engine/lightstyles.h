/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <vector>
#include <map>

struct LightStyle
{
    std::string pattern;
    float frameRate = 10.0f;
    bool interpolate = true;
};

namespace LightStyles
{
    void Init();
    void Update(float currentTime);

    float GetModifier(int index);
    void SetStyle(int index, const std::string& pattern, float frameRate = 10.0f, bool interpolate = true);
} // namespace LightStyles