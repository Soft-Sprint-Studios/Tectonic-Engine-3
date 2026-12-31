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
#include "document.h"
#include "commands.h"
#include "displacement_sew.h"
#include <QMessageBox>
#include <QWidget>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <unordered_map>
#include <QStringList>

namespace Editor
{
    void Document::MakeHollow(float wallThickness)
    {
        if ((m_selectedSolids.empty() && m_selectedEntities.empty()) || std::abs(wallThickness) < 0.01f)
            return;

        std::vector<MapFormat::MapSolid> oldWorld, newWorld;
        std::vector<MapFormat::MapEntity> oldEntities, newEntities;
        uint32_t nextId = AllocateNextId();
        uint32_t nextGroupId = AllocateNextGroupId();

        auto hollowSolid = [&](const MapFormat::MapSolid& s, std::vector<MapFormat::MapSolid>& walls)
        {
            walls = MakeHollowSolids(nextId, s, wallThickness);
            if (walls.empty())
                return false;
            if (s.groupId == 0)
            {
                const uint32_t groupId = nextGroupId++;
                for (auto& wall : walls)
                    wall.groupId = groupId;
            }
            return true;
        };

        for (const auto& s : m_map.worldSolids)
        {
            if (!m_selectedSolids.count(s.id))
                continue;
            std::vector<MapFormat::MapSolid> walls;
            if (!hollowSolid(s, walls))
                continue;
            oldWorld.push_back(s);
            for (auto& wall : walls)
                newWorld.push_back(std::move(wall));
        }

        for (const auto& e : m_map.entities)
        {
            if (!m_selectedEntities.count(e.id) || e.solids.empty())
                continue;
            MapFormat::MapEntity mod = e;
            std::vector<MapFormat::MapSolid> newSolids;
            bool changed = false;
            for (const auto& s : e.solids)
            {
                std::vector<MapFormat::MapSolid> walls;
                if (!hollowSolid(s, walls))
                {
                    newSolids.push_back(s);
                    continue;
                }
                changed = true;
                for (auto& wall : walls)
                    newSolids.push_back(std::move(wall));
            }
            if (!changed)
                continue;
            mod.solids = std::move(newSolids);
            oldEntities.push_back(e);
            newEntities.push_back(std::move(mod));
        }

        if (!oldWorld.empty() || !oldEntities.empty())
        {
            m_undoStack.push(new ReplaceBrushesCommand(this, "Make Hollow", std::move(oldWorld), std::move(newWorld),
                                                       std::move(oldEntities), std::move(newEntities), true));
        }
    }

    bool Document::BeginCarve()
    {
        std::vector<uint32_t> ids;
        for (const uint32_t id : m_selectedSolids)
            ids.push_back(id);
        for (const auto& e : m_map.entities)
        {
            if (!m_selectedEntities.count(e.id))
                continue;
            for (const auto& s : e.solids)
                ids.push_back(s.id);
        }
        if (ids.empty())
            return false;
        for (const uint32_t id : ids)
        {
            const MapFormat::MapSolid* s = FindSolid(id);
            if (!s || s->faces.size() < 4)
                return false;
            for (const auto& f : s->faces)
                if (f.hasDisplacement)
                    return false;
        }
        m_carveCutterIds = std::move(ids);
        emit CarveModeChanged();
        return true;
    }

    void Document::CancelCarve()
    {
        if (m_carveCutterIds.empty())
            return;
        m_carveCutterIds.clear();
        emit CarveModeChanged();
    }

