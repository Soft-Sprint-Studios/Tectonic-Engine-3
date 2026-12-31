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
#include "viewport_2d.h"
#include "document.h"
#include "editor_icons.h"
#include "entity_helpers.h"
#include <QLineF>
#include <QPainter>
#include <QPolygonF>
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{
    void Viewport2D::paintEvent(QPaintEvent*)
    {
        QPainter p(this);
        p.fillRect(rect(), QColor(24, 24, 27));

        float grid = m_doc->GetGridSize();
        while (grid * m_zoom < 8.0f)
            grid *= 2.0f;

        glm::vec2 topLeft = ScreenToPlane(QPointF(0, 0));
        glm::vec2 botRight = ScreenToPlane(QPointF(width(), height()));
        float minU = std::min(topLeft.x, botRight.x), maxU = std::max(topLeft.x, botRight.x);
        float minV = std::min(topLeft.y, botRight.y), maxV = std::max(topLeft.y, botRight.y);

        QPen minorPen(QColor(38, 38, 43), 1);
        QPen majorPen(QColor(55, 55, 62), 1);

        for (float u = std::floor(minU / grid) * grid; u <= maxU; u += grid)
        {
            float sx = width() * 0.5f + (u - m_pan.x) * m_zoom;
            bool isMajor = std::abs(std::fmod(std::round(u / grid), 4.0f)) < 0.01f;
            p.setPen(isMajor ? majorPen : minorPen);
            p.drawLine(QPointF(sx, 0), QPointF(sx, height()));
        }

        for (float v = std::floor(minV / grid) * grid; v <= maxV; v += grid)
        {
            float sy = height() * 0.5f - (v - m_pan.y) * m_zoom;
            bool isMajor = std::abs(std::fmod(std::round(v / grid), 4.0f)) < 0.01f;
            p.setPen(isMajor ? majorPen : minorPen);
            p.drawLine(QPointF(0, sy), QPointF(width(), sy));
        }

        QPointF originScreen = WorldToScreen(glm::vec3(0.0f));
        p.setPen(QPen(QColor(130, 55, 55), 1));
        p.drawLine(QPointF(0, originScreen.y()), QPointF(width(), originScreen.y()));
        p.setPen(QPen(QColor(55, 110, 150), 1));
        p.drawLine(QPointF(originScreen.x(), 0), QPointF(originScreen.x(), height()));

        const auto& selectedSolids = m_doc->GetSelectedSolids();
        const auto& selectedEnts = m_doc->GetSelectedEntities();

        auto drawSolid2D = [&](const RenderSolid& rs, bool sel)
        {
            QColor col = sel ? QColor(255, 95, 60) : (rs.entityId ? QColor(180, 120, 220) : QColor(0, 170, 210));
            p.setPen(QPen(col, sel ? 2 : 1));
            for (const auto& face : rs.faces)
            {
                if (face.vertices.size() < 3)
                    continue;
                for (size_t i = 0; i < face.vertices.size(); ++i)
                    p.drawLine(WorldToScreen(face.vertices[i]), WorldToScreen(face.vertices[(i + 1) % face.vertices.size()]));
            }
        };

        for (const auto& rs : m_doc->GetRenderSolids())
        {
            if (!m_doc->IsRenderSolidVisible(rs))
                continue;
            bool sel = (m_doc->GetActiveTool() != EditorTool::FaceEdit) &&
                       (selectedSolids.count(rs.id) > 0 || (rs.entityId != 0 && selectedEnts.count(rs.entityId) > 0));
            drawSolid2D(rs, sel);
        }

        for (const auto& previewSolid : m_doc->GetPrimitivePreviewSolids())
        {
            const RenderSolid rs = BuildRenderSolid(previewSolid, 0);
            p.setPen(QPen(QColor(255, 200, 60), 2));
            p.setBrush(Qt::NoBrush);
            for (const auto& face : rs.faces)
            {
                if (face.vertices.size() < 3)
                    continue;
                for (size_t i = 0; i < face.vertices.size(); ++i)
                    p.drawLine(WorldToScreen(face.vertices[i]), WorldToScreen(face.vertices[(i + 1) % face.vertices.size()]));
            }
        }

        for (const auto& cs : m_cloneSolids)
            drawSolid2D(BuildRenderSolid(cs, 0), true);
        for (const auto& ce : m_cloneEntities)
        {
            for (const auto& s : ce.solids)
                drawSolid2D(BuildRenderSolid(s, ce.id), true);
            if (ce.solids.empty())
            {
                QPointF c = WorldToScreen(ce.origin);
                float r = std::max(6.0f, 0.3f * m_zoom);
                p.setPen(QPen(QColor(255, 90, 60), 2));
                p.drawRect(QRectF(c.x() - r, c.y() - r, r * 2.0f, r * 2.0f));
            }
        }

        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!e.solids.empty() || !m_doc->IsEntityVisible(e))
                continue;
            bool sel = selectedEnts.count(e.id) > 0;
            QColor col(80, 220, 110);
            float halfSz = 0.3f;
            if (const auto* def = m_doc->GetEntityDefs().Find(e.className))
            {
                col = def->color;
                halfSz = std::max(0.25f, def->halfSize);
            }

            bool isLight = IsLightEntity(e, m_doc->GetEntityDefs());
            if (isLight)
                col = ParseLightQColor(e);

            QPointF c = WorldToScreen(e.origin);
            if (e.className == "light_spot" || e.className == "light_dynamic_spot" || e.className == "info_player_start" ||
                e.className == "info_monitorcamera" || e.className == "point_viewcamera" || e.className == "light_environment")
            {
                glm::vec3 fwd = ForwardFromAngles(e.angles);
                p.setPen(QPen(sel ? QColor(255, 220, 80) : col, 1));
                p.drawLine(c, WorldToScreen(e.origin + fwd * (sel ? 2.5f : 1.0f)));
            }

            if (isLight)
            {
                int px = std::clamp(static_cast<int>(halfSz * 2.0f * m_zoom), 16, 28);
                QImage bulb = CreateLightIconImage(col, px);
                p.drawImage(QPointF(c.x() - px * 0.5, c.y() - px * 0.5), bulb);
                if (sel)
                {
                    p.setPen(QPen(QColor(255, 95, 60), 2));
                    p.setBrush(Qt::NoBrush);
                    p.drawRect(QRectF(c.x() - px * 0.5 - 2, c.y() - px * 0.5 - 2, px + 4, px + 4));
                }
            }
            else
            {
                bool drewModel = false;
                if (e.className == "env_model" || e.className == "env_model_animated")
                {
                    if (auto it = e.keyvalues.find("model"); it != e.keyvalues.end())
                    {
                        if (const auto* mesh = m_doc->GetModels().GetModel(it->second))
                        {
                            float scale = ParseEntityFloat(e, "scale", 1.0f);
                            glm::mat4 m = glm::translate(glm::mat4(1.0f), e.origin);
                            m = glm::rotate(m, glm::radians(e.angles.y), glm::vec3(0, 1, 0));
                            m = glm::rotate(m, glm::radians(e.angles.x), glm::vec3(1, 0, 0));
                            m = glm::rotate(m, glm::radians(e.angles.z), glm::vec3(0, 0, 1));
                            m = glm::scale(m, glm::vec3(scale));

                            QVector<QPointF> screenVerts(static_cast<int>(mesh->positions.size()));
                            for (size_t vi = 0; vi < mesh->positions.size(); ++vi)
                                screenVerts[static_cast<int>(vi)] = WorldToScreen(glm::vec3(m * glm::vec4(mesh->positions[vi], 1.0f)));

                            QVector<QLineF> wireLines;
                            for (const auto& prim : mesh->primitives)
                            {
                                for (size_t ii = 0; ii + 2 < prim.indices.size(); ii += 3)
                                {
                                    const QPointF& a = screenVerts[static_cast<int>(prim.indices[ii + 0])];
                                    const QPointF& b = screenVerts[static_cast<int>(prim.indices[ii + 1])];
                                    const QPointF& d = screenVerts[static_cast<int>(prim.indices[ii + 2])];
                                    wireLines.append(QLineF(a, b));
                                    wireLines.append(QLineF(b, d));
                                    wireLines.append(QLineF(d, a));
                                }
                            }
                            p.setPen(QPen(sel ? QColor(255, 110, 50) : QColor(120, 185, 255), 1));
                            p.drawLines(wireLines);
                            drewModel = true;
                        }
                    }
                }
                if (!drewModel)
                {
                    float r = std::max(6.0f, halfSz * m_zoom);
                    QColor fill = sel ? QColor(255, 90, 60, 140) : QColor(col.red(), col.green(), col.blue(), 110);
                    p.setPen(QPen(sel ? QColor(255, 110, 60) : col, sel ? 2 : 1));
                    p.setBrush(fill);
                    p.drawRect(QRectF(c.x() - r, c.y() - r, r * 2.0f, r * 2.0f));
                }
            }
        }

        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!m_doc->IsEntityVisible(e) || !selectedEnts.count(e.id))
                continue;

            const EntityDef* def = m_doc->GetEntityDefs().Find(e.className);
            if (!def)
                continue;

            QColor col = IsLightEntity(e, m_doc->GetEntityDefs()) ? ParseLightQColor(e) : def->color;
            for (const auto& kd : def->keys)
            {
                if (kd.type != "radius")
                    continue;

                float rad = 0.0f;
                std::string rawVal = kd.defaultValue;
                if (auto it = e.keyvalues.find(kd.name); it != e.keyvalues.end() && !it->second.empty())
                    rawVal = it->second;
                if (!rawVal.empty())
                {
                    try
                    {
                        rad = std::stof(rawVal);
                    }
                    catch (...)
                    {
                    }
                }
                if (rad <= 0.0f)
                    continue;

                float rPx = rad * m_zoom;
                p.setPen(QPen(col, 1, Qt::DashLine));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(WorldToScreen(e.origin), rPx, rPx);
            }
        }

        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!m_doc->IsEntityVisible(e))
                continue;
            auto drawLink2D = [&](const std::string& key, const QColor& lc)
            {
                auto it = e.keyvalues.find(key);
                if (it == e.keyvalues.end() || it->second.empty())
                    return;
                for (const auto& o : m_doc->GetMap().entities)
                {
                    auto tn = o.keyvalues.find("targetname");
                    if (tn != o.keyvalues.end() && tn->second == it->second)
                    {
                        p.setPen(QPen(lc, 1, Qt::DashLine));
                        p.drawLine(WorldToScreen(e.origin), WorldToScreen(o.origin));
                        break;
                    }
                }
            };
            drawLink2D("LightningEnd", QColor(210, 90, 255));
            drawLink2D("CableEnd", QColor(145, 175, 210));
            drawLink2D("camera", QColor(90, 210, 255));
            drawLink2D("parentname", QColor(100, 220, 120));
        }

        if (m_doc->GetActiveTool() == EditorTool::VertexEdit)
        {
            p.setPen(QPen(QColor(20, 20, 24), 1));
            p.setBrush(QColor(255, 255, 255));
            for (const auto& rs : m_doc->GetRenderSolids())
            {
                if (!selectedSolids.count(rs.id) && !(rs.entityId != 0 && selectedEnts.count(rs.entityId) > 0))
                    continue;
                for (const auto& face : rs.faces)
                {
                    for (const auto& v : face.vertices)
                    {
                        QPointF sp = WorldToScreen(v);
                        p.drawRect(QRectF(sp.x() - 3.5, sp.y() - 3.5, 7.0, 7.0));
                    }
                }
            }
        }
        else if (m_doc->GetActiveTool() == EditorTool::Select)
        {
            glm::vec3 sMin, sMax;
            if (m_doc->GetSelectionBounds(sMin, sMax))
            {
                glm::vec2 p0 = ToPlane(sMin), p1 = ToPlane(sMax);
                float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
                float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
                float uMid = (uMin + uMax) * 0.5f, vMid = (vMin + vMax) * 0.5f;

                QPointF tl = PlaneToScreen({uMin, vMax});
                QPointF br = PlaneToScreen({uMax, vMin});
                p.setPen(QPen(QColor(255, 230, 90), 1, Qt::DashLine));
                p.setBrush(Qt::NoBrush);
                p.drawRect(QRectF(tl, br));

                p.setPen(QColor(200, 200, 210));
                QPointF topMid = PlaneToScreen({uMid, vMax});
                QPointF leftMid = PlaneToScreen({uMin, vMid});
                p.drawText(QRectF(topMid.x() - 40, topMid.y() - 18, 80, 16), Qt::AlignCenter, QString::number(uMax - uMin, 'f', 2) + "m");
                p.drawText(QRectF(leftMid.x() - 60, leftMid.y() - 8, 56, 16), Qt::AlignRight | Qt::AlignVCenter,
                           QString::number(vMax - vMin, 'f', 2) + "m");

                HandleMode2D hm = m_doc->GetHandleMode2D();
                if (hm == HandleMode2D::Resize)
                {
                    QPointF pts[8] = {
                        PlaneToScreen({uMin, vMax}), PlaneToScreen({uMid, vMax}), PlaneToScreen({uMax, vMax}), PlaneToScreen({uMax, vMid}),
                        PlaneToScreen({uMax, vMin}), PlaneToScreen({uMid, vMin}), PlaneToScreen({uMin, vMin}), PlaneToScreen({uMin, vMid}),
                    };
                    p.setPen(QPen(QColor(20, 20, 24), 1));
                    p.setBrush(QColor(255, 255, 255));
                    for (const auto& pt : pts)
                        p.drawRect(QRectF(pt.x() - 3.5, pt.y() - 3.5, 7.0, 7.0));
                }
                else if (hm == HandleMode2D::Rotate)
                {
                    QPointF pts[4] = {
                        PlaneToScreen({uMin, vMax}) + QPointF(-6, -6),
                        PlaneToScreen({uMax, vMax}) + QPointF(6, -6),
                        PlaneToScreen({uMax, vMin}) + QPointF(6, 6),
                        PlaneToScreen({uMin, vMin}) + QPointF(-6, 6),
                    };
                    p.setPen(QPen(QColor(255, 255, 255), 1.8));
                    p.setBrush(Qt::NoBrush);
                    for (const auto& pt : pts)
                        p.drawEllipse(pt, 5.0, 5.0);
                    p.drawText(8, 36, "Rotate");
                }
                else
                {
                    QPointF pts[4] = {
                        PlaneToScreen({uMid, vMax}),
                        PlaneToScreen({uMax, vMid}),
                        PlaneToScreen({uMid, vMin}),
                        PlaneToScreen({uMin, vMid}),
                    };
                    p.setPen(QPen(QColor(255, 255, 255), 1.6));
                    p.setBrush(Qt::NoBrush);
                    for (const auto& pt : pts)
                    {
                        QPolygonF d;
                        d << pt + QPointF(0, -5) << pt + QPointF(5, 0) << pt + QPointF(0, 5) << pt + QPointF(-5, 0);
                        p.drawPolygon(d);
                    }
                    p.drawText(8, 36, "Shear");
                }
            }
        }

        if (m_doc->GetActiveTool() == EditorTool::Clip && m_doc->HasClipLine())
        {
            QPointF a = WorldToScreen(m_doc->GetClipPoint0());
            QPointF b = WorldToScreen(m_doc->GetClipPoint1());
            p.setPen(QPen(QColor(255, 80, 70), 2, Qt::DashLine));
            p.drawLine(a, b);
            p.setPen(QPen(QColor(20, 20, 24), 1));
            p.setBrush(QColor(255, 255, 255));
            p.drawEllipse(a, 4.5, 4.5);
            p.drawEllipse(b, 4.5, 4.5);
        }

        if (m_doc->HasPolygonPoints())
        {
            const auto& pts = m_doc->GetPolygonPoints();
            p.setPen(QPen(QColor(110, 235, 165), 2));
            for (size_t i = 0; i + 1 < pts.size(); ++i)
                p.drawLine(WorldToScreen(pts[i]), WorldToScreen(pts[i + 1]));
            if (pts.size() >= 3)
            {
                p.setPen(QPen(QColor(255, 215, 70), 1, Qt::DashLine));
                p.drawLine(WorldToScreen(pts.back()), WorldToScreen(pts.front()));
            }
            p.setPen(QPen(QColor(20, 20, 24), 1));
            p.setBrush(QColor(255, 255, 255));
            for (const auto& pt : pts)
                p.drawEllipse(WorldToScreen(pt), 4.0, 4.0);
        }

        for (const auto& c : m_doc->GetCordons())
        {
            const bool sel = c.id == m_doc->GetSelectedCordonId();
            if (sel)
                continue;
            const QColor col = sel ? QColor(255, 170, 50) : (c.active ? QColor(220, 130, 40) : QColor(110, 90, 70));
            p.setPen(QPen(col, sel ? 2 : 1, c.active ? Qt::SolidLine : Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(WorldToScreen(c.mins), WorldToScreen(c.maxs)).normalized());
        }

        if (m_doc->HasPendingBox())
        {
            glm::vec3 pMin = m_doc->GetPendingBoxMin(), pMax = m_doc->GetPendingBoxMax();
            BrushPrimitive prim = m_doc->GetActivePrimitive();
            int sides = m_doc->GetPrimitiveSides();

            if (prim == BrushPrimitive::Arch || prim == BrushPrimitive::Torus)
            {
                p.setPen(QPen(QColor(255, 200, 60), 2, Qt::DashLine));
                p.setBrush(QColor(255, 200, 60, 30));
                p.drawRect(QRectF(WorldToScreen(pMin), WorldToScreen(pMax)).normalized());
            }
            else
            {
                MapFormat::MapSolid previewSolid;
                switch (prim)
                {
                case BrushPrimitive::Block:
                    previewSolid = MakeBoxSolid(0, pMin, pMax, "");
                    break;
                case BrushPrimitive::Cylinder:
                    previewSolid = MakeCylinderSolid(0, pMin, pMax, sides, "");
                    break;
                case BrushPrimitive::Wedge:
                    previewSolid = MakeWedgeSolid(0, pMin, pMax, "");
                    break;
                case BrushPrimitive::Spike:
                    previewSolid = MakeSpikeSolid(0, pMin, pMax, sides, "");
                    break;
                case BrushPrimitive::Sphere:
                    previewSolid = MakeSphereSolid(0, pMin, pMax, sides, "");
                    break;
                default:
                    break;
                }

                p.setPen(QPen(QColor(255, 200, 60), 2, Qt::DashLine));
                p.setBrush(QColor(255, 200, 60, 30));
                for (const auto& face : previewSolid.faces)
                {
                    const auto& verts = face.vertices;
                    if (verts.size() < 2)
                        continue;
                    QPolygonF poly;
                    for (const auto& v : verts)
                        poly << WorldToScreen(v);
                    p.drawPolygon(poly);
                }
            }

            glm::vec2 pp0 = ToPlane(pMin), pp1 = ToPlane(pMax);
            float puMin = std::min(pp0.x, pp1.x), puMax = std::max(pp0.x, pp1.x);
            float pvMin = std::min(pp0.y, pp1.y), pvMax = std::max(pp0.y, pp1.y);
            float puMid = (puMin + puMax) * 0.5f, pvMid = (pvMin + pvMax) * 0.5f;
            p.setPen(QColor(255, 220, 120));
            QPointF topMid = PlaneToScreen({puMid, pvMax});
            QPointF leftMid = PlaneToScreen({puMin, pvMid});
            p.drawText(QRectF(topMid.x() - 40, topMid.y() - 18, 80, 16), Qt::AlignCenter, QString::number(puMax - puMin, 'f', 2) + "m");
            p.drawText(QRectF(leftMid.x() - 60, leftMid.y() - 8, 56, 16), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(pvMax - pvMin, 'f', 2) + "m");

            if (m_doc->GetActiveTool() == EditorTool::Block && m_drag != DragMode::DrawBlock)
            {
                QPointF pts[8] = {
                    PlaneToScreen({puMin, pvMax}), PlaneToScreen({puMid, pvMax}), PlaneToScreen({puMax, pvMax}),
                    PlaneToScreen({puMax, pvMid}), PlaneToScreen({puMax, pvMin}), PlaneToScreen({puMid, pvMin}),
                    PlaneToScreen({puMin, pvMin}), PlaneToScreen({puMin, pvMid}),
                };
                p.setPen(QPen(QColor(20, 20, 24), 1));
                p.setBrush(QColor(255, 255, 255));
                for (const auto& pt : pts)
                    p.drawRect(QRectF(pt.x() - 3.5, pt.y() - 3.5, 7.0, 7.0));
            }
        }

        if (m_doc->GetActiveTool() == EditorTool::Select && m_hasSelectDrag)
        {
            const glm::vec2 p0 = ToPlane(m_doc->GetSelectionDragMin());
            const glm::vec2 p1 = ToPlane(m_doc->GetSelectionDragMax());
            const float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
            const float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
            const float uMid = (uMin + uMax) * 0.5f, vMid = (vMin + vMax) * 0.5f;

            p.setPen(QPen(QColor(110, 190, 255), 1, Qt::DashLine));
            p.setBrush(QColor(110, 190, 255, 25));
            p.drawRect(QRectF(PlaneToScreen({uMin, vMax}), PlaneToScreen({uMax, vMin})).normalized());

            p.setPen(QColor(255, 220, 120));
            const QPointF topMid = PlaneToScreen({uMid, vMax});
            const QPointF leftMid = PlaneToScreen({uMin, vMid});
            p.drawText(QRectF(topMid.x() - 40, topMid.y() - 18, 80, 16), Qt::AlignCenter, QString::number(uMax - uMin, 'f', 2) + "m");
            p.drawText(QRectF(leftMid.x() - 60, leftMid.y() - 8, 56, 16), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(vMax - vMin, 'f', 2) + "m");

            if (m_drag != DragMode::SelectDrag)
            {
                QPointF pts[8] = {
                    PlaneToScreen({uMin, vMax}), PlaneToScreen({uMid, vMax}), PlaneToScreen({uMax, vMax}), PlaneToScreen({uMax, vMid}),
                    PlaneToScreen({uMax, vMin}), PlaneToScreen({uMid, vMin}), PlaneToScreen({uMin, vMin}), PlaneToScreen({uMin, vMid}),
                };
                p.setPen(QPen(QColor(20, 20, 24), 1));
                p.setBrush(QColor(255, 255, 255));
                for (const QPointF& pt : pts)
                    p.drawRect(QRectF(pt.x() - 3.5, pt.y() - 3.5, 7.0, 7.0));
            }
        }

        p.setPen(QColor(210, 210, 215));
        p.drawText(8, 18, AxisTitle());
    }
} // namespace Editor
