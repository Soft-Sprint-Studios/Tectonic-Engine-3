/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <SDL3/SDL.h>

class Renderer;

namespace Console
{
    void Shutdown();

    void Log(const std::string& message);
    void Warn(const std::string& message);
    void Error(const std::string& message);

    void Execute(const std::string& command);

    void Draw(Renderer* renderer);
    bool HandleEvent(const SDL_Event& e);
    void Toggle();
    bool IsOpen();
} // namespace Console