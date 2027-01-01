/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <memory>

struct MonitorDef
{
    std::string cameraName;
    int resolution = 512;
    bool grayscale = false;
    bool isStatic = false;
    bool active = true;
};

class Monitor
{
public:
    Monitor(const MonitorDef& def);

    MonitorDef& GetDef()
    {
        return m_def;
    }

    bool IsActive() const
    {
        return m_def.active;
    }

    void SetActive(bool state)
    {
        m_def.active = state;
    }

    bool HasRenderedOnce() const
    {
        return m_hasRendered;
    }

    void SetRenderedOnce(bool state)
    {
        m_hasRendered = state;
    }

private:
    MonitorDef m_def;
    bool m_hasRendered = false;
};

namespace Monitors
{
    void Update();
    void Clear();

    std::shared_ptr<Monitor> CreateMonitor(const MonitorDef& def);
    const std::vector<std::shared_ptr<Monitor>>& GetActiveMonitors();
} // namespace Monitors