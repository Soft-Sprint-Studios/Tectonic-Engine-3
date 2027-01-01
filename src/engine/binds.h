/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "input.h"
#include <string>
#include <unordered_map>
#include <SDL3/SDL.h>

namespace Binds
{
    void Init();
    void Save();
    void Update(const Input& input);

    void SetBind(const std::string& keyName, const std::string& command);
    void Unbind(const std::string& keyName);
} // namespace Binds