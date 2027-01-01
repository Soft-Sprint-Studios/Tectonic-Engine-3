/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>

namespace Localization
{
    void Init();

    std::string Get(const std::string& key);
} // namespace Localization