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
#include "commands.h"
#include "document.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{
    void Viewport2D::mousePressEvent(QMouseEvent* event)
    {
        m_lastMouse = event->position();
        m_pendingClickCycle = false;

        if (m_doc->IsCarving())
        {
            if (event->button() == Qt::RightButton)
            {
                m_doc->CancelCarve();
                return;
            }
            if (event->button() == Qt::LeftButton)
            {
                uint32_t hitSolid = 0;
                if (PickBrushAt(ScreenToPlane(event->position()), hitSolid))
                    m_doc->CarveClickedSolid(hitSolid);
                return;
            }
        }

        if (event->button() == Qt::MiddleButton)
        {
            m_drag = DragMode::Pan;
            setCursor(Qt::ClosedHandCursor);
            return;
        }
        if (event->button() == Qt::RightButton)
        {
            m_rmbDown = true;
            m_rmbPressPos = event->position();
            return;
        }
        if (event->button() != Qt::LeftButton)
            return;

        m_lmbPressPos = event->position();
        glm::vec2 planePt = ScreenToPlane(event->position());
        float grid = m_doc->GetGridSize();

        if (m_doc->GetActiveTool() == EditorTool::Entity)
        {
            m_doc->PlaceEntityAt(PlaneToWorld(planePt, 1.0f));
            return;
        }
        if (m_doc->GetActiveTool() == EditorTool::Decal)
        {
            m_doc->PlaceDecalAt(PlaneToWorld(planePt, 0.0f));
            return;
        }
        if (m_doc->GetActiveTool() == EditorTool::Sprinkle)
        {
            MapFormat::MapEntity ent = m_doc->MakeSprinkleEntity(PlaneToWorld(planePt, 0.0f));
            ent.id = m_doc->AllocateNextId();
            m_doc->GetUndoStack()->push(new AddObjectsCommand(m_doc, "Sprinkle", {}, {ent}));
            return;
        }

        if (m_doc->GetActiveTool() == EditorTool::Polygon)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            glm::vec3 n(0.0f);
            n[NormalAxisIndex()] = 1.0f;
            m_doc->AddPolygonPoint(PlaneToWorld(snapped, 0.0f), n);
            return;
        }

        if (m_doc->GetActiveTool() == EditorTool::Block)
        {
            if (m_doc->HasPendingBox() && m_drag == DragMode::None)
            {
                glm::vec3 pMin = m_doc->GetPendingBoxMin(), pMax = m_doc->GetPendingBoxMax();
                int h = HitResizeHandle(event->position(), pMin, pMax);
                if (h >= 0)
                {
                    m_drag = DragMode::ResizePendingBox;
                    m_activeHandle = h;
                    m_pendingDragStartMin = pMin;
                    m_pendingDragStartMax = pMax;
                    m_dragStartPlane = planePt;
                    return;
                }
                glm::vec2 p0 = ToPlane(pMin), p1 = ToPlane(pMax);
                float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
                float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
                if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax)
                {
                    m_drag = DragMode::MovePendingBox;
                    m_pendingDragStartMin = pMin;
                    m_pendingDragStartMax = pMax;
                    m_dragStartPlane = planePt;
                    return;
                }
            }
            m_drag = DragMode::DrawBlock;
            m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            m_doc->SetPendingBox(PlaneToWorld(m_dragStartPlane, 0.0f), PlaneToWorld(m_dragStartPlane, 2.0f));
            return;
        }

        if (m_doc->GetActiveTool() == EditorTool::Clip)
        {
            glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
            if (m_doc->HasClipLine())
            {
                if (QPointF(event->position() - WorldToScreen(m_doc->GetClipPoint0())).manhattanLength() <= 8.0)
                {
                    m_clipHandleIdx = 0;
                    m_clipStart2D = ToPlane(m_doc->GetClipPoint0());
                    m_clipEnd2D = ToPlane(m_doc->GetClipPoint1());
                    m_drag = DragMode::DrawClip;
                    return;
                }
                if (QPointF(event->position() - WorldToScreen(m_doc->GetClipPoint1())).manhattanLength() <= 8.0)
                {
                    m_clipHandleIdx = 1;
                    m_clipStart2D = ToPlane(m_doc->GetClipPoint0());
                    m_clipEnd2D = ToPlane(m_doc->GetClipPoint1());
                    m_drag = DragMode::DrawClip;
                    return;
                }
            }
            m_clipHandleIdx = 1;
            m_clipStart2D = snapped;
            m_clipEnd2D = snapped;
            m_drag = DragMode::DrawClip;
            return;
        }

        if (m_doc->GetActiveTool() == EditorTool::VertexEdit)
        {
            std::vector<const MapFormat::MapSolid*> candidates;
            for (const auto& s : m_doc->GetMap().worldSolids)
                if (m_doc->GetSelectedSolids().count(s.id))
                    candidates.push_back(&s);
            for (const auto& e : m_doc->GetMap().entities)
            {
                if (!m_doc->GetSelectedEntities().count(e.id))
                    continue;
                for (const auto& s : e.solids)
                    candidates.push_back(&s);
            }
            for (const auto* s : candidates)
            {
                for (const auto& f : s->faces)
                {
                    for (const auto& v : f.vertices)
                    {
                        QPointF sp = WorldToScreen(v);
                        if (std::abs(event->position().x() - sp.x()) <= 6.0 && std::abs(event->position().y() - sp.y()) <= 6.0)
                        {
                            m_drag = DragMode::DragVertex;
                            m_vtxSolidId = s->id;
                            m_vtxOrigPos = v;
                            m_vtxDragPos = v;
                            m_dragStartPlane = ToPlane(v);
                            m_beforeSolids.clear();
                            if (const auto* sel = m_doc->FindSolid(s->id))
                                m_beforeSolids.push_back(*sel);
                            m_beforeEntities.clear();
                            uint32_t ownerEnt = m_doc->FindSolidEntityId(s->id);
                            if (ownerEnt != 0)
                            {
                                for (const auto& e : m_doc->GetMap().entities)
                                {
                                    if (e.id == ownerEnt)
                                    {
                                        m_beforeEntities.push_back(e);
                                        break;
                                    }
                                }
                            }
                            return;
                        }
                    }
                }
            }
            uint32_t hitSolid = 0, hitEnt = 0;
            if (PickObjectAt(planePt, hitSolid, hitEnt))
            {
                if (hitEnt)
                    m_doc->SelectSingleEntity(hitEnt);
                else if (hitSolid)
                    m_doc->SelectSingleSolid(hitSolid);
            }
            return;
        }

        if (m_doc->GetActiveTool() == EditorTool::Select)
        {
            if (m_doc->HasSelectionDrag() && m_drag == DragMode::None)
            {
                const glm::vec3 pMin = m_doc->GetSelectionDragMin();
                const glm::vec3 pMax = m_doc->GetSelectionDragMax();
                const int h = HitResizeHandle(event->position(), pMin, pMax);
                if (h >= 0)
                {
                    m_drag = DragMode::ResizeSelectionDrag;
                    m_activeHandle = h;
                    m_pendingDragStartMin = pMin;
                    m_pendingDragStartMax = pMax;
                    m_dragStartPlane = planePt;
                    return;
                }

                const glm::vec2 p0 = ToPlane(pMin), p1 = ToPlane(pMax);
                const float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
                const float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
                if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax)
                {
                    m_drag = DragMode::MoveSelectionDrag;
                    m_pendingDragStartMin = pMin;
                    m_pendingDragStartMax = pMax;
                    m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                    return;
                }
            }

            uint32_t hitCordon = 0;
            float bestCordonArea = 1e20f;
            for (const auto& c : m_doc->GetCordons())
            {
                if (!c.active && c.id != m_doc->GetSelectedCordonId())
                    continue;
                glm::vec2 a = ToPlane(c.mins), b = ToPlane(c.maxs);
                float uMin = std::min(a.x, b.x), uMax = std::max(a.x, b.x);
                float vMin = std::min(a.y, b.y), vMax = std::max(a.y, b.y);
                if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax)
                {
                    float area = (uMax - uMin) * (vMax - vMin);
                    if (area < bestCordonArea)
                    {
                        bestCordonArea = area;
                        hitCordon = c.id;
                    }
                }
            }

            auto beginCordonDrag = [&](uint32_t id)
            {
                for (const auto& c : m_doc->GetCordons())
                {
                    if (c.id == id)
                    {
                        m_cordonDragId = id;
                        m_pendingDragStartMin = c.mins;
                        m_pendingDragStartMax = c.maxs;
                        m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                        m_drag = DragMode::MoveCordon;
                        break;
                    }
                }
                m_doc->SetSelectedCordon(id);
            };

            const uint32_t selectedCordon = m_doc->GetSelectedCordonId();
            if (selectedCordon != 0)
            {
                for (const auto& c : m_doc->GetCordons())
                {
                    if (c.id != selectedCordon)
                        continue;
                    const int h = HitResizeHandle(event->position(), c.mins, c.maxs);
                    if (h >= 0)
                    {
                        m_cordonDragId = c.id;
                        m_pendingDragStartMin = c.mins;
                        m_pendingDragStartMax = c.maxs;
                        m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                        m_activeHandle = h;
                        m_drag = DragMode::ResizeCordon;
                        return;
                    }
                    break;
                }
            }

            if (hitCordon != 0 && m_doc->GetSelectedCordonId() == hitCordon)
            {
                beginCordonDrag(hitCordon);
                return;
            }

            glm::vec3 sMin, sMax;
            if (m_doc->GetSelectionBounds(sMin, sMax))
            {
                HandleMode2D hm = m_doc->GetHandleMode2D();
                if (hm == HandleMode2D::Resize)
                {
                    int h = HitResizeHandle(event->position(), sMin, sMax);
                    if (h >= 0)
                    {
                        m_drag = DragMode::ResizeSelection;
                        m_activeHandle = h;
                        m_dragStartMin = sMin;
                        m_dragStartMax = sMax;
                        m_dragStartPlane = planePt;
                        SnapshotSelection();
                        return;
                    }
                }
                else if (hm == HandleMode2D::Rotate)
                {
                    int h = HitRotateHandle(event->position(), sMin, sMax);
                    if (h >= 0)
                    {
                        glm::vec2 c = ToPlane((sMin + sMax) * 0.5f);
                        m_rotStartAngle = std::atan2(planePt.y - c.y, planePt.x - c.x);
                        m_drag = DragMode::RotateSelection;
                        m_activeHandle = h;
                        m_dragStartMin = sMin;
                        m_dragStartMax = sMax;
                        SnapshotSelection();
                        return;
                    }
                }
                else if (hm == HandleMode2D::Shear)
                {
                    int h = HitShearHandle(event->position(), sMin, sMax);
                    if (h >= 0)
                    {
                        m_drag = DragMode::ShearSelection;
                        m_activeHandle = h;
                        m_dragStartMin = sMin;
                        m_dragStartMax = sMax;
                        m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                        SnapshotSelection();
                        return;
                    }
                }

                glm::vec2 p0 = ToPlane(sMin), p1 = ToPlane(sMax);
                float uMin = std::min(p0.x, p1.x), uMax = std::max(p0.x, p1.x);
                float vMin = std::min(p0.y, p1.y), vMax = std::max(p0.y, p1.y);
                if (planePt.x >= uMin && planePt.x <= uMax && planePt.y >= vMin && planePt.y <= vMax &&
                    !(event->modifiers() & Qt::ControlModifier))
                {
                    m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                    SnapshotSelection();
                    if (event->modifiers() & Qt::ShiftModifier)
                    {
                        m_drag = DragMode::CloneDrag;
                        m_cloneSolids = m_beforeSolids;
                        m_cloneEntities = m_beforeEntities;
                    }
                    else
                    {
                        m_drag = DragMode::MoveSelection;
                        m_pendingClickCycle = true;
                    }
                    return;
                }
            }

            uint32_t hitSolid = 0, hitEnt = 0;
            if (PickObjectAt(planePt, hitSolid, hitEnt))
            {
                bool ctrl = (event->modifiers() & Qt::ControlModifier) != 0;
                if (hitEnt)
                {
                    if (ctrl)
                        m_doc->ToggleEntitySelection(hitEnt);
                    else
                        m_doc->SelectSingleEntity(hitEnt);
                }
                else if (hitSolid)
                {
                    if (ctrl)
                        m_doc->ToggleSolidSelection(hitSolid);
                    else
                        m_doc->SelectSingleSolid(hitSolid);
                }
                if (!ctrl && (hitEnt || hitSolid))
                {
                    SnapshotSelection();
                    m_dragStartPlane = glm::vec2(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                    m_drag = DragMode::MoveSelection;
                    m_dragMoved = false;
                }
            }
            else
            {
                m_selectAdditive = (event->modifiers() & Qt::ControlModifier) != 0;
                const glm::vec2 snapped(SnapValue(planePt.x, grid), SnapValue(planePt.y, grid));
                m_selectStart2D = snapped;
                m_selectEnd2D = snapped;
                m_hasSelectDrag = true;
                m_drag = DragMode::SelectDrag;
                const glm::vec3 a = PlaneToWorld(snapped, -1000000.0f);
                const glm::vec3 b = PlaneToWorld(snapped, 1000000.0f);
                m_doc->BeginSelectionDrag(glm::min(a, b), glm::max(a, b), m_selectAdditive);
                return;
            }
        }
    }

    void Viewport2D::mouseMoveEvent(QMouseEvent* event)
    {
        const QPointF pos = event->position();
        UpdateDrag(pos, ScreenToPlane(pos), m_doc->GetGridSize(), (event->modifiers() & Qt::AltModifier) != 0);
    }

    void Viewport2D::mouseReleaseEvent(QMouseEvent* event)
    {
        if (m_drag == DragMode::DragVertex &&
            m_doc->TryMergeVertex(m_vtxSolidId, m_vtxOrigPos, m_vtxDragPos, m_beforeSolids, m_beforeEntities))
        {
            m_beforeSolids.clear();
            m_beforeEntities.clear();
            m_drag = DragMode::None;
            unsetCursor();
            update();
            return;
        }

        if (event->button() == Qt::RightButton && m_rmbDown)
        {
            m_rmbDown = false;
            if (m_drag == DragMode::None)
            {
                glm::vec3 wp = PlaneToWorld(ScreenToPlane(event->position()), 0.0f);
                emit ContextMenuRequested(event->globalPosition().toPoint(), wp);
                return;
            }
        }

        if (m_drag == DragMode::SelectDrag)
        {
            const bool clicked = QPointF(event->position() - m_lmbPressPos).manhattanLength() <= 4.0f;
            m_drag = DragMode::None;
            if (clicked)
            {
                if (!m_selectAdditive)
                    m_doc->ClearSelection();
                m_hasSelectDrag = false;
                m_doc->CancelSelectionDrag();
            }
            update();
            return;
        }

        if (m_pendingClickCycle)
        {
            m_pendingClickCycle = false;
            m_doc->CycleHandleMode2D();
            m_beforeSolids.clear();
            m_beforeEntities.clear();
            m_drag = DragMode::None;
            unsetCursor();
            return;
        }

        if (m_drag == DragMode::CloneDrag)
        {
            uint32_t nextId = m_doc->AllocateNextId();
            for (auto& s : m_cloneSolids)
                s.id = nextId++;
            for (auto& e : m_cloneEntities)
            {
                e.id = nextId++;
                for (auto& s : e.solids)
                    s.id = nextId++;
            }
            if (!m_cloneSolids.empty() || !m_cloneEntities.empty())
            {
                m_doc->GetUndoStack()->push(
                    new AddObjectsCommand(m_doc, "Duplicate", std::move(m_cloneSolids), std::move(m_cloneEntities)));
            }
            m_cloneSolids.clear();
            m_cloneEntities.clear();
            m_beforeSolids.clear();
            m_beforeEntities.clear();
        }
        else if (m_drag == DragMode::MoveSelection || m_drag == DragMode::ResizeSelection || m_drag == DragMode::RotateSelection ||
                 m_drag == DragMode::ShearSelection || m_drag == DragMode::DragVertex)
        {
            std::vector<MapFormat::MapSolid> afterSolids;
            std::vector<MapFormat::MapEntity> afterEntities;
            for (const auto& b : m_beforeSolids)
            {
                for (const auto& s : m_doc->GetMap().worldSolids)
                    if (s.id == b.id)
                        afterSolids.push_back(s);
            }
            for (const auto& b : m_beforeEntities)
            {
                for (const auto& e : m_doc->GetMap().entities)
                    if (e.id == b.id)
                        afterEntities.push_back(e);
            }

            QString label = "Transform";
            if (m_drag == DragMode::MoveSelection)
                label = "Move";
            else if (m_drag == DragMode::ResizeSelection)
                label = "Resize";
            else if (m_drag == DragMode::RotateSelection)
                label = "Rotate";
            else if (m_drag == DragMode::ShearSelection)
                label = "Shear";
            else if (m_drag == DragMode::DragVertex)
                label = "Edit Vertex";

            if (m_drag != DragMode::MoveSelection || m_dragMoved)
            {
                m_doc->GetUndoStack()->push(
                    new TransformSelectionCommand(m_doc, label, m_beforeSolids, afterSolids, m_beforeEntities, afterEntities));
            }
            m_dragMoved = false;
            m_beforeSolids.clear();
            m_beforeEntities.clear();
        }

        m_drag = DragMode::None;
        m_activeHandle = -1;
        m_clipHandleIdx = -1;
        unsetCursor();
        update();
    }

    void Viewport2D::mouseDoubleClickEvent(QMouseEvent* event)
    {
        if (event->button() != Qt::LeftButton)
            return;
        if (!m_doc->GetSelectedEntities().empty())
            emit PropertiesRequested();
        else if (!m_doc->GetSelectedSolids().empty())
            m_doc->CycleHandleMode2D();
    }

    void Viewport2D::wheelEvent(QWheelEvent* event)
    {
        glm::vec2 before = ScreenToPlane(event->position());
        float factor = (event->angleDelta().y() > 0) ? 1.15f : (1.0f / 1.15f);
        m_zoom = std::clamp(m_zoom * factor, 2.0f, 512.0f);
        glm::vec2 after = ScreenToPlane(event->position());
        m_pan += (before - after);
        update();
    }
} // namespace Editor
