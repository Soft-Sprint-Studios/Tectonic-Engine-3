/* SPDX-License-Identifier: 0BSD */
#include "monitors.h"

Monitor::Monitor(const MonitorDef& def) : m_def(def)
{
}

namespace Monitors
{
    static std::vector<std::shared_ptr<Monitor>> s_monitors;

    void Update()
    {
        for (auto it = s_monitors.begin(); it != s_monitors.end();)
            if (it->use_count() <= 1)
                it = s_monitors.erase(it);
            else
                ++it;
    }

    void Clear()
    {
        s_monitors.clear();
    }

    std::shared_ptr<Monitor> CreateMonitor(const MonitorDef& def)
    {
        auto m = std::make_shared<Monitor>(def);
        s_monitors.push_back(m);
        return m;
    }

    const std::vector<std::shared_ptr<Monitor>>& GetActiveMonitors()
    {
        return s_monitors;
    }
} // namespace Monitors