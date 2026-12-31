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
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <QStringList>

namespace Editor
{
    namespace
    {
        QString AutoCategoryForEntity(const MapFormat::MapEntity& e)
        {
            if (!e.solids.empty())
            {
                if (e.className.rfind("trigger_", 0) == 0)
                    return "Triggers";
                return "Brush Entities";
            }
            if (e.className.rfind("light", 0) == 0)
                return "Lights";
            if (e.className == "env_model" || e.className == "env_model_animated")
                return "Models";
            return "Point Entities";
        }
    } // namespace

    void Document::SetSelection(const std::set<uint32_t>& solids, const std::set<uint32_t>& entities)
    {
        m_selectedCordonId = 0;
        std::set<uint32_t> expandedSolids = solids;
        std::set<uint32_t> expandedEntities = entities;
        ExpandGroupSelection(expandedSolids, expandedEntities);
        m_selectedSolids = expandedSolids;
        m_selectedEntities = expandedEntities;
        emit SelectionChanged();
    }

    void Document::BeginSelectionDrag(const glm::vec3& min, const glm::vec3& max, bool additive)
    {
        m_selectionDragMin = glm::min(min, max);
        m_selectionDragMax = glm::max(min, max);
        m_selectionDragAdditive = additive;
        m_hasSelectionDrag = true;
        emit SelectionDragChanged();
    }

    void Document::UpdateSelectionDrag(const glm::vec3& min, const glm::vec3& max)
    {
        if (!m_hasSelectionDrag)
            return;
        m_selectionDragMin = glm::min(min, max);
        m_selectionDragMax = glm::max(min, max);
        emit SelectionDragChanged();
    }

    void Document::CancelSelectionDrag()
    {
        if (!m_hasSelectionDrag)
            return;
        m_hasSelectionDrag = false;
        emit SelectionDragChanged();
    }

    void Document::CommitSelectionDrag()
    {
        if (!m_hasSelectionDrag)
            return;

        std::set<uint32_t> solids = m_selectionDragAdditive ? m_selectedSolids : std::set<uint32_t>{};
        std::set<uint32_t> entities = m_selectionDragAdditive ? m_selectedEntities : std::set<uint32_t>{};
        auto intersects = [&](const glm::vec3& mn, const glm::vec3& mx)
        {
            return mn.x <= m_selectionDragMax.x && mx.x >= m_selectionDragMin.x && mn.y <= m_selectionDragMax.y &&
                   mx.y >= m_selectionDragMin.y && mn.z <= m_selectionDragMax.z && mx.z >= m_selectionDragMin.z;
        };

        for (const auto& rs : m_renderSolids)
        {
            if (!IsRenderSolidVisible(rs) || !intersects(rs.mins, rs.maxs))
                continue;
            if (rs.entityId != 0)
                entities.insert(rs.entityId);
            else
                solids.insert(rs.id);
        }
        for (const auto& e : m_map.entities)
        {
            if (!e.solids.empty() || !IsEntityVisible(e))
                continue;
            glm::vec3 emn, emx;
            GetEntityWorldBounds(e, emn, emx);
            if (intersects(emn, emx))
                entities.insert(e.id);
        }

        m_hasSelectionDrag = false;
        SetSelection(solids, entities);
        emit SelectionDragChanged();
    }

    void Document::ClearSelection()
    {
        m_selectedCordonId = 0;
        m_selectedSolids.clear();
        m_selectedEntities.clear();
        m_selectedFace = FaceRef{};
        m_handleMode2D = HandleMode2D::Resize;
        m_gizmoMode = GizmoMode::Move;
        emit GizmoModeChanged(m_gizmoMode);
        emit SelectionChanged();
        emit FaceSelectionChanged();
    }

    void Document::SelectSingleSolid(uint32_t id)
    {
        m_handleMode2D = HandleMode2D::Resize;
        m_gizmoMode = GizmoMode::Move;
        emit GizmoModeChanged(m_gizmoMode);
        SetSelection({id}, {});
    }

    void Document::ToggleSolidSelection(uint32_t id)
    {
        ToggleGroupSelection(id, 0);
    }

    void Document::SelectSingleEntity(uint32_t id)
    {
        m_handleMode2D = HandleMode2D::Resize;
        m_gizmoMode = GizmoMode::Move;
        emit GizmoModeChanged(m_gizmoMode);
        SetSelection({}, {id});
    }

