/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>

class Renderer;
class Camera;
class Input;

namespace Maps
{
    void Init(Renderer* renderer, Camera* camera, Input* input);
    void Load(const std::string& mapName);
    void Disconnect();
    std::string GetCurrentMapName();
    bool HasMapLoaded();
} // namespace Maps