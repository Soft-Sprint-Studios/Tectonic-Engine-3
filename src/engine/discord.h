/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>

namespace Discord
{
    void Init();
    void Update();
    void Shutdown();
    void UpdatePresence(const std::string& details, const std::string& state);
} // namespace Discord