    void Document::ToggleEntitySelection(uint32_t id)
    {
        ToggleGroupSelection(0, id);
    }

    void Document::SetSelectedFace(const FaceRef& ref)
    {
        m_selectedFace = ref;
        emit FaceSelectionChanged();
    }

    MapFormat::MapFace* Document::GetMutableFace(const FaceRef& ref)
    {
        if (!ref.valid)
            return nullptr;
        if (ref.entityId == 0)
        {
            for (auto& s : m_map.worldSolids)
                if (s.id == ref.solidId && ref.faceIndex < s.faces.size())
                    return &s.faces[ref.faceIndex];
        }
        else
        {
            for (auto& e : m_map.entities)
            {
                if (e.id == ref.entityId)
                {
                    for (auto& s : e.solids)
                        if (s.id == ref.solidId && ref.faceIndex < s.faces.size())
                            return &s.faces[ref.faceIndex];
                }
            }
        }
        return nullptr;
    }

    const MapFormat::MapSolid* Document::FindSolid(uint32_t id) const
    {
        for (const auto& s : m_map.worldSolids)
            if (s.id == id)
                return &s;
        for (const auto& e : m_map.entities)
        {
            for (const auto& s : e.solids)
                if (s.id == id)
                    return &s;
        }
        return nullptr;
    }

    MapFormat::MapSolid* Document::FindSolidMutable(uint32_t id)
    {
        for (auto& s : m_map.worldSolids)
            if (s.id == id)
                return &s;
        for (auto& e : m_map.entities)
        {
            for (auto& s : e.solids)
                if (s.id == id)
                    return &s;
        }
        return nullptr;
    }

    uint32_t Document::FindSolidEntityId(uint32_t id) const
    {
        for (const auto& e : m_map.entities)
        {
            for (const auto& s : e.solids)
                if (s.id == id)
                    return e.id;
        }
        return 0;
    }

    void Document::SetFaceSelection(const std::vector<FaceRef>& faces)
    {
        m_selectedFaces = faces;
        emit FaceSelectionChanged();
    }

    void Document::ToggleFaceSelection(const FaceRef& ref)
    {
        if (!ref.valid)
            return;
        for (auto it = m_selectedFaces.begin(); it != m_selectedFaces.end(); ++it)
        {
            if (it->solidId == ref.solidId && it->entityId == ref.entityId && it->faceIndex == ref.faceIndex)
            {
                m_selectedFaces.erase(it);
                emit FaceSelectionChanged();
                return;
            }
        }
        m_selectedFaces.push_back(ref);
        emit FaceSelectionChanged();
    }

    bool Document::IsSolidVisible(const MapFormat::MapSolid& s) const
    {
        if (m_hiddenAutoVisgroups.count("World Geometry"))
            return false;
        if (s.visgroupId != 0)
        {
            for (const auto& vg : m_map.visgroups)
                if (vg.id == s.visgroupId && !vg.visible)
                    return false;
        }
        return true;
    }

    bool Document::IsEntityVisible(const MapFormat::MapEntity& e) const
    {
        if (m_hiddenAutoVisgroups.count(AutoCategoryForEntity(e)))
            return false;
        if (e.visgroupId != 0)
        {
            for (const auto& vg : m_map.visgroups)
                if (vg.id == e.visgroupId && !vg.visible)
                    return false;
        }
        return true;
    }

    bool Document::IsRenderSolidVisible(const RenderSolid& rs) const
    {
        if (rs.entityId == 0)
        {
            for (const auto& s : m_map.worldSolids)
                if (s.id == rs.id)
                    return IsSolidVisible(s);
            return true;
        }
        for (const auto& e : m_map.entities)
            if (e.id == rs.entityId)
                return IsEntityVisible(e);
        return true;
    }

    namespace
    {
        std::string CordonKey(uint32_t id)
        {
            return "cordon_" + std::to_string(id);
        }

        std::string FormatCordon(const EditorCordon& c)
        {
            auto fmt = [](float v) { return QString::number(v, 'g', 9).toStdString(); };
            return fmt(c.mins.x) + " " + fmt(c.mins.y) + " " + fmt(c.mins.z) + " " + fmt(c.maxs.x) + " " + fmt(c.maxs.y) + " " +
                   fmt(c.maxs.z) + (c.active ? " 1" : " 0");
        }

