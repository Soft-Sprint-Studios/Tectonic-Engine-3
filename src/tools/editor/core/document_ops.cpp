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
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <unordered_map>

namespace Editor
{
    void Document::ExpandGroupSelection(std::set<uint32_t>& solids, std::set<uint32_t>& entities) const
    {
        std::set<uint32_t> groups;
        for (const auto& s : m_map.worldSolids)
            if (solids.count(s.id) && s.groupId != 0)
                groups.insert(s.groupId);
        for (const auto& e : m_map.entities)
            if (entities.count(e.id) && e.groupId != 0)
                groups.insert(e.groupId);

        for (const auto& s : m_map.worldSolids)
            if (s.groupId != 0 && groups.count(s.groupId))
                solids.insert(s.id);
        for (const auto& e : m_map.entities)
            if (e.groupId != 0 && groups.count(e.groupId))
                entities.insert(e.id);
    }

    void Document::ToggleGroupSelection(uint32_t solidId, uint32_t entityId)
    {
        uint32_t groupId = 0;
        bool selected = false;

        if (solidId != 0)
        {
            for (const auto& s : m_map.worldSolids)
            {
                if (s.id == solidId)
                {
                    groupId = s.groupId;
                    selected = m_selectedSolids.count(solidId) != 0;
                    break;
                }
            }
            if (groupId == 0)
            {
                if (selected)
                    m_selectedSolids.erase(solidId);
                else
                    m_selectedSolids.insert(solidId);
                emit SelectionChanged();
                return;
            }
        }
        else
        {
            for (const auto& e : m_map.entities)
            {
                if (e.id == entityId)
                {
                    groupId = e.groupId;
                    selected = m_selectedEntities.count(entityId) != 0;
                    break;
                }
            }
            if (groupId == 0)
            {
                if (selected)
                    m_selectedEntities.erase(entityId);
                else
                    m_selectedEntities.insert(entityId);
                emit SelectionChanged();
                return;
            }
        }

        for (const auto& s : m_map.worldSolids)
        {
            if (s.groupId != groupId)
                continue;
            if (selected)
                m_selectedSolids.erase(s.id);
            else
                m_selectedSolids.insert(s.id);
        }
        for (const auto& e : m_map.entities)
        {
            if (e.groupId != groupId)
                continue;
            if (selected)
                m_selectedEntities.erase(e.id);
            else
                m_selectedEntities.insert(e.id);
        }
        emit SelectionChanged();
    }

    void Document::GroupSelection()
    {
        if (m_selectedSolids.empty() && m_selectedEntities.empty())
            return;

        std::set<uint32_t> oldGroups;
        for (const auto& s : m_map.worldSolids)
            if (m_selectedSolids.count(s.id) && s.groupId != 0)
                oldGroups.insert(s.groupId);
        for (const auto& e : m_map.entities)
            if (m_selectedEntities.count(e.id) && e.groupId != 0)
                oldGroups.insert(e.groupId);

        const uint32_t newGroup = AllocateNextGroupId();
        std::vector<MapFormat::MapSolid> beforeSolids, afterSolids;
        std::vector<MapFormat::MapEntity> beforeEntities, afterEntities;

        for (const auto& s : m_map.worldSolids)
        {
            if (!m_selectedSolids.count(s.id) && !oldGroups.count(s.groupId))
                continue;
            beforeSolids.push_back(s);
            MapFormat::MapSolid mod = s;
            mod.groupId = newGroup;
            afterSolids.push_back(std::move(mod));
        }
        for (const auto& e : m_map.entities)
        {
            if (!m_selectedEntities.count(e.id) && !oldGroups.count(e.groupId))
                continue;
            beforeEntities.push_back(e);
            MapFormat::MapEntity mod = e;
            mod.groupId = newGroup;
            afterEntities.push_back(std::move(mod));
        }

        if (beforeSolids.empty() && beforeEntities.empty())
            return;
        m_undoStack.push(new TransformSelectionCommand(this, "Group", std::move(beforeSolids), std::move(afterSolids),
                                                       std::move(beforeEntities), std::move(afterEntities)));
        SetSelection(m_selectedSolids, m_selectedEntities);
    }