    void Document::CarveClickedSolid(uint32_t targetId)
    {
        if (m_carveCutterIds.empty() || targetId == 0)
            return;

        std::vector<MapFormat::MapSolid> cutters;
        for (const uint32_t id : m_carveCutterIds)
        {
            if (id == targetId)
                continue;
            const MapFormat::MapSolid* s = FindSolid(id);
            if (!s)
            {
                CancelCarve();
                return;
            }
            cutters.push_back(*s);
        }
        if (cutters.empty())
            return;

        MapFormat::MapSolid* target = nullptr;
        MapFormat::MapEntity* owner = nullptr;
        for (auto& s : m_map.worldSolids)
        {
            if (s.id == targetId)
            {
                target = &s;
                break;
            }
        }
        if (!target)
        {
            for (auto& e : m_map.entities)
            {
                for (auto& s : e.solids)
                {
                    if (s.id == targetId)
                    {
                        target = &s;
                        owner = &e;
                        break;
                    }
                }
                if (target)
                    break;
            }
        }
        if (!target)
            return;

        uint32_t nextId = AllocateNextId();
        std::vector<MapFormat::MapSolid> pieces;
        pieces.push_back(*target);
        for (const auto& cutter : cutters)
        {
            std::vector<MapFormat::MapSolid> next;
            for (const auto& piece : pieces)
            {
                std::vector<MapFormat::MapSolid> result;
                if (!CarveSolids(nextId, piece, cutter, result))
                {
                    next.push_back(piece);
                    continue;
                }
                for (auto& p : result)
                    next.push_back(std::move(p));
            }
            pieces = std::move(next);
            if (pieces.empty())
                break;
        }

        if (pieces.size() == 1 && pieces[0].id == target->id)
            return;

        std::vector<MapFormat::MapSolid> oldWorld, newWorld;
        std::vector<MapFormat::MapEntity> oldEntities, newEntities;
        if (owner)
        {
            MapFormat::MapEntity mod = *owner;
            const auto it = std::find_if(mod.solids.begin(), mod.solids.end(), [&](const auto& s) { return s.id == targetId; });
            mod.solids.erase(it);
            for (auto& p : pieces)
                mod.solids.push_back(std::move(p));
            oldEntities.push_back(*owner);
            newEntities.push_back(std::move(mod));
        }
        else
        {
            oldWorld.push_back(*target);
            for (auto& p : pieces)
                newWorld.push_back(std::move(p));
        }

        m_undoStack.push(new ReplaceBrushesCommand(this, "Carve", std::move(oldWorld), std::move(newWorld), std::move(oldEntities),
                                                   std::move(newEntities), false));
        emit CarveModeChanged();
    }

    void Document::TieSelectionToEntity(const std::string& className)
    {
        if (m_selectedSolids.empty())
            return;

        std::vector<MapFormat::MapSolid> tied;
        glm::vec3 bMin(1e10f), bMax(-1e10f);
        for (const auto& s : m_map.worldSolids)
        {
            if (m_selectedSolids.count(s.id))
            {
                RenderSolid rs = BuildRenderSolid(s, 0);
                bMin = glm::min(bMin, rs.mins);
                bMax = glm::max(bMax, rs.maxs);
                tied.push_back(s);
            }
        }
        if (tied.empty())
            return;

        MapFormat::MapEntity ent;
        ent.id = AllocateNextId();
        ent.className = className;
        ent.origin = (bMin + bMax) * 0.5f;
        ent.solids = tied;
        if (const auto* def = m_entityDefs.Find(className))
            for (const auto& kd : def->keys)
                ent.keyvalues[kd.name] = kd.defaultValue;

        m_undoStack.push(new TieToEntityCommand(this, std::move(tied), std::move(ent)));
    }

    void Document::MoveSelectedEntitiesToWorld()
    {
        std::vector<MapFormat::MapEntity> brushEnts;
        for (const auto& e : m_map.entities)
            if (m_selectedEntities.count(e.id) && !e.solids.empty())
                brushEnts.push_back(e);
        if (!brushEnts.empty())
            m_undoStack.push(new MoveToWorldCommand(this, std::move(brushEnts)));
    }

    void Document::PlaceEntityAt(const glm::vec3& pos)
    {
        MapFormat::MapEntity ent;
        ent.id = AllocateNextId();
        ent.className = m_activeEntityClass;
        ent.origin = SnapVec3(pos, m_gridSize);
        if (const auto* def = m_entityDefs.Find(m_activeEntityClass))
            for (const auto& kd : def->keys)
                ent.keyvalues[kd.name] = kd.defaultValue;
        m_undoStack.push(new AddObjectsCommand(this, "Place Entity", {}, {ent}));
    }