        bool ParseCordon(const std::string& value, EditorCordon& out)
        {
            const QStringList parts = QString::fromStdString(value).split(' ', Qt::SkipEmptyParts);
            if (parts.size() != 7)
                return false;
            float v[6];
            for (int i = 0; i < 6; ++i)
            {
                bool ok = false;
                v[i] = parts[i].toFloat(&ok);
                if (!ok)
                    return false;
            }
            bool ok = false;
            const int active = parts[6].toInt(&ok);
            if (!ok)
                return false;
            out.mins = glm::vec3(v[0], v[1], v[2]);
            out.maxs = glm::vec3(v[3], v[4], v[5]);
            out.active = active != 0;
            return true;
        }

        bool FindCordon(const MapFormat::MapFile& map, uint32_t id, EditorCordon& out)
        {
            const auto it = map.properties.find(CordonKey(id));
            if (it == map.properties.end() || !ParseCordon(it->second, out))
                return false;
            out.id = id;
            return true;
        }

        void StoreCordon(MapFormat::MapFile& map, const EditorCordon& c)
        {
            map.properties[CordonKey(c.id)] = FormatCordon(c);
        }
    } // namespace

    std::vector<EditorCordon> Document::GetCordons() const
    {
        std::vector<EditorCordon> result;
        for (const auto& [key, value] : m_map.properties)
        {
            if (key.rfind("cordon_", 0) != 0)
                continue;
            EditorCordon c;
            try
            {
                c.id = static_cast<uint32_t>(std::stoul(key.substr(7)));
            }
            catch (...)
            {
                continue;
            }
            if (c.id != 0 && ParseCordon(value, c))
                result.push_back(c);
        }
        std::sort(result.begin(), result.end(), [](const EditorCordon& a, const EditorCordon& b) { return a.id < b.id; });
        return result;
    }

    uint32_t Document::GetSelectedCordonId() const
    {
        if (m_selectedCordonId != 0 && m_map.properties.find(CordonKey(m_selectedCordonId)) != m_map.properties.end())
            return m_selectedCordonId;
        return 0;
    }

    void Document::SetSelectedCordon(uint32_t id)
    {
        m_selectedSolids.clear();
        m_selectedEntities.clear();
        m_selectedFace = FaceRef{};
        m_selectedFaces.clear();
        m_selectedCordonId = id;
        m_handleMode2D = HandleMode2D::Resize;
        m_gizmoMode = GizmoMode::Move;
        emit HandleMode2DChanged(m_handleMode2D);
        emit GizmoModeChanged(m_gizmoMode);
        emit SelectionChanged();
        emit FaceSelectionChanged();
    }

    uint32_t Document::CreateCordon(const glm::vec3& mins, const glm::vec3& maxs)
    {
        uint32_t id = 1;
        for (const auto& c : GetCordons())
            id = std::max(id, c.id + 1);
        EditorCordon c;
        c.id = id;
        c.mins = glm::min(mins, maxs);
        c.maxs = glm::max(mins, maxs);
        for (int i = 0; i < 3; ++i)
            if (c.maxs[i] <= c.mins[i])
                c.maxs[i] = c.mins[i] + 1.0f;
        StoreCordon(m_map, c);
        m_selectedCordonId = id;
        m_dirty = true;
        emit SelectionChanged();
        emit VisgroupsChanged();
        emit DocumentChanged();
        return id;
    }