    void Document::UngroupSelection()
    {
        std::set<uint32_t> groups;
        for (const auto& s : m_map.worldSolids)
            if (m_selectedSolids.count(s.id) && s.groupId != 0)
                groups.insert(s.groupId);
        for (const auto& e : m_map.entities)
            if (m_selectedEntities.count(e.id) && e.groupId != 0)
                groups.insert(e.groupId);
        if (groups.empty())
            return;

        std::vector<MapFormat::MapSolid> beforeSolids, afterSolids;
        std::vector<MapFormat::MapEntity> beforeEntities, afterEntities;
        for (const auto& s : m_map.worldSolids)
        {
            if (s.groupId == 0 || !groups.count(s.groupId))
                continue;
            beforeSolids.push_back(s);
            MapFormat::MapSolid mod = s;
            mod.groupId = 0;
            afterSolids.push_back(std::move(mod));
        }
        for (const auto& e : m_map.entities)
        {
            if (e.groupId == 0 || !groups.count(e.groupId))
                continue;
            beforeEntities.push_back(e);
            MapFormat::MapEntity mod = e;
            mod.groupId = 0;
            afterEntities.push_back(std::move(mod));
        }

        if (beforeSolids.empty() && beforeEntities.empty())
            return;
        m_undoStack.push(new TransformSelectionCommand(this, "Ungroup", std::move(beforeSolids), std::move(afterSolids),
                                                       std::move(beforeEntities), std::move(afterEntities)));
        SetSelection(m_selectedSolids, m_selectedEntities);
    }

    void Document::SewSelectedDisplacements()
    {
        std::vector<MapFormat::MapFace*> faces;
        std::vector<uint32_t> solidIds;
        for (const auto& ref : m_selectedFaces)
        {
            if (!ref.valid || ref.entityId != 0)
                continue;
            auto* f = GetMutableFace(ref);
            if (!f || !f->hasDisplacement || f->vertices.size() != 4)
                continue;
            if (std::find(faces.begin(), faces.end(), f) != faces.end())
                continue;
            faces.push_back(f);
            if (std::find(solidIds.begin(), solidIds.end(), ref.solidId) == solidIds.end())
                solidIds.push_back(ref.solidId);
        }
        if (faces.size() < 2)
            return;

        std::vector<MapFormat::MapSolid> before;
        for (const auto& s : m_map.worldSolids)
            if (std::find(solidIds.begin(), solidIds.end(), s.id) != solidIds.end())
                before.push_back(s);

        SewResult result = SewDisplacementFaces(faces);
        if (result.seams == 0)
            return;

        std::vector<MapFormat::MapSolid> after;
        for (const auto& s : m_map.worldSolids)
            if (std::find(solidIds.begin(), solidIds.end(), s.id) != solidIds.end())
                after.push_back(s);

        m_undoStack.push(new TransformSelectionCommand(this, "Sew Displacements", before, after, {}, {}));
    }

    int Document::ReplaceTexture(const std::string& from, const std::string& to, TextureReplaceScope scope)
    {
        auto lower = [](std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        };
        const std::string fromLower = lower(from);
        auto matches = [&](const std::string& mat) { return lower(mat) == fromLower; };

        std::vector<MapFormat::MapSolid> beforeSolids, afterSolids;
        std::vector<MapFormat::MapEntity> beforeEntities, afterEntities;
        int replaced = 0;

        auto paintFaces = [&](std::vector<MapFormat::MapFace>& faces, const std::set<size_t>* only)
        {
            for (size_t i = 0; i < faces.size(); ++i)
            {
                if (only && !only->count(i))
                    continue;
                if (!matches(faces[i].material))
                    continue;
                faces[i].material = to;
                ++replaced;
            }
        };

        auto processWorldSolid = [&](const MapFormat::MapSolid& s, const std::set<size_t>* only)
        {
            MapFormat::MapSolid mod = s;
            int before = replaced;
            paintFaces(mod.faces, only);
            if (replaced != before)
            {
                beforeSolids.push_back(s);
                afterSolids.push_back(std::move(mod));
            }
        };

        if (scope == TextureReplaceScope::EntireMap || scope == TextureReplaceScope::SelectedBrushes)
        {
            for (const auto& s : m_map.worldSolids)
            {
                if (scope == TextureReplaceScope::SelectedBrushes && !m_selectedSolids.count(s.id))
                    continue;
                processWorldSolid(s, nullptr);
            }
            for (const auto& e : m_map.entities)
            {
                if (scope == TextureReplaceScope::SelectedBrushes && !m_selectedEntities.count(e.id))
                    continue;
                MapFormat::MapEntity mod = e;
                int before = replaced;
                for (auto& s : mod.solids)
                    paintFaces(s.faces, nullptr);
                if (replaced != before)
                {
                    beforeEntities.push_back(e);
                    afterEntities.push_back(std::move(mod));
                }
            }
        }
        else
        {
            std::vector<FaceRef> refs = m_selectedFaces;
            if (refs.empty() && m_selectedFace.valid)
                refs.push_back(m_selectedFace);

            std::map<uint32_t, std::set<size_t>> worldFaces;
            std::map<std::pair<uint32_t, uint32_t>, std::set<size_t>> entFaces;
            for (const auto& ref : refs)
            {
                if (!ref.valid)
                    continue;
                if (ref.entityId == 0)
                    worldFaces[ref.solidId].insert(ref.faceIndex);
                else
                    entFaces[{ref.entityId, ref.solidId}].insert(ref.faceIndex);
            }

            for (const auto& s : m_map.worldSolids)
            {
                auto it = worldFaces.find(s.id);
                if (it != worldFaces.end())
                    processWorldSolid(s, &it->second);
            }
            for (const auto& e : m_map.entities)
            {
                MapFormat::MapEntity mod = e;
                int before = replaced;
                for (auto& s : mod.solids)
                {
                    auto it = entFaces.find({e.id, s.id});
                    if (it != entFaces.end())
                        paintFaces(s.faces, &it->second);
                }
                if (replaced != before)
                {
                    beforeEntities.push_back(e);
                    afterEntities.push_back(std::move(mod));
                }
            }
        }

        if (replaced > 0)
        {
            m_undoStack.push(
                new TransformSelectionCommand(this, "Replace Texture", beforeSolids, afterSolids, beforeEntities, afterEntities));
        }
        return replaced;
    }