    void Document::PlaceDecalAt(const glm::vec3& pos)
    {
        MapFormat::MapEntity ent;
        ent.id = AllocateNextId();
        ent.className = "info_decal";
        ent.origin = pos;
        ent.keyvalues["texture"] = m_activeMaterial;
        ent.keyvalues["scale"] = "1.0";
        m_undoStack.push(new AddObjectsCommand(this, "Place Decal", {}, {ent}));
    }

    void Document::CommitNewPrimitive(const glm::vec3& mins, const glm::vec3& maxs, const ArchParams* arch, const TorusParams* torus)
    {
        glm::vec3 bMin = glm::min(mins, maxs);
        glm::vec3 bMax = glm::max(mins, maxs);
        if (glm::length(bMax - bMin) < 0.05f)
            return;

        uint32_t nextId = AllocateNextId();
        std::vector<MapFormat::MapSolid> created;

        switch (m_activePrimitive)
        {
        case BrushPrimitive::Block:
            created.push_back(MakeBoxSolid(nextId, bMin, bMax, m_activeMaterial));
            break;
        case BrushPrimitive::Cylinder:
            created.push_back(MakeCylinderSolid(nextId, bMin, bMax, m_primitiveSides, m_activeMaterial));
            break;
        case BrushPrimitive::Wedge:
            created.push_back(MakeWedgeSolid(nextId, bMin, bMax, m_activeMaterial));
            break;
        case BrushPrimitive::Spike:
            created.push_back(MakeSpikeSolid(nextId, bMin, bMax, m_primitiveSides, m_activeMaterial));
            break;
        case BrushPrimitive::Sphere:
            created.push_back(MakeSphereSolid(nextId, bMin, bMax, m_primitiveSides, m_activeMaterial));
            break;
        case BrushPrimitive::Arch:
            created = MakeArchSolids(nextId, bMin, bMax, arch ? *arch : ArchParams{}, m_activeMaterial);
            break;
        case BrushPrimitive::Torus:
            created = MakeTorusSolids(nextId, bMin, bMax, torus ? *torus : TorusParams{}, m_activeMaterial);
            break;
        }

        if (!created.empty())
        {
            if (m_activePrimitive == BrushPrimitive::Arch || m_activePrimitive == BrushPrimitive::Torus)
            {
                const uint32_t groupId = AllocateNextGroupId();
                for (auto& s : created)
                    s.groupId = groupId;
            }
            m_undoStack.push(new AddObjectsCommand(this, "Create Brush", std::move(created), {}));
        }
    }

    void Document::SetPendingBox(const glm::vec3& mins, const glm::vec3& maxs)
    {
        ClearPrimitivePreview();
        m_pendingMin = glm::min(mins, maxs);
        m_pendingMax = glm::max(mins, maxs);
        m_hasPendingBox = true;
        emit PendingBoxChanged();
    }

    void Document::ClearPendingBox()
    {
        ClearPrimitivePreview();
        if (m_hasPendingBox)
        {
            m_hasPendingBox = false;
            emit PendingBoxChanged();
        }
    }

    void Document::SetPrimitivePreview(std::vector<MapFormat::MapSolid> solids)
    {
        m_primitivePreviewSolids = std::move(solids);
        emit PrimitivePreviewChanged();
    }

    void Document::ClearPrimitivePreview()
    {
        if (m_primitivePreviewSolids.empty())
            return;
        m_primitivePreviewSolids.clear();
        emit PrimitivePreviewChanged();
    }

    void Document::SetClipLine(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& planeNormal)
    {
        m_clipP0 = p0;
        m_clipP1 = p1;
        m_clipNormal = (glm::length(planeNormal) > 1e-5f) ? glm::normalize(planeNormal) : glm::vec3(1.0f, 0.0f, 0.0f);
        m_hasClipLine = true;
        emit ClipLineChanged();
    }

    void Document::ClearClipLine()
    {
        if (m_hasClipLine)
        {
            m_hasClipLine = false;
            emit ClipLineChanged();
        }
    }

