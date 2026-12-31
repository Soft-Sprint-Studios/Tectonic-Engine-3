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
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{

    Viewport2D::Viewport2D(Document* doc, OrthoAxis axis, QWidget* parent) : QWidget(parent), m_doc(doc), m_axis(axis)
    {
        setMouseTracking(true);
        setFocusPolicy(Qt::ClickFocus);
        connect(m_doc, &Document::DocumentChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::SelectionChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::SelectionDragChanged, this,
                [this]()
                {
                    if (!m_doc->HasSelectionDrag())
                        m_hasSelectDrag = false;
                    update();
                });
        connect(m_doc, &Document::GridChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::PendingBoxChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::PrimitivePreviewChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::ClipLineChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::PolygonChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::ToolChanged, this, QOverload<>::of(&Viewport2D::update));
        connect(m_doc, &Document::HandleMode2DChanged, this, QOverload<>::of(&Viewport2D::update));
    }

    QString Viewport2D::AxisTitle() const
    {
        switch (m_axis)
        {
        case OrthoAxis::TopXZ:
            return "Top";
        case OrthoAxis::FrontXY:
            return "Front";
        case OrthoAxis::SideZY:
            return "Side";
        }
        return "";
    }

    int Viewport2D::NormalAxisIndex() const
    {
        switch (m_axis)
        {
        case OrthoAxis::TopXZ:
            return 1;
        case OrthoAxis::FrontXY:
            return 2;
        case OrthoAxis::SideZY:
            return 0;
        }
        return 1;
    }

    glm::vec2 Viewport2D::ToPlane(const glm::vec3& p) const
    {
        switch (m_axis)
        {
        case OrthoAxis::TopXZ:
            return glm::vec2(p.x, -p.z);
        case OrthoAxis::FrontXY:
            return glm::vec2(p.x, p.y);
        case OrthoAxis::SideZY:
            return glm::vec2(-p.z, p.y);
        }
        return glm::vec2(0.0f);
    }

    QPointF Viewport2D::PlaneToScreen(const glm::vec2& uv) const
    {
        return QPointF(width() * 0.5f + (uv.x - m_pan.x) * m_zoom, height() * 0.5f - (uv.y - m_pan.y) * m_zoom);
    }

    QPointF Viewport2D::WorldToScreen(const glm::vec3& p) const
    {
        return PlaneToScreen(ToPlane(p));
    }

    glm::vec2 Viewport2D::ScreenToPlane(const QPointF& s) const
    {
        return glm::vec2(m_pan.x + (static_cast<float>(s.x()) - width() * 0.5f) / m_zoom,
                         m_pan.y - (static_cast<float>(s.y()) - height() * 0.5f) / m_zoom);
    }

    glm::vec3 Viewport2D::PlaneToWorld(const glm::vec2& uv, float thirdCoord) const
    {
        switch (m_axis)
        {
        case OrthoAxis::TopXZ:
            return glm::vec3(uv.x, thirdCoord, -uv.y);
        case OrthoAxis::FrontXY:
            return glm::vec3(uv.x, uv.y, thirdCoord);
        case OrthoAxis::SideZY:
            return glm::vec3(thirdCoord, uv.y, -uv.x);
        }
        return glm::vec3(0.0f);
    }

    glm::vec3 Viewport2D::PlaneNormalToWorld(const glm::vec2& dir2D) const
    {
        glm::vec3 n = PlaneToWorld(glm::vec2(-dir2D.y, dir2D.x), 0.0f);
        float len = glm::length(n);
        return (len > 1e-6f) ? (n / len) : glm::vec3(1.0f, 0.0f, 0.0f);
    }

    int Viewport2D::HitResizeHandle(const QPointF& mouse, const glm::vec3& bMin, const glm::vec3& bMax) const
    {
        glm::vec2 p0 = ToPlane(bMin), p1 = ToPlane(bMax);
        float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
        float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
        float uMid = (uMin + uMax) * 0.5f, vMid = (vMin + vMax) * 0.5f;

        QPointF pts[8] = {
            PlaneToScreen({uMin, vMax}), PlaneToScreen({uMid, vMax}), PlaneToScreen({uMax, vMax}), PlaneToScreen({uMax, vMid}),
            PlaneToScreen({uMax, vMin}), PlaneToScreen({uMid, vMin}), PlaneToScreen({uMin, vMin}), PlaneToScreen({uMin, vMid}),
        };
        for (int i = 0; i < 8; ++i)
            if (std::abs(mouse.x() - pts[i].x()) <= 7.0 && std::abs(mouse.y() - pts[i].y()) <= 7.0)
                return i;
        return -1;
    }

    int Viewport2D::HitRotateHandle(const QPointF& mouse, const glm::vec3& bMin, const glm::vec3& bMax) const
    {
        glm::vec2 p0 = ToPlane(bMin), p1 = ToPlane(bMax);
        float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
        float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);

        QPointF pts[4] = {
            PlaneToScreen({uMin, vMax}) + QPointF(-6, -6),
            PlaneToScreen({uMax, vMax}) + QPointF(6, -6),
            PlaneToScreen({uMax, vMin}) + QPointF(6, 6),
            PlaneToScreen({uMin, vMin}) + QPointF(-6, 6),
        };
        for (int i = 0; i < 4; ++i)
            if (std::abs(mouse.x() - pts[i].x()) <= 8.0 && std::abs(mouse.y() - pts[i].y()) <= 8.0)
                return i;
        return -1;
    }

    int Viewport2D::HitShearHandle(const QPointF& mouse, const glm::vec3& bMin, const glm::vec3& bMax) const
    {
        glm::vec2 p0 = ToPlane(bMin), p1 = ToPlane(bMax);
        float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
        float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
        float uMid = (uMin + uMax) * 0.5f, vMid = (vMin + vMax) * 0.5f;

        QPointF pts[4] = {
            PlaneToScreen({uMid, vMax}), // Top
            PlaneToScreen({uMax, vMid}), // Right
            PlaneToScreen({uMid, vMin}), // Bottom
            PlaneToScreen({uMin, vMid}), // Left
        };
        for (int i = 0; i < 4; ++i)
            if (std::abs(mouse.x() - pts[i].x()) <= 8.0 && std::abs(mouse.y() - pts[i].y()) <= 8.0)
                return i;
        return -1;
    }

    bool Viewport2D::PickObjectAt(const glm::vec2& planePt, uint32_t& outSolidId, uint32_t& outEntityId) const
    {
        outSolidId = 0;
        outEntityId = 0;

        float entTol = 12.0f / m_zoom;
        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!e.solids.empty() || !m_doc->IsEntityVisible(e))
                continue;
            glm::vec3 eMin, eMax;
            m_doc->GetEntityWorldBounds(e, eMin, eMax);
            glm::vec2 a = ToPlane(eMin), b = ToPlane(eMax);
            float uMin = std::min(a.x, b.x) - entTol * 0.5f, uMax = std::max(a.x, b.x) + entTol * 0.5f;
            float vMin = std::min(a.y, b.y) - entTol * 0.5f, vMax = std::max(a.y, b.y) + entTol * 0.5f;
            if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax)
            {
                outEntityId = e.id;
                return true;
            }
        }

        float bestArea = 1e20f;
        for (const auto& rs : m_doc->GetRenderSolids())
        {
            if (!m_doc->IsRenderSolidVisible(rs))
                continue;
            glm::vec2 a = ToPlane(rs.mins), b = ToPlane(rs.maxs);
            float uMin = std::min(a.x, b.x), uMax = std::max(a.x, b.x);
            float vMin = std::min(a.y, b.y), vMax = std::max(a.y, b.y);
            if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax)
            {
                float area = (uMax - uMin) * (vMax - vMin);
                if (area < bestArea)
                {
                    bestArea = area;
                    if (rs.entityId != 0)
                    {
                        outEntityId = rs.entityId;
                        outSolidId = 0;
                    }
                    else
                    {
                        outSolidId = rs.id;
                        outEntityId = 0;
                    }
                }
            }
        }
        return outSolidId != 0 || outEntityId != 0;
    }

    bool Viewport2D::PickBrushAt(const glm::vec2& planePt, uint32_t& outSolidId) const
    {
        outSolidId = 0;
        float bestArea = 1e20f;
        for (const auto& rs : m_doc->GetRenderSolids())
        {
            if (!m_doc->IsRenderSolidVisible(rs))
                continue;
            glm::vec2 a = ToPlane(rs.mins), b = ToPlane(rs.maxs);
            float uMin = std::min(a.x, b.x), uMax = std::max(a.x, b.x);
            float vMin = std::min(a.y, b.y), vMax = std::max(a.y, b.y);
            if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax)
            {
                const float area = (uMax - uMin) * (vMax - vMin);
                if (area < bestArea)
                {
                    bestArea = area;
                    outSolidId = rs.id;
                }
            }
        }
        return outSolidId != 0;
    }

    void Viewport2D::SnapshotSelection()
    {
        m_beforeSolids.clear();
        m_beforeEntities.clear();
        for (const auto& s : m_doc->GetMap().worldSolids)
            if (m_doc->GetSelectedSolids().count(s.id))
                m_beforeSolids.push_back(s);
        for (const auto& e : m_doc->GetMap().entities)
            if (m_doc->GetSelectedEntities().count(e.id))
                m_beforeEntities.push_back(e);
    }

    void Viewport2D::UpdateDrag(const QPointF& pos, const glm::vec2& planePt, float grid, bool altModifier)
    {
        if (m_rmbDown && m_drag == DragMode::None && QPointF(pos - m_rmbPressPos).manhattanLength() > 4.0)
        {
            m_drag = DragMode::Pan;
            setCursor(Qt::ClosedHandCursor);
        }

        if (m_pendingClickCycle && QPointF(pos - m_lmbPressPos).manhattanLength() > 4.0)
            m_pendingClickCycle = false;

        if (m_drag == DragMode::SelectDrag)
        {
            const glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            m_selectEnd2D = snapped;
            const glm::vec3 a = PlaneToWorld(m_selectStart2D, -1000000.0f);
            const glm::vec3 b = PlaneToWorld(snapped, 1000000.0f);
            m_doc->UpdateSelectionDrag(glm::min(a, b), glm::max(a, b));
            update();
        }
        else if (m_drag == DragMode::Pan)
        {
            QPointF delta = pos - m_lastMouse;
            m_pan.x -= static_cast<float>(delta.x()) / m_zoom;
            m_pan.y += static_cast<float>(delta.y()) / m_zoom;
            update();
        }
        else if (m_drag == DragMode::DrawBlock)
        {
            glm::vec2 cur(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            m_doc->SetPendingBox(PlaneToWorld(m_dragStartPlane, 0.0f), PlaneToWorld(cur, 2.0f));
        }
        else if (m_drag == DragMode::MovePendingBox || m_drag == DragMode::MoveCordon || m_drag == DragMode::MoveSelectionDrag)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec2 startSnapped(SnapValue(m_dragStartPlane.x, grid), SnapValue(m_dragStartPlane.y, grid));
            glm::vec2 delta = snapped - startSnapped;
            glm::vec3 newMin = m_pendingDragStartMin, newMax = m_pendingDragStartMax;
            switch (m_axis)
            {
            case OrthoAxis::TopXZ:
                newMin.x += delta.x;
                newMax.x += delta.x;
                newMin.z -= delta.y;
                newMax.z -= delta.y;
                break;
            case OrthoAxis::FrontXY:
                newMin.x += delta.x;
                newMax.x += delta.x;
                newMin.y += delta.y;
                newMax.y += delta.y;
                break;
            case OrthoAxis::SideZY:
                newMin.z -= delta.x;
                newMax.z -= delta.x;
                newMin.y += delta.y;
                newMax.y += delta.y;
                break;
            }
            if (m_drag == DragMode::MoveCordon)
                m_doc->SetCordonBounds(m_cordonDragId, newMin, newMax);
            else if (m_drag == DragMode::MoveSelectionDrag)
                m_doc->UpdateSelectionDrag(newMin, newMax);
            else
                m_doc->SetPendingBox(newMin, newMax);
        }
        else if (m_drag == DragMode::ResizePendingBox || m_drag == DragMode::ResizeCordon || m_drag == DragMode::ResizeSelectionDrag)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec2 p0 = ToPlane(m_pendingDragStartMin), p1 = ToPlane(m_pendingDragStartMax);
            float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
            float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);

            if (m_activeHandle == 0 || m_activeHandle == 6 || m_activeHandle == 7)
                uMin = std::min(snapped.x, uMax - grid);
            if (m_activeHandle == 2 || m_activeHandle == 3 || m_activeHandle == 4)
                uMax = std::max(snapped.x, uMin + grid);
            if (m_activeHandle == 0 || m_activeHandle == 1 || m_activeHandle == 2)
                vMax = std::max(snapped.y, vMin + grid);
            if (m_activeHandle == 4 || m_activeHandle == 5 || m_activeHandle == 6)
                vMin = std::min(snapped.y, vMax - grid);

            glm::vec3 newMin = m_pendingDragStartMin, newMax = m_pendingDragStartMax;
            switch (m_axis)
            {
            case OrthoAxis::TopXZ:
                newMin.x = uMin;
                newMax.x = uMax;
                newMin.z = -vMax;
                newMax.z = -vMin;
                break;
            case OrthoAxis::FrontXY:
                newMin.x = uMin;
                newMax.x = uMax;
                newMin.y = vMin;
                newMax.y = vMax;
                break;
            case OrthoAxis::SideZY:
                newMin.z = -uMax;
                newMax.z = -uMin;
                newMin.y = vMin;
                newMax.y = vMax;
                break;
            }
            if (m_drag == DragMode::ResizeCordon)
                m_doc->SetCordonBounds(m_cordonDragId, newMin, newMax);
            else if (m_drag == DragMode::ResizeSelectionDrag)
                m_doc->UpdateSelectionDrag(newMin, newMax);
            else
                m_doc->SetPendingBox(newMin, newMax);
        }
        else if (m_drag == DragMode::DrawClip)
        {
            glm::vec2 cur(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            if (m_clipHandleIdx == 0)
                m_clipStart2D = cur;
            else
                m_clipEnd2D = cur;
            glm::vec2 d2 = m_clipEnd2D - m_clipStart2D;
            if (glm::length(d2) > 1e-4f)
                m_doc->SetClipLine(PlaneToWorld(m_clipStart2D, 0.0f), PlaneToWorld(m_clipEnd2D, 0.0f), PlaneNormalToWorld(d2));
        }
        else if (m_drag == DragMode::DragVertex)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec3 delta = PlaneToWorld(snapped - m_dragStartPlane, 0.0f);
            m_vtxDragPos = m_vtxOrigPos + delta;
            for (const auto& orig : m_beforeSolids)
            {
                if (orig.id == m_vtxSolidId)
                {
                    if (auto* dst = m_doc->FindSolidMutable(orig.id))
                    {
                        *dst = orig;
                        for (auto& f : dst->faces)
                        {
                            for (auto& v : f.vertices)
                                if (glm::length(v - m_vtxOrigPos) < 1e-3f)
                                    v += delta;
                        }
                        RecomputeSolidPlanes(*dst);
                    }
                }
            }
            m_doc->NotifyGeometryUpdated();
        }
        else if (m_drag == DragMode::CloneDrag)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec3 delta = PlaneToWorld(snapped - m_dragStartPlane, 0.0f);
            m_cloneSolids = m_beforeSolids;
            for (auto& s : m_cloneSolids)
                TranslateSolid(s, delta);
            m_cloneEntities = m_beforeEntities;
            for (auto& e : m_cloneEntities)
            {
                e.origin += delta;
                for (auto& s : e.solids)
                    TranslateSolid(s, delta);
            }
            update();
        }
        else if (m_drag == DragMode::MoveSelection && !m_pendingClickCycle)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec3 delta = PlaneToWorld(snapped - m_dragStartPlane, 0.0f);
            if (glm::length(delta) > 1e-6f)
                m_dragMoved = true;
            auto& map = m_doc->GetMapMutable();
            for (const auto& orig : m_beforeSolids)
            {
                for (auto& dst : map.worldSolids)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        TranslateSolid(dst, delta);
                        break;
                    }
                }
            }
            for (const auto& orig : m_beforeEntities)
            {
                for (auto& dst : map.entities)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        dst.origin += delta;
                        for (auto& s : dst.solids)
                            TranslateSolid(s, delta);
                        break;
                    }
                }
            }
            m_doc->NotifyGeometryUpdated();
        }
        else if (m_drag == DragMode::RotateSelection)
        {
            glm::vec3 center = (m_dragStartMin + m_dragStartMax) * 0.5f;
            glm::vec2 c2 = ToPlane(center);
            float ang = std::atan2(planePt.y - c2.y, planePt.x - c2.x) - m_rotStartAngle;
            if (!(altModifier))
            {
                float step = glm::radians(15.0f);
                ang = std::round(ang / step) * step;
            }
            int axis = NormalAxisIndex();
            glm::vec3 ax(0.0f);
            ax[axis] = 1.0f;
            glm::mat4 rot = glm::rotate(glm::mat4(1.0f), ang, ax);

            auto& map = m_doc->GetMapMutable();
            for (const auto& orig : m_beforeSolids)
            {
                for (auto& dst : map.worldSolids)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        RotateSolid(dst, center, axis, ang);
                        break;
                    }
                }
            }
            for (const auto& orig : m_beforeEntities)
            {
                for (auto& dst : map.entities)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        dst.origin = center + glm::vec3(rot * glm::vec4(orig.origin - center, 0.0f));
                        if (axis == 1)
                            dst.angles.y -= glm::degrees(ang);
                        else if (axis == 2)
                            dst.angles.x += glm::degrees(ang);
                        else
                            dst.angles.z += glm::degrees(ang);
                        for (auto& s : dst.solids)
                            RotateSolid(s, center, axis, ang);
                        break;
                    }
                }
            }
            m_doc->NotifyGeometryUpdated();
        }
        else if (m_drag == DragMode::ShearSelection)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec2 d2 = snapped - m_dragStartPlane;
            glm::vec2 p0 = ToPlane(m_dragStartMin), p1 = ToPlane(m_dragStartMax);
            float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
            float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
            float uSpan = std::max(0.01f, uMax - uMin);
            float vSpan = std::max(0.01f, vMax - vMin);

            auto shearSolid = [&](MapFormat::MapSolid& s)
            {
                for (auto& f : s.faces)
                {
                    for (auto& v : f.vertices)
                    {
                        glm::vec2 pv = ToPlane(v);
                        glm::vec2 offset(0.0f);
                        if (m_activeHandle == 0)
                            offset.x = d2.x * ((pv.y - vMin) / vSpan);
                        else if (m_activeHandle == 2)
                            offset.x = d2.x * ((vMax - pv.y) / vSpan);
                        else if (m_activeHandle == 1)
                            offset.y = d2.y * ((pv.x - uMin) / uSpan);
                        else if (m_activeHandle == 3)
                            offset.y = d2.y * ((uMax - pv.x) / uSpan);
                        v += PlaneToWorld(offset, 0.0f);
                    }
                }
                RecomputeSolidPlanes(s);
            };

            auto& map = m_doc->GetMapMutable();
            for (const auto& orig : m_beforeSolids)
            {
                for (auto& dst : map.worldSolids)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        shearSolid(dst);
                        break;
                    }
                }
            }
            for (const auto& orig : m_beforeEntities)
            {
                for (auto& dst : map.entities)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        for (auto& s : dst.solids)
                            shearSolid(s);
                        break;
                    }
                }
            }
            m_doc->NotifyGeometryUpdated();
        }
        else if (m_drag == DragMode::ResizeSelection)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec2 p0 = ToPlane(m_dragStartMin), p1 = ToPlane(m_dragStartMax);
            float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
            float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);

            if (m_activeHandle == 0 || m_activeHandle == 6 || m_activeHandle == 7)
                uMin = std::min(snapped.x, uMax - grid);
            if (m_activeHandle == 2 || m_activeHandle == 3 || m_activeHandle == 4)
                uMax = std::max(snapped.x, uMin + grid);
            if (m_activeHandle == 0 || m_activeHandle == 1 || m_activeHandle == 2)
                vMax = std::max(snapped.y, vMin + grid);
            if (m_activeHandle == 4 || m_activeHandle == 5 || m_activeHandle == 6)
                vMin = std::min(snapped.y, vMax - grid);

            glm::vec3 newMin = m_dragStartMin, newMax = m_dragStartMax;
            switch (m_axis)
            {
            case OrthoAxis::TopXZ:
                newMin.x = uMin;
                newMax.x = uMax;
                newMin.z = -vMax;
                newMax.z = -vMin;
                break;
            case OrthoAxis::FrontXY:
                newMin.x = uMin;
                newMax.x = uMax;
                newMin.y = vMin;
                newMax.y = vMax;
                break;
            case OrthoAxis::SideZY:
                newMin.z = -uMax;
                newMax.z = -uMin;
                newMin.y = vMin;
                newMax.y = vMax;
                break;
            }

            auto& map = m_doc->GetMapMutable();
            for (const auto& orig : m_beforeSolids)
            {
                for (auto& dst : map.worldSolids)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        ResizeSolid(dst, m_dragStartMin, m_dragStartMax, newMin, newMax);
                        break;
                    }
                }
            }
            for (const auto& orig : m_beforeEntities)
            {
                for (auto& dst : map.entities)
                {
                    if (dst.id == orig.id)
                    {
                        dst = orig;
                        for (auto& s : dst.solids)
                            ResizeSolid(s, m_dragStartMin, m_dragStartMax, newMin, newMax);
                        break;
                    }
                }
            }
            m_doc->NotifyGeometryUpdated();
        }

        m_lastMouse = pos;
        emit CursorWorldMoved(PlaneToWorld(planePt, 0.0f));
    }

} // namespace Editor
