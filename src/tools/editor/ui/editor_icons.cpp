/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "editor_icons.h"
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>

namespace Editor
{
    QImage CreateLightIconImage(const QColor& tint, int size)
    {
        QImage img(size, size, QImage::Format_RGBA8888);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        float s = static_cast<float>(size) / 64.0f;

        QRadialGradient glow(32 * s, 26 * s, 26 * s);
        QColor g0 = tint;
        g0.setAlpha(190);
        QColor g1 = tint;
        g1.setAlpha(0);
        glow.setColorAt(0.0, g0);
        glow.setColorAt(0.55, QColor(tint.red(), tint.green(), tint.blue(), 80));
        glow.setColorAt(1.0, g1);
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(QRectF(4 * s, 0, 56 * s, 56 * s));

        QColor core = tint.lighter(150);
        QRadialGradient bulbGrad(28 * s, 20 * s, 18 * s);
        bulbGrad.setColorAt(0.0, QColor(255, 255, 255, 255));
        bulbGrad.setColorAt(0.45, core);
        bulbGrad.setColorAt(1.0, tint.darker(115));
        p.setPen(QPen(QColor(30, 30, 35, 230), 2.0f * s));
        p.setBrush(bulbGrad);
        p.drawEllipse(QRectF(17 * s, 9 * s, 30 * s, 30 * s));

        p.setBrush(QColor(190, 195, 205));
        p.drawRoundedRect(QRectF(23 * s, 37 * s, 18 * s, 14 * s), 3 * s, 3 * s);
        p.setPen(QPen(QColor(95, 100, 110), 1.6f * s));
        p.drawLine(QPointF(24 * s, 42 * s), QPointF(40 * s, 42 * s));
        p.drawLine(QPointF(24 * s, 46 * s), QPointF(40 * s, 46 * s));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(70, 72, 78));
        p.drawEllipse(QRectF(27 * s, 49 * s, 10 * s, 6 * s));

