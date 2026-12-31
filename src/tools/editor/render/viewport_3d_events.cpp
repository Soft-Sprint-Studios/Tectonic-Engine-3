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
#include "viewport_3d.h"
#include "commands.h"
#include "document.h"
#include <QCursor>
#include <QMouseEvent>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{
    void Viewport3D::mousePressEvent(QMouseEvent* event)
    {
        m_lastMouse = event->position();
        if (m_doc->IsCarving())
        {
            if (event->button() == Qt::RightButton)
            {
                m_doc->CancelCarve();
                return;
            }
            if (event->button() == Qt::LeftButton)
            {
                glm::vec3 ro, rd;
                ComputeRay(event->position(), ro, rd);
                float bestT = 1e20f;
                uint32_t bestSolid = 0;
                for (const auto& rs : m_doc->GetRenderSolids())
                {
                    if (!m_doc->IsRenderSolidVisible(rs))
                        continue;
                    float boxT = 0.0f;
                    if (!RayBox(ro, rd, rs.mins, rs.maxs, boxT))
                        continue;
                    for (const auto& f : rs.faces)
                    {
                        for (size_t i = 1; i + 1 < f.vertices.size(); ++i)
                        {
                            float t = 0.0f;
                            if (RayTriangle(ro, rd, f.vertices[0], f.vertices[i], f.vertices[i + 1], t) && t < bestT)
                            {
                                bestT = t;
                                bestSolid = rs.id;
                            }
                        }
                    }
                }
                if (bestSolid != 0)
                    m_doc->CarveClickedSolid(bestSolid);
                return;
            }
        }
        if (m_pointPickMode && event->button() == Qt::LeftButton)
        {
            m_pointPickMode = false;
            unsetCursor();
            glm::vec3 ro, rd, hp, hn;
            ComputeRay(event->position(), ro, rd);
            if (RaycastWorld(ro, rd, hp, hn))
            {
                emit PointPicked(hp);
            }
            else
            {
                float t = (std::abs(rd.y) > 1e-4f) ? (-ro.y / rd.y) : 6.0f;
                if (t < 0.1f || t > 100.0f)
                    t = 6.0f;
                emit PointPicked(ro + rd * t);
            }
            return;
        }
        if (event->button() == Qt::LeftButton)
        {
            if (m_doc->GetActiveTool() == EditorTool::FaceEdit && m_doc->IsDispSculptActive() && StartDispSculpt(event->position(), false))
                return;

            if (m_doc->GetActiveTool() == EditorTool::Block && m_blockExtrudingHeight)
            {
                m_blockExtrudingHeight = false;
                emit RequestCommitEnter();
                return;
            }
            HandleLeftPress(event->position(), (event->modifiers() & Qt::ControlModifier) != 0);
        }
        else if (event->button() == Qt::RightButton)
        {
            if (m_mouseLook)
            {
                SetMouseLook(false);
                return;
            }
            if (m_doc->GetActiveTool() == EditorTool::FaceEdit && m_doc->IsDispSculptActive() && StartDispSculpt(event->position(), true))
                return;
            if (m_doc->GetActiveTool() == EditorTool::FaceEdit && !m_doc->IsDispSculptActive())
            {
                glm::vec3 ro, rd;
                ComputeRay(event->position(), ro, rd);
                float bestT = 1e20f;
                FaceRef targetFace;
                for (const auto& rs : m_doc->GetRenderSolids())
                {
                    if (rs.entityId != 0 || !m_doc->IsRenderSolidVisible(rs))
                        continue;
                    float boxT = 0.0f;
                    if (!RayBox(ro, rd, rs.mins, rs.maxs, boxT))
                        continue;
                    for (const auto& rf : rs.faces)
                    {
                        for (size_t i = 1; i + 1 < rf.vertices.size(); ++i)
                        {
                            float t = 0.0f;
                            if (RayTriangle(ro, rd, rf.vertices[0], rf.vertices[i], rf.vertices[i + 1], t) && t < bestT)
                            {
                                bestT = t;
                                targetFace = FaceRef{rs.id, 0, rf.sourceFaceIndex, true};
                            }
                        }
                    }
                }
                if (targetFace.valid)
                    m_doc->ApplyFacePaintTo(targetFace, (event->modifiers() & Qt::ShiftModifier) != 0);
            }
            else
            {
                emit ContextMenuRequested(event->globalPosition().toPoint());
            }
        }
        else if (event->button() == Qt::MiddleButton)
        {
            m_drag = Drag3D::Pan;
            setCursor(Qt::ClosedHandCursor);
        }
    }

    void Viewport3D::mouseMoveEvent(QMouseEvent* event)
    {
        QPointF pos = event->position();
        QPointF delta = pos - m_lastMouse;
        m_lastMouse = pos;
        float grid = m_doc->GetGridSize();

        if (m_mouseLook)
        {
            QPoint center(width() / 2, height() / 2);
            QPointF d = pos - QPointF(center);
            if (std::abs(d.x()) > 0.5 || std::abs(d.y()) > 0.5)
            {
                m_yaw += static_cast<float>(d.x()) * 0.20f;
                m_pitch = std::clamp(m_pitch - static_cast<float>(d.y()) * 0.20f, -89.0f, 89.0f);
                QCursor::setPos(mapToGlobal(center));
                m_lastMouse = QPointF(center);
                update();
            }
            return;
        }

        if (m_drag == Drag3D::None && ((m_doc->GetActiveTool() == EditorTool::FaceEdit && m_doc->IsDispSculptActive()) ||
                                       m_doc->GetActiveTool() == EditorTool::Sprinkle))
        {
            glm::vec3 ro, rd, hp, hn;
            ComputeRay(pos, ro, rd);
            if (RaycastWorld(ro, rd, hp, hn))
            {
                m_dispHasHover = true;
                m_dispHoverPos = hp;
                m_dispHoverNormal = hn;
                m_meshesDirty = true;
                update();
            }
            else if (m_dispHasHover)
            {
                m_dispHasHover = false;
                m_meshesDirty = true;
                update();
            }
        }

        if (m_drag == Drag3D::Pan)
        {
            glm::vec3 fwd = GetForward();
            glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));
            glm::vec3 up = glm::normalize(glm::cross(right, fwd));
            m_camPos -= right * (static_cast<float>(delta.x()) * 0.02f);
            m_camPos += up * (static_cast<float>(delta.y()) * 0.02f);
            update();
        }
        else if (m_drag == Drag3D::MoveCordon)
        {
            glm::vec3 ro, rd, hit;
            ComputeRay(pos, ro, rd);
            if (RayPlaneHit(ro, rd, m_gizmoOrigin, m_gizmoDragNormal, hit))
            {
                glm::vec3 delta;
                if (m_gizmoAxis >= 0)
                {
                    glm::vec3 ax(0.0f);
                    ax[m_gizmoAxis] = 1.0f;
                    delta = ax * SnapValue(glm::dot(hit - m_gizmoStartHit, ax), grid);
                }
                else
                {
                    delta = SnapVec3(hit - m_gizmoStartHit, grid);
                }
                m_doc->SetCordonBounds(m_cordonDragId, m_gizmoStartMin + delta, m_gizmoStartMax + delta);
            }
        }
        else if (m_drag == Drag3D::GizmoMove)
        {
            glm::vec3 ro, rd, hit;
            ComputeRay(pos, ro, rd);
            glm::vec3 ax(0.0f);
            ax[m_gizmoAxis] = 1.0f;
            if (RayPlaneHit(ro, rd, m_gizmoOrigin, m_gizmoDragNormal, hit))
            {
                glm::vec3 dVec = ax * SnapValue(glm::dot(hit - m_gizmoStartHit, ax), grid);
                auto& map = m_doc->GetMapMutable();
                for (const auto& orig : m_beforeSolids)
                {
                    for (auto& dst : map.worldSolids)
                    {
                        if (dst.id == orig.id)
                        {
                            dst = orig;
                            TranslateSolid(dst, dVec);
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
                            dst.origin += dVec;
                            for (auto& s : dst.solids)
                                TranslateSolid(s, dVec);
                            break;
                        }
                    }
                }
                m_doc->NotifyGeometryUpdated();
            }
        }
        else if (m_drag == Drag3D::GizmoScale)
        {
            glm::vec3 ro, rd, hit;
            ComputeRay(pos, ro, rd);
            glm::vec3 ax(0.0f);
            ax[m_gizmoAxis] = 1.0f;
            if (RayPlaneHit(ro, rd, m_gizmoOrigin, m_gizmoDragNormal, hit))
            {
                float halfBase = std::max(0.1f, (m_gizmoStartMax[m_gizmoAxis] - m_gizmoStartMin[m_gizmoAxis]) * 0.5f);
                float amt = SnapValue(glm::dot(hit - m_gizmoStartHit, ax), grid);
                float factor = std::max(0.1f, (halfBase + amt) / halfBase);
                glm::vec3 sc(1.0f);
                sc[m_gizmoAxis] = factor;
                auto& map = m_doc->GetMapMutable();
                for (const auto& orig : m_beforeSolids)
                {
                    for (auto& dst : map.worldSolids)
                    {
                        if (dst.id == orig.id)
                        {
                            dst = orig;
                            ScaleSolidFromCenter(dst, m_gizmoOrigin, sc);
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
                                ScaleSolidFromCenter(s, m_gizmoOrigin, sc);
                            break;
                        }
                    }
                }
                m_doc->NotifyGeometryUpdated();
            }
        }
        else if (m_drag == Drag3D::GizmoRotate)
        {
            glm::vec3 ro, rd, hit;
            ComputeRay(pos, ro, rd);
            glm::vec3 n(0.0f);
            n[m_gizmoAxis] = 1.0f;
            if (RayPlaneHit(ro, rd, m_gizmoOrigin, n, hit))
            {
                glm::vec3 r = hit - m_gizmoOrigin;
                float ang = std::atan2(r[(m_gizmoAxis + 2) % 3], r[(m_gizmoAxis + 1) % 3]) - m_gizmoRotStart;
                if (!(event->modifiers() & Qt::AltModifier))
                {
                    float step = glm::radians(15.0f);
                    ang = std::round(ang / step) * step;
                }
                glm::mat4 rot = glm::rotate(glm::mat4(1.0f), ang, n);
                auto& map = m_doc->GetMapMutable();
                for (const auto& orig : m_beforeSolids)
                {
                    for (auto& dst : map.worldSolids)
                    {
                        if (dst.id == orig.id)
                        {
                            dst = orig;
                            RotateSolid(dst, m_gizmoOrigin, m_gizmoAxis, ang);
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
                            dst.origin = m_gizmoOrigin + glm::vec3(rot * glm::vec4(orig.origin - m_gizmoOrigin, 0.0f));
                            if (m_gizmoAxis == 1)
                                dst.angles.y -= glm::degrees(ang);
                            else if (m_gizmoAxis == 2)
                                dst.angles.x += glm::degrees(ang);
                            else
                                dst.angles.z += glm::degrees(ang);
                            for (auto& s : dst.solids)
                                RotateSolid(s, m_gizmoOrigin, m_gizmoAxis, ang);
                            break;
                        }
                    }
                }
                m_doc->NotifyGeometryUpdated();
            }
        }
        else if (m_drag == Drag3D::DrawBlock)
        {
            glm::vec3 ro, rd;
            ComputeRay(pos, ro, rd);
            float denom = rd[m_blockNormalAxis];
            if (std::abs(denom) > 1e-4f)
            {
                float t = (m_blockBasePlaneVal - ro[m_blockNormalAxis]) / denom;
                if (t > 0.05f && t < 300.0f)
                {
                    glm::vec3 cur = SnapVec3(ro + rd * t, grid);
                    glm::vec3 bMin = glm::min(m_blockStart3D, cur);
                    glm::vec3 bMax = glm::max(m_blockStart3D, cur);
                    for (int i = 0; i < 3; ++i)
                    {
                        if (i == m_blockNormalAxis)
                        {
                            if (m_blockExtrudeSign >= 0.0f)
                            {
                                bMin[i] = m_blockBasePlaneVal;
                                bMax[i] = m_blockBasePlaneVal + grid;
                            }
                            else
                            {
                                bMin[i] = m_blockBasePlaneVal - grid;
                                bMax[i] = m_blockBasePlaneVal;
                            }
                        }
                        else if (bMax[i] - bMin[i] < grid)
                        {
                            bMax[i] = bMin[i] + grid;
                        }
                    }
                    m_doc->SetPendingBox(bMin, bMax);
                }
            }
        }
        else if (m_blockExtrudingHeight)
        {
            glm::vec3 ro, rd;
            ComputeRay(pos, ro, rd);
            glm::vec3 B = (m_blockFootprintMin + m_blockFootprintMax) * 0.5f;
            B[m_blockNormalAxis] = m_blockBasePlaneVal;
            glm::vec3 N(0.0f);
            N[m_blockNormalAxis] = m_blockExtrudeSign;
            glm::vec3 w0 = B - ro;
            float b = glm::dot(N, rd), d = glm::dot(N, w0), e = glm::dot(rd, w0);
            float denom = 1.0f - b * b;
            float h = (denom > 0.04f) ? ((b * e - d) / denom) : (static_cast<float>(m_blockExtrudeMouseStart.y() - pos.y()) * grid * 0.08f);
            float snappedH = SnapValue(h, grid);
            if (std::abs(snappedH) < grid)
                snappedH = (snappedH >= 0.0f ? grid : -grid);
            float targetVal = m_blockBasePlaneVal + snappedH * m_blockExtrudeSign;
            glm::vec3 bMin = m_blockFootprintMin, bMax = m_blockFootprintMax;
            bMin[m_blockNormalAxis] = std::min(m_blockBasePlaneVal, targetVal);
            bMax[m_blockNormalAxis] = std::max(m_blockBasePlaneVal, targetVal);
            m_doc->SetPendingBox(bMin, bMax);
        }
        else if (m_drag == Drag3D::DragVertex)
        {
            glm::vec3 ro, rd;
            ComputeRay(pos, ro, rd);
            float denom = glm::dot(rd, m_vtxPlaneNormal);
            if (std::abs(denom) > 1e-5f)
            {
                float t = (m_vtxPlaneDist - glm::dot(ro, m_vtxPlaneNormal)) / denom;
                if (t > 0.05f && t < 200.0f)
                {
                    glm::vec3 vDelta = SnapVec3(ro + rd * t, grid) - m_vtxOrigPos;
                    m_vtxDragPos = m_vtxOrigPos + vDelta;
                    for (const auto& orig : m_beforeSolids)
                    {
                        if (auto* dst = m_doc->FindSolidMutable(orig.id))
                        {
                            *dst = orig;
                            for (auto& f : dst->faces)
                            {
                                for (auto& v : f.vertices)
                                    if (glm::length(v - m_vtxOrigPos) < 1e-3f)
                                        v += vDelta;
                            }
                            RecomputeSolidPlanes(*dst);
                        }
                    }
                    m_doc->NotifyGeometryUpdated();
                }
            }
        }
        else if (m_drag == Drag3D::SprinkleDrag)
        {
            ApplySprinkleStroke(pos);
        }
        else if (m_drag == Drag3D::SculptDisp)
        {
            ApplyDispSculptStroke(pos, m_dispDragLower, false);
        }
        else if (m_drag == Drag3D::DrawClip)
        {
            glm::vec3 ro, rd, hp, hn;
            ComputeRay(pos, ro, rd);
            if (!RaycastWorld(ro, rd, hp, hn))
            {
                float t = (std::abs(rd.y) > 1e-4f) ? ((m_clipP0.y - ro.y) / rd.y) : 6.0f;
                if (t < 0.05f || t > 200.0f)
                    t = 6.0f;
                hp = ro + rd * t;
            }
            glm::vec3 p1 = SnapVec3(hp, grid);
            glm::vec3 d = p1 - m_clipP0;
            if (glm::length(d) > 1e-4f)
            {
                glm::vec3 n = glm::cross(d, glm::vec3(0.0f, 1.0f, 0.0f));
                if (glm::length(n) < 1e-4f)
                    n = glm::cross(d, glm::vec3(1.0f, 0.0f, 0.0f));
                m_doc->SetClipLine(m_clipP0, p1, glm::normalize(n));
            }
        }
    }

    void Viewport3D::mouseReleaseEvent(QMouseEvent* event)
    {
        if (m_drag == Drag3D::DragVertex &&
            m_doc->TryMergeVertex(m_vtxSolidId, m_vtxOrigPos, m_vtxDragPos, m_beforeSolids, m_beforeEntities))
        {
            m_beforeSolids.clear();
            m_beforeEntities.clear();
            m_drag = Drag3D::None;
            if (!m_mouseLook)
                unsetCursor();
            return;
        }

        if (m_drag == Drag3D::DrawBlock)
        {
            m_drag = Drag3D::None;
            m_blockDraggingFootprint = false;
            m_blockExtrudingHeight = true;
            m_blockExtrudeMouseStart = event->position();
            m_blockFootprintMin = m_doc->GetPendingBoxMin();
            m_blockFootprintMax = m_doc->GetPendingBoxMax();
            unsetCursor();
            return;
        }

        if (m_drag == Drag3D::SprinkleDrag)
        {
            auto& ents = m_doc->GetMapMutable().entities;
            for (const auto& pe : m_sprinklePlaced)
                ents.erase(std::remove_if(ents.begin(), ents.end(), [&](const auto& x) { return x.id == pe.id; }), ents.end());
            for (const auto& re : m_sprinkleRemoved)
                ents.push_back(re);

            if (!m_sprinkleRemoved.empty() && m_sprinklePlaced.empty())
            {
                m_doc->GetUndoStack()->push(new DeleteSelectionCommand(m_doc, {}, std::move(m_sprinkleRemoved)));
            }
            else if (!m_sprinklePlaced.empty())
            {
                for (const auto& re : m_sprinkleRemoved)
                    ents.erase(std::remove_if(ents.begin(), ents.end(), [&](const auto& x) { return x.id == re.id; }), ents.end());
                m_doc->GetUndoStack()->push(new AddObjectsCommand(m_doc, "Sprinkle", {}, std::move(m_sprinklePlaced)));
            }
            m_sprinklePlaced.clear();
            m_sprinkleRemoved.clear();
            m_sprinkleCells.clear();
        }
        else if (m_drag == Drag3D::GizmoMove || m_drag == Drag3D::GizmoRotate || m_drag == Drag3D::GizmoScale ||
                 m_drag == Drag3D::DragVertex || m_drag == Drag3D::SculptDisp)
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

            QString label =
                (m_drag == Drag3D::GizmoMove)
                    ? "Move"
                    : (m_drag == Drag3D::GizmoRotate
                           ? "Rotate"
                           : (m_drag == Drag3D::GizmoScale ? "Scale"
                                                           : (m_drag == Drag3D::SculptDisp ? "Sculpt Displacement" : "Edit Vertex")));
            m_doc->GetUndoStack()->push(
                new TransformSelectionCommand(m_doc, label, m_beforeSolids, afterSolids, m_beforeEntities, afterEntities));
            m_beforeSolids.clear();
            m_beforeEntities.clear();
            m_gizmoAxis = -1;
        }

        if (m_drag == Drag3D::MoveCordon)
        {
            m_gizmoAxis = -1;
            m_cordonDragId = 0;
        }
        m_drag = Drag3D::None;
        if (!m_mouseLook)
            unsetCursor();
    }

    void Viewport3D::mouseDoubleClickEvent(QMouseEvent* event)
    {
        if (event->button() == Qt::LeftButton && !m_doc->GetSelectedEntities().empty())
            emit PropertiesRequested();
    }
} // namespace Editor
