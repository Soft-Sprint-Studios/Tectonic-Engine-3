/* SPDX-License-Identifier: 0BSD */
#include "cables.h"

namespace Cables
{
    static std::vector<std::shared_ptr<Cable>> s_cables;

    void Update()
    {
        for (auto it = s_cables.begin(); it != s_cables.end();)
            if (it->use_count() <= 1)
                it = s_cables.erase(it);
            else
                ++it;
    }

    void Clear()
    {
        s_cables.clear();
    }

    std::shared_ptr<Cable> CreateCable(const CableDef& def)
    {
        auto c = std::make_shared<Cable>(def);
        s_cables.push_back(c);
        return c;
    }

    const std::vector<std::shared_ptr<Cable>>& GetActiveCables()
    {
        return s_cables;
    }
} // namespace Cables