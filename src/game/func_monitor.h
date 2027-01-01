/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "entities.h"
#include <memory>

class Monitor;

class FuncMonitor : public Entity
{
public:
    void Spawn(const EntityData& entData) override;
    void SetEnabled(bool state) override;
    bool IsRenderable() const override;
    bool IsCollidable() const override;

    std::shared_ptr<Monitor> GetHandle()
    {
        return m_handle;
    }

private:
    std::shared_ptr<Monitor> m_handle;
};