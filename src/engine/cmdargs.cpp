/* SPDX-License-Identifier: 0BSD */
#include "cmdargs.h"
#include "console.h"
#include <vector>

namespace CommandLine
{
    static std::vector<std::string> s_args;

    void Init(int argc, char** argv)
    {
        for (int i = 0; i < argc; i++)
            s_args.push_back(argv[i]);
    }

    int FindParm(const std::string& parm)
    {
        for (size_t i = 1; i < s_args.size(); i++)
            if (s_args[i] == parm)
                return (int)i;
        return 0;
    }

    bool HasParm(const std::string& parm)
    {
        return FindParm(parm) != 0;
    }

    std::string GetValue(const std::string& parm, const std::string& defaultVal)
    {
        int idx = FindParm(parm);
        if (idx != 0 && (size_t)idx + 1 < s_args.size())
        {
            // dont return the next param if itss another flag
            if (s_args[idx + 1][0] != '-' && s_args[idx + 1][0] != '+')
                return s_args[idx + 1];
        }
        return defaultVal;
    }

    void ExecuteInitialCommands()
    {
        for (size_t i = 1; i < s_args.size(); i++)
        {
            if (s_args[i][0] == '+')
            {
                std::string cmd = s_args[i].substr(1);

                // append arguments following the command until the next flag
                for (size_t j = i + 1; j < s_args.size(); j++)
                {
                    if (s_args[j][0] == '+' || s_args[j][0] == '-')
                        break;
                    cmd += " " + s_args[j];
                }

                Console::Execute(cmd);
            }
        }
    }
} // namespace CommandLine