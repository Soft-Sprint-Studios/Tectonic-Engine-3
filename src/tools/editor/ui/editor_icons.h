/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QColor>
#include <QIcon>
#include <QImage>
#include "document.h"

namespace Editor
{
    QIcon CreateToolIcon(EditorTool tool);
    QIcon CreateApplyTextureIcon();
    QImage CreateLightIconImage(const QColor& tint, int size = 64);
} // namespace Editor