    void Document::CycleClipMode()
    {
        m_clipKeep = static_cast<ClipKeepMode>((static_cast<int>(m_clipKeep) + 1) % 3);
        emit ClipLineChanged();
    }

    void Document::CommitClip()
    {
        bool hasEntitySolids = false;
        for (const auto& e : m_map.entities)
        {
            if (m_selectedEntities.count(e.id) && !e.solids.empty())
            {
                hasEntitySolids = true;
                break;
            }
        }
        if (!m_hasClipLine || (m_selectedSolids.empty() && !hasEntitySolids) || glm::distance(m_clipP0, m_clipP1) < 1e-4f)
            return;

        float dist = glm::dot(m_clipNormal, m_clipP0);
        uint32_t nextId = AllocateNextId();
        std::vector<MapFormat::MapSolid> oldSolids, newSolids;

        for (const auto& s : m_map.worldSolids)
        {
            if (!m_selectedSolids.count(s.id))
                continue;

            MapFormat::MapSolid frontS, backS;
            ClipSolidByPlane(s, m_clipNormal, dist, m_activeMaterial, nextId, nextId + 1,
                             (m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Front) ? &frontS : nullptr,
                             (m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Back) ? &backS : nullptr);

            bool produced = false;
            if ((m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Front) && !frontS.faces.empty())
            {
                frontS.id = nextId++;
                newSolids.push_back(std::move(frontS));
                produced = true;
            }
            if ((m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Back) && !backS.faces.empty())
            {
                backS.id = nextId++;
                newSolids.push_back(std::move(backS));
                produced = true;
            }
            if (produced)
                oldSolids.push_back(s);
        }

        for (const auto& e : m_map.entities)
        {
            if (!m_selectedEntities.count(e.id) || e.solids.empty())
                continue;
            std::vector<MapFormat::MapSolid> frontSolids, backSolids;
            for (const auto& s : e.solids)
            {
                MapFormat::MapSolid frontS, backS;
                ClipSolidByPlane(s, m_clipNormal, dist, m_activeMaterial, nextId, nextId + 1,
                                 (m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Front) ? &frontS : nullptr,
                                 (m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Back) ? &backS : nullptr);
                bool producedSolid = false;
                if ((m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Front) && !frontS.faces.empty())
                {
                    frontS.id = nextId++;
                    frontSolids.push_back(std::move(frontS));
                    producedSolid = true;
                }
                if ((m_clipKeep == ClipKeepMode::Both || m_clipKeep == ClipKeepMode::Back) && !backS.faces.empty())
                {
                    backS.id = nextId++;
                    backSolids.push_back(std::move(backS));
                    producedSolid = true;
                }
                if (!producedSolid)
                {
                    if (m_clipKeep == ClipKeepMode::Back)
                        backSolids.push_back(s);
                    else
                        frontSolids.push_back(s);
                }
            }
            std::vector<MapFormat::MapEntity> result;
            if (m_clipKeep != ClipKeepMode::Back && !frontSolids.empty())
            {
                MapFormat::MapEntity frontEnt = e;
                frontEnt.id = nextId++;
                frontEnt.solids = std::move(frontSolids);
                result.push_back(std::move(frontEnt));
            }
            if (m_clipKeep != ClipKeepMode::Front && !backSolids.empty())
            {
                MapFormat::MapEntity backEnt = e;
                backEnt.id = nextId++;
                backEnt.solids = std::move(backSolids);
                result.push_back(std::move(backEnt));
            }
            if (result.empty())
                continue;
            m_undoStack.push(new ReplaceEntityCommand(this, e, std::move(result)));
        }

        ClearClipLine();
        if (!oldSolids.empty())
            m_undoStack.push(new ReplaceSolidsCommand(this, "Clip Brush", std::move(oldSolids), std::move(newSolids)));
    }