        return img;
    }

    QIcon CreateApplyTextureIcon()
    {
        QPixmap pm(32, 32);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);

        QPolygonF top, left, right;
        top << QPointF(16, 4) << QPointF(27, 10) << QPointF(16, 16) << QPointF(5, 10);
        left << QPointF(5, 10) << QPointF(16, 16) << QPointF(16, 28) << QPointF(5, 22);
        right << QPointF(27, 10) << QPointF(27, 22) << QPointF(16, 28) << QPointF(16, 16);

        p.setPen(QPen(QColor(255, 230, 150), 1.4));
        p.setBrush(QColor(245, 145, 50));
        p.drawPolygon(top);
        p.setBrush(QColor(225, 115, 35));
        p.drawPolygon(left);
        p.setBrush(QColor(195, 95, 25));
        p.drawPolygon(right);
        return QIcon(pm);
    }

    QIcon CreateToolIcon(EditorTool tool)
    {
        QPixmap pm(32, 32);
        pm.fill(Qt::transparent);

        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);

        switch (tool)
        {
        case EditorTool::Select:
        {
            QPolygonF arrow;
            arrow << QPointF(8, 5) << QPointF(8, 24) << QPointF(13, 19) << QPointF(17, 27) << QPointF(20, 25.5) << QPointF(16, 17.5)
                  << QPointF(22, 17.5);
            p.setPen(QPen(QColor(255, 255, 255), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(QColor(235, 130, 45));
            p.drawPolygon(arrow);
            break;
        }
        case EditorTool::Block:
        {
            QPolygonF top, left, right;
            top << QPointF(16, 4) << QPointF(27, 10) << QPointF(16, 16) << QPointF(5, 10);
            left << QPointF(5, 10) << QPointF(16, 16) << QPointF(16, 28) << QPointF(5, 22);
            right << QPointF(27, 10) << QPointF(27, 22) << QPointF(16, 28) << QPointF(16, 16);

            p.setPen(QPen(QColor(235, 235, 240), 1.2));
            p.setBrush(QColor(110, 195, 230));
            p.drawPolygon(top);
            p.setBrush(QColor(70, 145, 185));
            p.drawPolygon(left);
            p.setBrush(QColor(45, 105, 145));
            p.drawPolygon(right);
            break;
        }
        case EditorTool::Entity:
        {
            p.setPen(QPen(QColor(255, 235, 140), 1.6));
            p.setBrush(QColor(245, 195, 55));
            p.drawEllipse(QRectF(9, 4, 14, 14));
            p.setBrush(QColor(160, 165, 175));
            p.setPen(QPen(QColor(220, 220, 225), 1.2));
            p.drawRoundedRect(QRectF(12, 19, 8, 7), 2, 2);
            p.drawLine(16, 26, 16, 29);
            break;
        }
        case EditorTool::FaceEdit:
        {
            QPolygonF top, left, right;
            top << QPointF(16, 4) << QPointF(27, 10) << QPointF(16, 16) << QPointF(5, 10);
            left << QPointF(5, 10) << QPointF(16, 16) << QPointF(16, 28) << QPointF(5, 22);
            right << QPointF(27, 10) << QPointF(27, 22) << QPointF(16, 28) << QPointF(16, 16);

            p.setPen(QPen(QColor(180, 180, 190), 1.1));
            p.setBrush(QColor(80, 82, 90));
            p.drawPolygon(left);
            p.drawPolygon(right);
            p.setPen(QPen(QColor(255, 220, 130), 1.5));
            p.setBrush(QColor(235, 125, 45));
            p.drawPolygon(top);
            break;
        }
        case EditorTool::Decal:
        {
            p.setPen(QPen(QColor(230, 230, 235), 1.4));
            p.setBrush(QColor(70, 180, 150));
            p.drawRoundedRect(QRectF(6, 6, 20, 20), 3, 3);
            p.setPen(QPen(QColor(255, 255, 255), 2.2));
            p.drawLine(11, 11, 21, 21);
            p.drawLine(21, 11, 11, 21);
            break;
        }
        case EditorTool::VertexEdit:
        {
            p.setPen(QPen(QColor(150, 160, 175), 1.5));
            p.setBrush(QColor(60, 68, 80));
            QPolygonF shape;
            shape << QPointF(7, 8) << QPointF(24, 6) << QPointF(26, 24) << QPointF(6, 24);
            p.drawPolygon(shape);

            p.setPen(QPen(QColor(20, 20, 24), 1.0));
            p.setBrush(QColor(255, 255, 255));
            for (const QPointF& pt : shape)
                p.drawRect(QRectF(pt.x() - 2.8, pt.y() - 2.8, 5.6, 5.6));
            p.setBrush(QColor(255, 120, 40));
            p.drawRect(QRectF(24 - 3.2, 6 - 3.2, 6.4, 6.4));
            break;
        }
        case EditorTool::Clip:
        {
            p.setPen(QPen(QColor(160, 165, 175), 1.4));
            p.setBrush(QColor(65, 70, 80));
            p.drawRect(QRectF(6, 7, 20, 18));
            p.setPen(QPen(QColor(255, 85, 75), 2.4, Qt::DashLine, Qt::RoundCap));
            p.drawLine(3, 25, 29, 7);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255));
            p.drawEllipse(QPointF(5, 23.5), 2.6, 2.6);
            p.drawEllipse(QPointF(27, 8.5), 2.6, 2.6);
            break;
        }
        case EditorTool::Polygon:
        {
            QPolygonF tri;
            tri << QPointF(16, 6) << QPointF(27, 24) << QPointF(5, 22);
            p.setPen(QPen(QColor(130, 220, 175), 1.8));
            p.setBrush(QColor(55, 130, 95, 170));
            p.drawPolygon(tri);

            p.setPen(QPen(QColor(20, 20, 24), 1.0));
            p.setBrush(QColor(255, 255, 255));
            for (const QPointF& pt : tri)
                p.drawEllipse(pt, 3.2, 3.2);
            break;
        }
        case EditorTool::Sprinkle:
        {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(135, 225, 115));
            p.drawEllipse(QPointF(10, 10), 2.5, 2.5);
            p.drawEllipse(QPointF(21, 8), 2.0, 2.0);
            p.setBrush(QColor(255, 195, 75));
            p.drawEllipse(QPointF(16, 16), 3.0, 3.0);
            p.drawEllipse(QPointF(24, 18), 2.2, 2.2);
            p.setBrush(QColor(115, 195, 255));
            p.drawEllipse(QPointF(8, 22), 2.4, 2.4);
            p.drawEllipse(QPointF(18, 25), 2.6, 2.6);
            break;
        }
        }

        return QIcon(pm);
    }
} // namespace Editor