    void Document::DeleteSelected()
    {
        if (m_selectedSolids.empty() && m_selectedEntities.empty())
            return;

        std::vector<MapFormat::MapSolid> remSolids;
        std::vector<MapFormat::MapEntity> remEnts;

        for (const auto& s : m_map.worldSolids)
            if (m_selectedSolids.count(s.id))
                remSolids.push_back(s);
        for (const auto& e : m_map.entities)
            if (m_selectedEntities.count(e.id))
                remEnts.push_back(e);

        if (!remSolids.empty() || !remEnts.empty())
            m_undoStack.push(new DeleteSelectionCommand(this, std::move(remSolids), std::move(remEnts)));
    }

    void Document::CopySelection()
    {
        glm::vec3 bMin, bMax;
        if (!GetSelectionBounds(bMin, bMax))
            return;

        m_clipSolids.clear();
        m_clipEntities.clear();
        m_clipCenter = (bMin + bMax) * 0.5f;

        for (const auto& s : m_map.worldSolids)
            if (m_selectedSolids.count(s.id))
                m_clipSolids.push_back(s);
        for (const auto& e : m_map.entities)
            if (m_selectedEntities.count(e.id))
                m_clipEntities.push_back(e);
    }

    void Document::PasteClipboard(const glm::vec3* targetCenter)
    {
        if (!HasClipboard())
            return;

        glm::vec3 offset = targetCenter ? SnapVec3(*targetCenter - m_clipCenter, m_gridSize) : glm::vec3(m_gridSize, 0.0f, m_gridSize);

        uint32_t nextId = AllocateNextId();
        std::vector<MapFormat::MapSolid> newSolids;
        std::vector<MapFormat::MapEntity> newEnts;

        for (auto s : m_clipSolids)
        {
            s.id = nextId++;
            TranslateSolid(s, offset);
            newSolids.push_back(std::move(s));
        }
        for (auto e : m_clipEntities)
        {
            e.id = nextId++;
            e.origin += offset;
            for (auto& s : e.solids)
            {
                s.id = nextId++;
                TranslateSolid(s, offset);
            }
            newEnts.push_back(std::move(e));
        }

        m_undoStack.push(new AddObjectsCommand(this, "Paste", std::move(newSolids), std::move(newEnts)));
    }

    void Document::DuplicateSelection()
    {
        CopySelection();
        PasteClipboard(nullptr);
    }

