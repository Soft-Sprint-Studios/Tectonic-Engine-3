/* SPDX-License-Identifier: 0BSD */
#include "beams.h"

namespace Beams
{
    static std::vector<std::shared_ptr<Beam>> s_beams;

    void Update()
    {
        for (auto it = s_beams.begin(); it != s_beams.end();)
            if (it->use_count() <= 1)
                it = s_beams.erase(it);
            else
                ++it;
    }

    void Clear()
    {
        s_beams.clear();
    }

    std::shared_ptr<Beam> CreateBeam(const BeamDef& def)
    {
        auto b = std::make_shared<Beam>(def);
        s_beams.push_back(b);
        return b;
    }

    const std::vector<std::shared_ptr<Beam>>& GetActiveBeams()
    {
        return s_beams;
    }
} // namespace Beams