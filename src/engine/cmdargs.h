/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>

namespace CommandLine
{
    void Init(int argc, char** argv);

    bool HasParm(const std::string& parm);
    std::string GetValue(const std::string& parm, const std::string& defaultVal = "");

    void ExecuteInitialCommands();
} // namespace CommandLine