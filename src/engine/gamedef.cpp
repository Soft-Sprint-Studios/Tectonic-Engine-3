/* SPDX-License-Identifier: 0BSD */
#include "gamedef.h"
#include "filesystem.h"
#include "console.h"
#include <sstream>

namespace Gamedef
{
    static std::string s_startingMap = "";
    static std::string s_gameName = "Tectonic Engine 3";

    void Init()
    {
        std::string content = Filesystem::ReadText("gamedef.txt");
        if (content.empty())
        {
            Console::Warn("gamedef.txt not found.");
            return;
        }

        std::stringstream ss(content);
        std::string line;
        while (std::getline(ss, line))
        {
            if (line.empty())
                continue;

            if (line.find("startmap") != std::string::npos)
            {
                size_t firstQuote = line.find('\"');
                size_t secondQuote = line.find('\"', firstQuote + 1);
                if (firstQuote != std::string::npos && secondQuote != std::string::npos)
                    s_startingMap = line.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            }

            if (line.find("gamename") != std::string::npos)
            {
                size_t firstQuote = line.find('\"');
                size_t secondQuote = line.find('\"', firstQuote + 1);
                if (firstQuote != std::string::npos && secondQuote != std::string::npos)
                    s_gameName = line.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            }
        }
    }

    std::string GetStartingMap()
    {
        return s_startingMap;
    }

    std::string GetGameName()
    {
        return s_gameName;
    }
} // namespace Gamedef