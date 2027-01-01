/* SPDX-License-Identifier: 0BSD */
#include "entities.h"

class FuncBrush : public Entity
{
public:
    bool IsRenderable() const override
    {
        return IsEnabled();
    }

    bool IsCollidable() const override
    {
        return IsEnabled();
    }
};

LINK_ENTITY_TO_CLASS("func_brush", FuncBrush)