    void Document::FitSelectedFace()
    {
        const FaceRef& ref = m_selectedFace;
        if (!ref.valid)
            return;

        const MapFormat::MapSolid* source = nullptr;
        const MapFormat::MapEntity* owner = nullptr;
        if (ref.entityId == 0)
        {
            for (const auto& s : m_map.worldSolids)
            {
                if (s.id == ref.solidId)
                {
                    source = &s;
                    break;
                }
            }
        }
        else
        {
            for (const auto& e : m_map.entities)
            {
                if (e.id != ref.entityId)
                    continue;
                for (const auto& s : e.solids)
                {
                    if (s.id == ref.solidId)
                    {
                        source = &s;
                        owner = &e;
                        break;
                    }
                }
                break;
            }
        }
        if (!source || ref.faceIndex >= source->faces.size())
            return;

        RenderSolid rs = BuildRenderSolid(*source, ref.entityId);
        float minU = 1e20f, maxU = -1e20f, minV = 1e20f, maxV = -1e20f;
        bool any = false;
        for (const auto& rf : rs.faces)
        {
            if (rf.sourceFaceIndex != ref.faceIndex)
                continue;
            for (const auto& uv : rf.uvs)
            {
                minU = std::min(minU, uv.x);
                maxU = std::max(maxU, uv.x);
                minV = std::min(minV, uv.y);
                maxV = std::max(maxV, uv.y);
                any = true;
            }
        }
        if (!any)
            return;

        const float du = maxU - minU;
        const float dv = maxV - minV;
        if (du <= 1e-6f || dv <= 1e-6f)
            return;

        const auto& face = source->faces[ref.faceIndex];
        const float sx = (std::abs(face.scale.x) > 1e-6f) ? face.scale.x : 1.0f;
        const float sy = (std::abs(face.scale.y) > 1e-6f) ? face.scale.y : 1.0f;
        const glm::vec2 fittedScale(sx * du, sy * dv);

        if (!owner)
        {
            MapFormat::MapSolid mod = *source;
            mod.faces[ref.faceIndex].scale = fittedScale;
            m_undoStack.push(new ReplaceSolidsCommand(this, "Fit Texture", {*source}, {mod}, false));
        }
        else
        {
            MapFormat::MapEntity mod = *owner;
            for (auto& s : mod.solids)
            {
                if (s.id == source->id)
                {
                    s.faces[ref.faceIndex].scale = fittedScale;
                    break;
                }
            }
            m_undoStack.push(new TransformSelectionCommand(this, "Fit Texture", {}, {}, {*owner}, {mod}));
        }
    }

    void Document::ApplyActiveMaterialToSelection()
    {
        if (m_selectedSolids.empty())
            return;
        std::vector<MapFormat::MapSolid> beforeSolids, afterSolids;

        for (const auto& s : m_map.worldSolids)
        {
            if (!m_selectedSolids.count(s.id))
                continue;
            MapFormat::MapSolid mod = s;
            for (auto& f : mod.faces)
                f.material = m_activeMaterial;
            beforeSolids.push_back(s);
            afterSolids.push_back(std::move(mod));
        }

        if (!beforeSolids.empty())
            m_undoStack.push(new ReplaceSolidsCommand(this, "Apply Texture", std::move(beforeSolids), std::move(afterSolids)));
    }

    void Document::ApplyFacePaintTo(const FaceRef& ref, bool entireSolid)
    {
        if (!ref.valid || ref.entityId != 0)
            return;
        for (const auto& s : m_map.worldSolids)
        {
            if (s.id != ref.solidId)
                continue;
            MapFormat::MapSolid mod = s;
            auto paint = [&](MapFormat::MapFace& f)
            {
                f.material = m_activeMaterial;
                f.shift = m_faceShift;
                f.scale = m_faceScale;
                f.rotation = m_faceRot;
                f.lightmapScale = m_faceLMScale;
                if (!m_textureLock)
                {
                    glm::vec3 n = glm::normalize(f.normal);
                    glm::vec3 an = glm::abs(n);
                    if (an.y >= an.x && an.y >= an.z)
                    {
                        f.uAxis = {1, 0, 0};
                        f.vAxis = {0, 0, 1};
                    }
                    else if (an.x >= an.y && an.x >= an.z)
                    {
                        f.uAxis = {0, 0, (n.x > 0) ? -1.0f : 1.0f};
                        f.vAxis = {0, 1, 0};
                    }
                    else
                    {
                        f.uAxis = {(n.z > 0) ? 1.0f : -1.0f, 0, 0};
                        f.vAxis = {0, 1, 0};
                    }
                }
            };
            if (entireSolid)
                for (auto& f : mod.faces)
                    paint(f);
            else if (ref.faceIndex < mod.faces.size())
                paint(mod.faces[ref.faceIndex]);
            m_undoStack.push(new ReplaceSolidsCommand(this, "Apply Face", {s}, {mod}, false));
            return;
        }
    }
} // namespace Editor
