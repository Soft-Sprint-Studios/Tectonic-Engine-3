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
#include "dsp.h"
#include "filesystem.h"
#include <algorithm>
#include <sstream>
#include <string>
#include <unordered_map>

namespace DSP
{
    static std::unordered_map<int, ReverbParams> s_registry;

    void Init()
    {
        static const ReverbParams defaults[] = {
            {false, 0.00f, 0.50f, 0.00f, 1.0f, 1.00f, 0.0f}, // 0: Off / Dry
            {true, 0.48f, 0.45f, 0.22f, 1.0f, 0.85f, 12.0f}, // 1: Generic
            {true, 0.36f, 0.15f, 0.34f, 1.0f, 0.90f, 5.0f},  // 2: Metal
            {true, 0.72f, 0.25f, 0.42f, 1.0f, 0.95f, 18.0f}, // 3: Tunnel
            {true, 0.60f, 0.40f, 0.32f, 1.0f, 0.90f, 15.0f}, // 4: Chamber
            {true, 0.86f, 0.30f, 0.48f, 1.0f, 1.00f, 28.0f}, // 5: Cave
            {true, 0.28f, 0.58f, 0.18f, 1.0f, 0.75f, 8.0f},  // 6: Small Room
            {true, 0.80f, 0.50f, 0.38f, 1.0f, 1.00f, 25.0f}, // 7: Large Hall
            {true, 0.66f, 0.20f, 0.44f, 1.0f, 0.85f, 14.0f}, // 8: Sewer
            {true, 0.90f, 0.35f, 0.44f, 1.0f, 1.00f, 35.0f}, // 9: Hangar
            {true, 0.42f, 0.52f, 0.28f, 1.0f, 0.80f, 10.0f}  // 10: Basement
        };

        s_registry.clear();
        for (int i = 0; i < 11; ++i)
            s_registry[i] = defaults[i];

        std::string content = Filesystem::ReadText("dsp.def");
        if (content.empty())
            return;

        std::stringstream ss(content);
        std::string token;

        while (ss >> token)
        {
            if (token.front() == '\"' && token.size() >= 2)
            {
                int id = std::stoi(token.substr(1, token.size() - 2));
                ReverbParams p = (id == 0) ? defaults[0] : defaults[1];

                ss >> token; // {

                while (ss >> token && token != "}")
                {
                    if (token == "enabled")
                    {
                        int v = 1;
                        ss >> v;
                        p.enabled = (v != 0);
                    }
                    else if (token == "roomSize")
                    {
                        ss >> p.roomSize;
                    }
                    else if (token == "damping")
                    {
                        ss >> p.damping;
                    }
                    else if (token == "wet")
                    {
                        ss >> p.wet;
                    }
                    else if (token == "dry")
                    {
                        ss >> p.dry;
                    }
                    else if (token == "width")
                    {
                        ss >> p.width;
                    }
                    else if (token == "preDelayMs")
                    {
                        ss >> p.preDelayMs;
                    }
                    else if (token == "flDecayTime")
                    {
                        float v = 1.49f;
                        ss >> v;
                        p.roomSize = std::clamp((v - 0.3f) / 4.5f, 0.0f, 1.0f);
                    }
                    else if (token == "flGainHF")
                    {
                        float v = 0.5f;
                        ss >> v;
                        p.damping = std::clamp(1.0f - v, 0.0f, 0.95f);
                    }
                    else if (token == "flLateReverbGain")
                    {
                        float v = 1.26f;
                        ss >> v;
                        p.wet = std::clamp(v * 0.25f, 0.0f, 1.0f);
                    }
                    else if (token == "flLateReverbDelay")
                    {
                        float v = 0.011f;
                        ss >> v;
                        p.preDelayMs = std::clamp(v * 1000.0f, 0.0f, 100.0f);
                    }
                    else if (token == "flDiffusion")
                    {
                        ss >> p.width;
                    }
                }

                s_registry[id] = p;
            }
        }
    }

    const ReverbParams& GetPreset(int id)
    {
        auto it = s_registry.find(id);
        if (it != s_registry.end())
            return it->second;
        return s_registry[0];
    }
} // namespace DSP