    void Document::DeleteCordon(uint32_t id)
    {
        m_map.properties.erase(CordonKey(id));
        if (m_selectedCordonId == id)
            m_selectedCordonId = 0;
        m_dirty = true;
        emit SelectionChanged();
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    void Document::SetCordonActive(uint32_t id, bool active)
    {
        EditorCordon c;
        if (!FindCordon(m_map, id, c))
            return;
        c.active = active;
        StoreCordon(m_map, c);
        m_dirty = true;
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    void Document::SetCordonBounds(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs)
    {
        EditorCordon c;
        if (!FindCordon(m_map, id, c))
            return;
        c.mins = glm::min(mins, maxs);
        c.maxs = glm::max(mins, maxs);
        StoreCordon(m_map, c);
        m_dirty = true;
        emit DocumentChanged();
    }

    uint32_t Document::CreateVisgroup(const std::string& name)
    {
        uint32_t maxId = 0;
        for (const auto& vg : m_map.visgroups)
            maxId = std::max(maxId, vg.id);
        MapFormat::MapVisgroup vg;
        vg.id = maxId + 1;
        vg.name = name;
        vg.visible = true;
        m_map.visgroups.push_back(std::move(vg));
        m_dirty = true;
        emit VisgroupsChanged();
        emit DocumentChanged();
        return maxId + 1;
    }

    void Document::DeleteVisgroup(uint32_t id)
    {
        for (auto& s : m_map.worldSolids)
            if (s.visgroupId == id)
                s.visgroupId = 0;
        for (auto& e : m_map.entities)
        {
            if (e.visgroupId == id)
                e.visgroupId = 0;
            for (auto& s : e.solids)
                if (s.visgroupId == id)
                    s.visgroupId = 0;
        }
        m_map.visgroups.erase(std::remove_if(m_map.visgroups.begin(), m_map.visgroups.end(), [&](const auto& vg) { return vg.id == id; }),
                              m_map.visgroups.end());
        m_dirty = true;
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    void Document::SetEntityVisgroup(uint32_t entityId, uint32_t visgroupId)
    {
        for (auto& e : m_map.entities)
        {
            if (e.id == entityId)
            {
                e.visgroupId = visgroupId;
                m_dirty = true;
                emit VisgroupsChanged();
                emit DocumentChanged();
                return;
            }
        }
    }

    void Document::SetSolidVisgroup(uint32_t solidId, uint32_t visgroupId)
    {
        for (auto& s : m_map.worldSolids)
        {
            if (s.id == solidId)
            {
                s.visgroupId = visgroupId;
                m_dirty = true;
                emit VisgroupsChanged();
                emit DocumentChanged();
                return;
            }
        }
        for (auto& e : m_map.entities)
        {
            for (auto& s : e.solids)
            {
                if (s.id == solidId)
                {
                    s.visgroupId = visgroupId;
                    m_dirty = true;
                    emit VisgroupsChanged();
                    emit DocumentChanged();
                    return;
                }
            }
        }
    }

    void Document::SetVisgroupVisible(uint32_t id, bool visible)
    {
        for (auto& vg : m_map.visgroups)
            if (vg.id == id)
                vg.visible = visible;
        m_dirty = true;
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    void Document::SetAutoVisgroupVisible(const QString& category, bool visible)
    {
        if (visible)
            m_hiddenAutoVisgroups.erase(category);
        else
            m_hiddenAutoVisgroups.insert(category);
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    bool Document::IsAutoVisgroupVisible(const QString& category) const
    {
        return m_hiddenAutoVisgroups.count(category) == 0;
    }

    void Document::AssignSelectionToVisgroup(uint32_t id)
    {
        for (auto& s : m_map.worldSolids)
            if (m_selectedSolids.count(s.id))
                s.visgroupId = id;
        for (auto& e : m_map.entities)
            if (m_selectedEntities.count(e.id))
                e.visgroupId = id;
        m_dirty = true;
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    bool Document::GetSelectionBounds(glm::vec3& outMin, glm::vec3& outMax)
    {
        if (m_selectedCordonId != 0)
        {
            EditorCordon c;
            if (FindCordon(m_map, m_selectedCordonId, c))
            {
                outMin = c.mins;
                outMax = c.maxs;
                return true;
            }
        }
        if (m_selectedSolids.empty() && m_selectedEntities.empty())
            return false;
        outMin = glm::vec3(1e10f);
        outMax = glm::vec3(-1e10f);
        bool any = false;

        for (const auto& rs : m_renderSolids)
        {
            if (m_selectedSolids.count(rs.id) || (rs.entityId != 0 && m_selectedEntities.count(rs.entityId)))
            {
                outMin = glm::min(outMin, rs.mins);
                outMax = glm::max(outMax, rs.maxs);
                any = true;
            }
        }
        for (const auto& e : m_map.entities)
        {
            if (!m_selectedEntities.count(e.id) || !e.solids.empty())
                continue;
            glm::vec3 eMin, eMax;
            if (!GetEntityWorldBounds(e, eMin, eMax))
            {
                float r = 0.3f;
                if (const auto* def = m_entityDefs.Find(e.className))
                    r = std::max(0.25f, def->halfSize);
                eMin = e.origin - glm::vec3(r);
                eMax = e.origin + glm::vec3(r);
            }
            outMin = glm::min(outMin, eMin);
            outMax = glm::max(outMax, eMax);
            any = true;
        }
        return any;
    }
} // namespace Editor
