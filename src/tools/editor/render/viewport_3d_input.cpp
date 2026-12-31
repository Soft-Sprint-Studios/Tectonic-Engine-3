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
#include "document.h"
#include <QCursor>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{
    namespace
    {
        float RayToAxisDistance(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& a, const glm::vec3& b)
        {
            glm::vec3 u = b - a;
            glm::vec3 w = ro - a;
            float au = glm::dot(u, u), bu = glm::dot(u, rd), cu = glm::dot(rd, rd);
            float du = glm::dot(u, w), eu = glm::dot(rd, w);
            float denom = au * cu - bu * bu;
            float sc = (denom < 1e-6f) ? 0.0f : std::clamp((cu * du - bu * eu) / denom, 0.0f, 1.0f);
            float tc = (bu * sc - eu) / std::max(cu, 1e-6f);
            if (tc < 0.0f)
                return 1e10f;
            return glm::length((a + u * sc) - (ro + rd * tc));
        }

    } // namespace

    bool Viewport3D::RayPlaneHit(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& p0, const glm::vec3& n, glm::vec3& outHit)
    {
        float denom = glm::dot(rd, n);
        if (std::abs(denom) < 1e-5f)
            return false;
        float t = glm::dot(p0 - ro, n) / denom;
        if (t < 0.01f)
            return false;
        outHit = ro + rd * t;
        return true;
    }

    int Viewport3D::PickGizmoAxis(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& center, float gizmoLen) const
    {
        GizmoMode gm = m_doc->GetGizmoMode();
        float best = gizmoLen * 0.24f;
        int bestAxis = -1;

        if (gm == GizmoMode::Move || gm == GizmoMode::Scale)
        {
            for (int a = 0; a < 3; ++a)
            {
                glm::vec3 dir(0.0f);
                dir[a] = 1.0f;
                float d = RayToAxisDistance(ro, rd, center, center + dir * gizmoLen);
                if (d < best)
                {
                    best = d;
                    bestAxis = a;
                }
            }
        }
        else
        {
            for (int a = 0; a < 3; ++a)
            {
                glm::vec3 n(0.0f);
                n[a] = 1.0f;
                glm::vec3 hit;
                if (!RayPlaneHit(ro, rd, center, n, hit))
                    continue;
                float ringErr = std::abs(glm::length(hit - center) - gizmoLen);
                if (ringErr < best)
                {
                    best = ringErr;
                    bestAxis = a;
                }
            }
        }
        return bestAxis;
    }

    void Viewport3D::SnapshotSelection()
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

    void Viewport3D::ComputeRay(const QPointF& pos, glm::vec3& outRo, glm::vec3& outRd) const
    {
        float aspect = (height() > 0) ? (static_cast<float>(width()) / static_cast<float>(height())) : 1.0f;
        glm::mat4 proj = glm::perspective(glm::radians(70.0f), aspect, 0.1f, 1000.0f);
        glm::mat4 view = glm::lookAt(m_camPos, m_camPos + GetForward(), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 invVP = glm::inverse(proj * view);
        float nx = (2.0f * static_cast<float>(pos.x()) / std::max(1, width())) - 1.0f;
        float ny = 1.0f - (2.0f * static_cast<float>(pos.y()) / std::max(1, height()));
        glm::vec4 nearP = invVP * glm::vec4(nx, ny, -1.0f, 1.0f);
        nearP /= nearP.w;
        glm::vec4 farP = invVP * glm::vec4(nx, ny, 1.0f, 1.0f);
        farP /= farP.w;
        outRo = glm::vec3(nearP);
        outRd = glm::normalize(glm::vec3(farP) - outRo);
    }

    bool Viewport3D::RaycastWorld(const glm::vec3& ro, const glm::vec3& rd, glm::vec3& outHitPos, glm::vec3& outHitNormal) const
    {
        float bestT = 1e20f;
        bool hit = false;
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
                        outHitPos = ro + rd * t;
                        outHitNormal = f.normal;
                        hit = true;
                    }
                }
            }
        }
        return hit;
    }

    bool Viewport3D::StartDispSculpt(const QPointF& pos, bool lower)
    {
        glm::vec3 ro, rd;
        ComputeRay(pos, ro, rd);
        float bestT = 1e20f;
        FaceRef pickedRef;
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
                        pickedRef = FaceRef{rs.id, 0, rf.sourceFaceIndex, true};
                    }
                }
            }
        }
        if (pickedRef.valid)
        {
            auto* pf = m_doc->GetMutableFace(pickedRef);
            if (pf && pf->hasDisplacement)
            {
                m_doc->SetSelectedFace(pickedRef);
                m_doc->SetFaceSelection({pickedRef});
            }
        }

        if (auto* mf = m_doc->GetMutableFace(m_doc->GetSelectedFace()); mf && mf->hasDisplacement)
        {
            m_drag = Drag3D::SculptDisp;
            m_dispDragLower = lower;
            m_beforeSolids.clear();
            for (const auto& s : m_doc->GetMap().worldSolids)
                if (s.id == m_doc->GetSelectedFace().solidId)
                    m_beforeSolids.push_back(s);
            glm::vec3 hp, hn;
            if (RaycastWorld(ro, rd, hp, hn) && !mf->vertices.empty())
                m_dispFlattenDist = glm::dot(hp - mf->vertices[0], glm::normalize(mf->normal));
            ApplyDispSculptStroke(pos, lower, true);
            return true;
        }
        return false;
    }

    void Viewport3D::ApplyDispSculptStroke(const QPointF& pos, bool lower, bool isInitialPress)
    {
        const auto& ref = m_doc->GetSelectedFace();
        if (!ref.valid || ref.entityId != 0)
            return;

        MapFormat::MapSolid* targetSolid = nullptr;
        for (auto& s : m_doc->GetMapMutable().worldSolids)
        {
            if (s.id == ref.solidId)
            {
                targetSolid = &s;
                break;
            }
        }
        if (!targetSolid || ref.faceIndex >= targetSolid->faces.size())
            return;
        auto& f = targetSolid->faces[ref.faceIndex];
        if (!f.hasDisplacement || f.vertices.size() != 4)
            return;

        glm::vec3 ro, rd, hp, hn;
        ComputeRay(pos, ro, rd);
        glm::vec3 fn = glm::normalize(f.normal);

        if (!RaycastWorld(ro, rd, hp, hn))
        {
            if (!RayPlaneHit(ro, rd, f.vertices[0], fn, hp))
                return;
        }
        m_dispHasHover = true;
        m_dispHoverPos = hp;
        m_dispHoverNormal = fn;

        float radius = std::max(0.1f, m_doc->GetDispBrushRadius());
        float baseStr = m_doc->GetDispBrushStrength() * (lower ? -1.0f : 1.0f);
        float stepScale = isInitialPress ? 1.0f : 0.25f;
        int mode = m_doc->GetDispBrushMode();

        int sz = (1 << std::clamp(f.displacement.power, 1, 5)) + 1;
        size_t total = static_cast<size_t>(sz) * sz;
        if (f.displacement.distances.size() < total)
            f.displacement.distances.resize(total, 0.0f);
        if (f.displacement.alphas.size() < total)
            f.displacement.alphas.resize(total, 0.0f);

        bool changed = false;
        for (int y = 0; y < sz; ++y)
        {
            float v = static_cast<float>(y) / static_cast<float>(sz - 1);
            for (int x = 0; x < sz; ++x)
            {
                float u = static_cast<float>(x) / static_cast<float>(sz - 1);
                size_t gi = static_cast<size_t>(y) * sz + x;
                glm::vec3 baseP = glm::mix(glm::mix(f.vertices[0], f.vertices[1], u), glm::mix(f.vertices[3], f.vertices[2], u), v);
                glm::vec3 curP = baseP + fn * f.displacement.distances[gi];
                float d = glm::distance(curP, hp);
                if (d > radius)
                    continue;

                float w = 1.0f - (d / radius);
                w = w * w;
                if (mode == 0)
                {
                    f.displacement.distances[gi] += baseStr * w * stepScale;
                }
                else if (mode == 1)
                {
                    f.displacement.distances[gi] = glm::mix(f.displacement.distances[gi], m_dispFlattenDist, w * 0.45f);
                }
                else if (mode == 2)
                {
                    f.displacement.alphas[gi] =
                        std::clamp(f.displacement.alphas[gi] + baseStr * w * (isInitialPress ? 1.0f : 0.35f), 0.0f, 1.0f);
                }
                else
                {
                    float target = m_doc->GetDispBrushStrength() * (lower ? -1.0f : 1.0f);
                    f.displacement.distances[gi] = target;
                }
                changed = true;
            }
        }
        if (changed)
            m_doc->NotifyGeometryUpdated();
    }

    void Viewport3D::ApplySprinkleStroke(const QPointF& pos)
    {
        glm::vec3 ro, rd, hp, hn(0.0f, 1.0f, 0.0f);
        ComputeRay(pos, ro, rd);
        if (!RaycastWorld(ro, rd, hp, hn))
        {
            float t = (std::abs(rd.y) > 1e-4f) ? (-ro.y / rd.y) : 6.0f;
            if (t < 0.1f || t > 100.0f)
                return;
            hp = ro + rd * t;
        }

        m_dispHasHover = true;
        m_dispHoverPos = hp;
        m_dispHoverNormal = hn;

        float radius = m_doc->GetSprinkleRadius();
        int mode = m_doc->GetSprinkleMode();

        if (mode == 1 || mode == 2)
        {
            auto& ents = m_doc->GetMapMutable().entities;
            for (size_t i = ents.size(); i > 0; --i)
            {
                const auto& e = ents[i - 1];
                if (!e.solids.empty())
                    continue;
                if (glm::distance(e.origin, hp) <= radius)
                {
                    m_sprinkleRemoved.push_back(e);
                    ents.erase(ents.begin() + static_cast<ptrdiff_t>(i - 1));
                }
            }
            if (mode == 2)
            {
                m_doc->NotifyGeometryUpdated();
                return;
            }
        }

        glm::vec2 gSize = m_doc->GetSprinkleGridSize();
        if (m_doc->GetSprinkleUseDefGrid())
        {
            if (const auto* p = m_doc->GetSprinkleDefs().Find(m_doc->GetSprinkleType()))
                gSize = glm::vec2(p->gridSize, p->gridSize);
        }
        float gx = std::max(0.2f, gSize.x);
        float gz = std::max(0.2f, gSize.y);
        glm::vec2 off = m_doc->GetSprinkleGridOffset();

        int minCX = static_cast<int>(std::floor((hp.x - radius - off.x) / gx));
        int maxCX = static_cast<int>(std::ceil((hp.x + radius - off.x) / gx));
        int minCZ = static_cast<int>(std::floor((hp.z - radius - off.y) / gz));
        int maxCZ = static_cast<int>(std::ceil((hp.z + radius - off.y) / gz));

        float densityProb = static_cast<float>(m_doc->GetSprinkleDensity()) / 100.0f;
        bool addedAny = false;

        for (int cz = minCZ; cz <= maxCZ; ++cz)
        {
            for (int cx = minCX; cx <= maxCX; ++cx)
            {
                if (!m_sprinkleCells.insert({cx, cz}).second)
                    continue;
                float wx = off.x + (static_cast<float>(cx) + 0.5f) * gx;
                float wz = off.y + (static_cast<float>(cz) + 0.5f) * gz;
                if (glm::distance(glm::vec2(wx, wz), glm::vec2(hp.x, hp.z)) > radius)
                    continue;
                float r01 = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
                if (r01 > densityProb)
                    continue;

                glm::vec3 cellPos(wx, hp.y, wz), chp, chn;
                if (RaycastWorld(glm::vec3(wx, hp.y + 4.0f, wz), glm::vec3(0.0f, -1.0f, 0.0f), chp, chn))
                    cellPos = chp;

                MapFormat::MapEntity ent = m_doc->MakeSprinkleEntity(cellPos);
                ent.id = m_doc->AllocateNextId();
                m_sprinklePlaced.push_back(ent);
                m_doc->GetMapMutable().entities.push_back(ent);
                addedAny = true;
            }
        }
        if (addedAny || mode == 1)
            m_doc->NotifyGeometryUpdated();
    }

    void Viewport3D::HandleLeftPress(const QPointF& pos, bool ctrl)
    {
        glm::vec3 ro, rd;
        ComputeRay(pos, ro, rd);
        float grid = m_doc->GetGridSize();
        EditorTool tool = m_doc->GetActiveTool();

        uint32_t hitCordon = 0;
        glm::vec3 hitCordonMin(0.0f), hitCordonMax(0.0f);
        float hitCordonT = 1e20f;
        if (tool == EditorTool::Select)
        {
            const uint32_t selectedCordon = m_doc->GetSelectedCordonId();
            glm::vec3 selectedMin(0.0f), selectedMax(0.0f);
            bool hasSelected = false;
            for (const auto& c : m_doc->GetCordons())
            {
                if (c.id == selectedCordon)
                {
                    hasSelected = true;
                    selectedMin = c.mins;
                    selectedMax = c.maxs;
                }
                if (!c.active && c.id != m_doc->GetSelectedCordonId())
                    continue;
                float t = 0.0f;
                if (RayBox(ro, rd, c.mins, c.maxs, t) && t < hitCordonT)
                {
                    hitCordonT = t;
                    hitCordon = c.id;
                    hitCordonMin = c.mins;
                    hitCordonMax = c.maxs;
                }
            }

            if (hasSelected)
            {
                m_doc->SetSelectedCordon(selectedCordon);
                const glm::vec3 center = (selectedMin + selectedMax) * 0.5f;
                const float gLen = std::max(1.0f, glm::length(center - m_camPos)) * 0.16f;
                const int axis = PickGizmoAxis(ro, rd, center, gLen);
                if (axis >= 0)
                {
                    m_cordonDragId = selectedCordon;
                    m_gizmoAxis = axis;
                    m_gizmoOrigin = center;
                    m_gizmoStartMin = selectedMin;
                    m_gizmoStartMax = selectedMax;
                    glm::vec3 ax(0.0f);
                    ax[axis] = 1.0f;
                    glm::vec3 pNormal = glm::cross(ax, glm::cross(GetForward(), ax));
                    if (glm::length(pNormal) < 1e-4f)
                        pNormal = -GetForward();
                    m_gizmoDragNormal = glm::normalize(pNormal);
                    if (!RayPlaneHit(ro, rd, center, m_gizmoDragNormal, m_gizmoStartHit))
                        m_gizmoStartHit = center;
                    m_drag = Drag3D::MoveCordon;
                    return;
                }
            }

            if (hitCordon != 0 && m_doc->GetSelectedCordonId() == hitCordon)
            {
                m_cordonDragId = hitCordon;
                m_gizmoAxis = -1;
                m_gizmoOrigin = (hitCordonMin + hitCordonMax) * 0.5f;
                m_gizmoDragNormal = -GetForward();
                if (!RayPlaneHit(ro, rd, m_gizmoOrigin, m_gizmoDragNormal, m_gizmoStartHit))
                    m_gizmoStartHit = ro + rd * hitCordonT;
                m_gizmoStartMin = hitCordonMin;
                m_gizmoStartMax = hitCordonMax;
                m_drag = Drag3D::MoveCordon;
                m_doc->SetSelectedCordon(hitCordon);
                return;
            }
        }

        if (tool == EditorTool::Select && !ctrl)
        {
            glm::vec3 bMin, bMax;
            if (m_doc->GetSelectionBounds(bMin, bMax))
            {
                glm::vec3 center = (bMin + bMax) * 0.5f;
                float gLen = std::max(1.0f, glm::length(center - m_camPos)) * 0.16f;
                int axis = PickGizmoAxis(ro, rd, center, gLen);
                if (axis >= 0)
                {
                    m_gizmoAxis = axis;
                    m_gizmoOrigin = center;
                    m_gizmoStartMin = bMin;
                    m_gizmoStartMax = bMax;
                    SnapshotSelection();

                    GizmoMode gm = m_doc->GetGizmoMode();
                    if (gm == GizmoMode::Move || gm == GizmoMode::Scale)
                    {
                        glm::vec3 ax(0.0f);
                        ax[axis] = 1.0f;
                        glm::vec3 pNormal = glm::cross(ax, glm::cross(GetForward(), ax));
                        if (glm::length(pNormal) < 1e-4f)
                            pNormal = -GetForward();
                        m_gizmoDragNormal = glm::normalize(pNormal);
                        if (!RayPlaneHit(ro, rd, center, m_gizmoDragNormal, m_gizmoStartHit))
                            m_gizmoStartHit = center;
                        m_drag = (gm == GizmoMode::Move) ? Drag3D::GizmoMove : Drag3D::GizmoScale;
                    }
                    else
                    {
                        glm::vec3 n(0.0f);
                        n[axis] = 1.0f;
                        glm::vec3 hit;
                        RayPlaneHit(ro, rd, center, n, hit);
                        glm::vec3 r = hit - center;
                        m_gizmoRotStart = std::atan2(r[(axis + 2) % 3], r[(axis + 1) % 3]);
                        m_drag = Drag3D::GizmoRotate;
                    }
                    return;
                }
            }
        }

        if (tool == EditorTool::Block)
        {
            glm::vec3 hp, hn(0.0f, 1.0f, 0.0f);
            if (!RaycastWorld(ro, rd, hp, hn))
            {
                float t = (std::abs(rd.y) > 1e-4f) ? (-ro.y / rd.y) : 6.0f;
                if (t < 0.1f || t > 100.0f)
                    t = 6.0f;
                hp = ro + rd * t;
                hn = glm::vec3(0.0f, 1.0f, 0.0f);
            }
            glm::vec3 an = glm::abs(hn);
            int axis = (an.x >= an.y && an.x >= an.z) ? 0 : ((an.y >= an.x && an.y >= an.z) ? 1 : 2);
            m_blockNormalAxis = axis;
            m_blockExtrudeSign = (hn[axis] >= 0.0f) ? 1.0f : -1.0f;
            m_blockStart3D = SnapVec3(hp, grid);
            m_blockBasePlaneVal = m_blockStart3D[axis];
            m_blockDraggingFootprint = true;
            m_blockExtrudingHeight = false;
            m_drag = Drag3D::DrawBlock;
            m_doc->SetPendingBox(m_blockStart3D, m_blockStart3D + glm::vec3(grid));
            return;
        }

        if (tool == EditorTool::Polygon)
        {
            glm::vec3 hp, hn(0.0f, 1.0f, 0.0f);
            if (!RaycastWorld(ro, rd, hp, hn))
            {
                float t = (std::abs(rd.y) > 1e-4f) ? (-ro.y / rd.y) : 6.0f;
                if (t < 0.1f || t > 100.0f)
                    t = 6.0f;
                hp = ro + rd * t;
            }
            m_doc->AddPolygonPoint(SnapVec3(hp, grid), hn);
            return;
        }

        if (tool == EditorTool::Clip)
        {
            glm::vec3 hp, hn(0.0f, 1.0f, 0.0f);
            if (!RaycastWorld(ro, rd, hp, hn))
            {
                float t = (std::abs(rd.y) > 1e-4f) ? (-ro.y / rd.y) : 6.0f;
                if (t < 0.1f || t > 100.0f)
                    t = 6.0f;
                hp = ro + rd * t;
            }
            m_clipP0 = SnapVec3(hp, grid);
            m_drag = Drag3D::DrawClip;
            return;
        }

        if (tool == EditorTool::VertexEdit)
        {
            float bestT = 1e20f;
            uint32_t hitSolid = 0;
            glm::vec3 hitVertex(0.0f);
            for (const auto& rs : m_doc->GetRenderSolids())
            {
                if (!m_doc->GetSelectedSolids().count(rs.id) && !(rs.entityId != 0 && m_doc->GetSelectedEntities().count(rs.entityId)))
                    continue;
                for (const auto& face : rs.faces)
                {
                    for (const auto& v : face.vertices)
                    {
                        float t = 0.0f;
                        if (RayBox(ro, rd, v - glm::vec3(0.14f), v + glm::vec3(0.14f), t) && t < bestT)
                        {
                            bestT = t;
                            hitSolid = rs.id;
                            hitVertex = v;
                        }
                    }
                }
            }
            if (hitSolid)
            {
                m_drag = Drag3D::DragVertex;
                m_vtxSolidId = hitSolid;
                m_vtxOrigPos = hitVertex;
                m_vtxDragPos = hitVertex;
                m_vtxPlaneNormal = -GetForward();
                m_vtxPlaneDist = glm::dot(m_vtxPlaneNormal, hitVertex);
                m_beforeSolids.clear();
                if (const auto* sel = m_doc->FindSolid(hitSolid))
                    m_beforeSolids.push_back(*sel);
                m_beforeEntities.clear();
                uint32_t ownerEnt = m_doc->FindSolidEntityId(hitSolid);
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

        if (tool == EditorTool::Sprinkle)
        {
            m_drag = Drag3D::SprinkleDrag;
            m_sprinklePlaced.clear();
            m_sprinkleRemoved.clear();
            m_sprinkleCells.clear();
            ApplySprinkleStroke(pos);
            return;
        }

        if (tool == EditorTool::Entity || tool == EditorTool::Decal)
        {
            glm::vec3 hp, hn(0.0f, 1.0f, 0.0f);
            if (!RaycastWorld(ro, rd, hp, hn))
            {
                float t = (std::abs(rd.y) > 1e-4f) ? (-ro.y / rd.y) : 4.0f;
                if (t < 0.1f || t > 100.0f)
                    t = 4.0f;
                hp = ro + rd * t;
            }
            if (tool == EditorTool::Decal)
                m_doc->PlaceDecalAt(hp);
            else
                m_doc->PlaceEntityAt(hp + hn * 0.35f);
            return;
        }

        float bestT = 1e20f;
        uint32_t bestSolid = 0, bestEnt = 0;
        FaceRef bestFace;

        if (tool != EditorTool::FaceEdit)
        {
            for (const auto& e : m_doc->GetMap().entities)
            {
                if (!e.solids.empty() || !m_doc->IsEntityVisible(e))
                    continue;
                glm::vec3 eMin, eMax;
                if (!m_doc->GetEntityWorldBounds(e, eMin, eMax))
                {
                    eMin = e.origin - glm::vec3(0.42f);
                    eMax = e.origin + glm::vec3(0.42f);
                }
                float t = 0.0f;
                if (RayBox(ro, rd, eMin, eMax, t) && t < bestT)
                {
                    bestT = t;
                    bestEnt = e.id;
                    bestSolid = 0;
                }
            }
        }

        for (const auto& rs : m_doc->GetRenderSolids())
        {
            if (!m_doc->IsRenderSolidVisible(rs))
                continue;
            float boxT = 0.0f;
            if (!RayBox(ro, rd, rs.mins, rs.maxs, boxT))
                continue;
            for (const auto& face : rs.faces)
            {
                for (size_t i = 1; i + 1 < face.vertices.size(); ++i)
                {
                    float t = 0.0f;
                    if (RayTriangle(ro, rd, face.vertices[0], face.vertices[i], face.vertices[i + 1], t) && t < bestT)
                    {
                        bestT = t;
                        if (tool == EditorTool::FaceEdit)
                        {
                            bestFace = FaceRef{rs.id, rs.entityId, face.sourceFaceIndex, true};
                        }
                        else if (rs.entityId != 0)
                        {
                            bestEnt = rs.entityId;
                            bestSolid = 0;
                        }
                        else
                        {
                            bestSolid = rs.id;
                            bestEnt = 0;
                        }
                    }
                }
            }
        }

        if (tool == EditorTool::FaceEdit)
        {
            if (bestFace.valid)
            {
                if (ctrl)
                    m_doc->ToggleFaceSelection(bestFace);
                else
                    m_doc->SetFaceSelection({bestFace});
                m_doc->SetSelectedFace(bestFace);
                if (const auto* f = m_doc->GetMutableFace(bestFace))
                    m_doc->SetActiveMaterial(f->material);
            }
            else if (!ctrl)
            {
                m_doc->SetFaceSelection({});
            }
            return;
        }

        if (bestEnt)
            if (ctrl)
                m_doc->ToggleEntitySelection(bestEnt);
            else
                m_doc->SelectSingleEntity(bestEnt);
        else if (bestSolid)
            if (ctrl)
                m_doc->ToggleSolidSelection(bestSolid);
            else
                m_doc->SelectSingleSolid(bestSolid);
        else if (!ctrl)
            m_doc->ClearSelection();
    }

} // namespace Editor