    bool Document::TryMergeVertex(uint32_t solidId, const glm::vec3& origPos, const glm::vec3& dropPos,
                                  const std::vector<MapFormat::MapSolid>& beforeSolids,
                                  const std::vector<MapFormat::MapEntity>& beforeEntities)
    {
        constexpr float snapEps = 0.05f;
        if (glm::length(dropPos - origPos) <= 1e-3f)
            return false;

        const MapFormat::MapSolid* before = nullptr;
        for (const auto& b : beforeSolids)
        {
            if (b.id == solidId)
            {
                before = &b;
                break;
            }
        }
        if (!before)
            return false;

        bool candidate = false;
        for (const auto& f : before->faces)
        {
            for (const auto& v : f.vertices)
            {
                if (glm::length(v - dropPos) < snapEps && glm::length(v - origPos) >= snapEps)
                {
                    candidate = true;
                    break;
                }
            }
            if (candidate)
                break;
        }
        if (!candidate)
            return false;

        auto answer = QMessageBox::question(qobject_cast<QWidget*>(parent()), "Merge Vertices", "Merge vertices?",
                                            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (answer == QMessageBox::No)
        {
            if (auto* dst = FindSolidMutable(solidId))
                *dst = *before;
            NotifyGeometryUpdated();
            return true;
        }

        MapFormat::MapSolid beforeSolid = *before;
        uint32_t ownerEnt = FindSolidEntityId(solidId);
        MapFormat::MapEntity beforeEntity;
        if (ownerEnt != 0)
        {
            for (const auto& e : m_map.entities)
            {
                if (e.id == ownerEnt)
                {
                    beforeEntity = e;
                    break;
                }
            }
        }

        MapFormat::MapSolid* solid = FindSolidMutable(solidId);
        if (!solid)
            return true;
        for (auto& f : solid->faces)
        {
            for (auto& v : f.vertices)
                if (glm::length(v - dropPos) < snapEps)
                    v = dropPos;
        }
        std::vector<size_t> toRemove;
        for (size_t fi = 0; fi < solid->faces.size(); ++fi)
        {
            auto& f = solid->faces[fi];
            if (f.vertices.size() < 3)
                continue;
            std::vector<glm::vec3> cleaned;
            for (const auto& v : f.vertices)
            {
                bool dup = false;
                for (const auto& c : cleaned)
                {
                    if (glm::length(v - c) < 1e-3f)
                    {
                        dup = true;
                        break;
                    }
                }
                if (!dup)
                    cleaned.push_back(v);
            }
            f.vertices = std::move(cleaned);
            if (f.vertices.size() < 3)
                toRemove.push_back(fi);
        }
        for (size_t i = toRemove.size(); i-- > 0;)
            solid->faces.erase(solid->faces.begin() + toRemove[i]);
        RecomputeSolidPlanes(*solid);
        bool valid = solid->faces.size() >= 4;

        if (ownerEnt == 0)
        {
            if (valid)
            {
                MapFormat::MapSolid afterSolid = *solid;
                m_undoStack.push(new ReplaceSolidsCommand(this, "Merge Vertices", {beforeSolid}, {afterSolid}));
            }
            else
            {
                m_undoStack.push(new ReplaceSolidsCommand(this, "Merge Vertices", {beforeSolid}, {}));
            }
        }
        else
        {
            MapFormat::MapEntity afterEntity = beforeEntity;
            if (valid)
            {
                for (auto& s : afterEntity.solids)
                {
                    if (s.id == solidId)
                    {
                        s = *solid;
                        break;
                    }
                }
                m_undoStack.push(new ReplaceEntityCommand(this, beforeEntity, {afterEntity}));
            }
            else
            {
                afterEntity.solids.erase(
                    std::remove_if(afterEntity.solids.begin(), afterEntity.solids.end(), [&](const auto& s) { return s.id == solidId; }),
                    afterEntity.solids.end());
                if (afterEntity.solids.empty())
                    m_undoStack.push(new ReplaceEntityCommand(this, beforeEntity, {}));
                else
                    m_undoStack.push(new ReplaceEntityCommand(this, beforeEntity, {afterEntity}));
            }
        }
        NotifyGeometryUpdated();
        return true;
    }

    void Document::AddPolygonPoint(const glm::vec3& pt, const glm::vec3& normal)
    {
        if (m_polyPoints.empty() && glm::length(normal) > 1e-4f)
            m_polyNormal = glm::normalize(normal);
        m_polyPoints.push_back(pt);
        emit PolygonChanged();
    }

    void Document::PopPolygonPoint()
    {
        if (!m_polyPoints.empty())
        {
            m_polyPoints.pop_back();
            emit PolygonChanged();
        }
    }

    void Document::ClearPolygonPoints()
    {
        if (!m_polyPoints.empty())
        {
            m_polyPoints.clear();
            emit PolygonChanged();
        }
    }

    void Document::CommitPolygon(float height)
    {
        if (m_polyPoints.size() < 3)
            return;

        const glm::vec3 polygonNormal = glm::normalize(m_polyNormal);
        int polygonWinding = 0;
        bool valid = true;

        for (size_t i = 0; i < m_polyPoints.size(); ++i)
        {
            const glm::vec3& a = m_polyPoints[(i + m_polyPoints.size() - 1) % m_polyPoints.size()];
            const glm::vec3& b = m_polyPoints[i];
            const glm::vec3& c = m_polyPoints[(i + 1) % m_polyPoints.size()];
            const float turn = glm::dot(glm::cross(b - a, c - b), polygonNormal);
            if (std::abs(turn) < 1e-6f)
                continue;

            const int winding = turn > 0.0f ? 1 : -1;
            if (polygonWinding == 0)
            {
                polygonWinding = winding;
            }
            else if (winding == -polygonWinding)
            {
                valid = false;
                break;
            }
        }

        if (!valid || polygonWinding == 0)
        {
            QMessageBox::warning(qobject_cast<QWidget*>(parent()), "Invalid Polygon", "Polygon outlines must be convex and have area.");
            ClearPolygonPoints();
            SetActiveTool(EditorTool::Select);
            return;
        }

        MapFormat::MapSolid s = MakeExtrudedPolygonSolid(AllocateNextId(), m_polyPoints, m_polyNormal, height, m_activeMaterial);
        ClearPolygonPoints();
        if (s.faces.size() >= 4)
        {
            m_undoStack.push(new AddObjectsCommand(this, "Create Polygon Brush", {s}, {}));
            SetActiveTool(EditorTool::Select);
        }
    }

    MapFormat::MapEntity Document::MakeSprinkleEntity(const glm::vec3& pos) const
    {
        MapFormat::MapEntity ent;
        ent.origin = pos;

        auto rand01 = []() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); };
        if (m_sprinkleRandomYaw)
            ent.angles.y = rand01() * 360.0f;

