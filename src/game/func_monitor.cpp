/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "func_monitor.h"
#include "monitors.h"

void FuncMonitor::Spawn(const EntityData& entData)
{
    Entity::Spawn(entData);

    MonitorDef def;
    def.cameraName = GetValue("camera");
    def.resolution = GetInt("resolution", 512);
    def.grayscale = (GetInt("effects") == 1);
    def.isStatic = HasSpawnFlag(2);

    m_handle = Monitors::CreateMonitor(def);
}

void FuncMonitor::SetEnabled(bool state)
{
    Entity::SetEnabled(state);
    if (m_handle)
        m_handle->SetActive(state);
}

// Must be false because we render in r_monitors
bool FuncMonitor::IsRenderable() const
{
    return false;
}

bool FuncMonitor::IsCollidable() const
{
    return true;
}

LINK_ENTITY_TO_CLASS("func_monitor", FuncMonitor)