        if (const auto* preset = m_sprinkleDefs.Find(m_sprinkleType); preset && !preset->items.empty())
        {
            float totalW = 0.0f;
            for (const auto& it : preset->items)
                totalW += std::max(0.001f, it.weight);
            float pick = rand01() * totalW;
            const SprinkleItemDef* chosen = &preset->items.front();
            for (const auto& it : preset->items)
            {
                pick -= std::max(0.001f, it.weight);
                if (pick <= 0.0f)
                {
                    chosen = &it;
                    break;
                }
            }
            ent.className = chosen->className;
            if (const auto* def = m_entityDefs.Find(ent.className))
                for (const auto& kd : def->keys)
                    ent.keyvalues[kd.name] = kd.defaultValue;
            for (const auto& [k, v] : chosen->extraKeys)
                ent.keyvalues[k] = v;

            if (!chosen->model.empty())
                ent.keyvalues["model"] = chosen->model;
            float mn = std::min(chosen->scaleMin, chosen->scaleMax);
            float mx = std::max(chosen->scaleMin, chosen->scaleMax);
            float sc = mn + (mx - mn) * rand01();
            if (ent.className == "env_model" || ent.className == "env_model_animated")
                ent.keyvalues["scale"] = std::to_string(sc);
            return ent;
        }

        ent.className = m_activeEntityClass;
        if (const auto* def = m_entityDefs.Find(m_activeEntityClass))
            for (const auto& kd : def->keys)
                ent.keyvalues[kd.name] = kd.defaultValue;
        return ent;
    }
} // namespace Editor
