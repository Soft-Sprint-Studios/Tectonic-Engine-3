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
#include "commands.h"
#include "document.h"
#include <algorithm>
#include <unordered_map>

namespace Editor
{
    AddObjectsCommand::AddObjectsCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> solids,
                                         std::vector<MapFormat::MapEntity> entities)
        : QUndoCommand(text), m_doc(doc), m_solids(std::move(solids)), m_entities(std::move(entities))
    {
        std::unordered_map<uint32_t, uint32_t> groupMap;
        uint32_t nextGroupId = m_doc->AllocateNextGroupId();
        auto remapGroup = [&](uint32_t oldGroup) -> uint32_t
        {
            if (oldGroup == 0)
                return 0;
            auto it = groupMap.find(oldGroup);
            if (it != groupMap.end())
                return it->second;
            const uint32_t newGroup = nextGroupId++;
            groupMap.emplace(oldGroup, newGroup);
            return newGroup;
        };

        for (auto& s : m_solids)
            s.groupId = remapGroup(s.groupId);
        for (auto& e : m_entities)
        {
            e.groupId = remapGroup(e.groupId);
            for (auto& s : e.solids)
                s.groupId = remapGroup(s.groupId);
        }
    }

    void AddObjectsCommand::undo()
    {
        auto& map = m_doc->GetMapMutable();
        for (const auto& s : m_solids)
        {
            map.worldSolids.erase(
                std::remove_if(map.worldSolids.begin(), map.worldSolids.end(), [&](const auto& x) { return x.id == s.id; }),
                map.worldSolids.end());
        }
        for (const auto& e : m_entities)
        {
            map.entities.erase(std::remove_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; }),
                               map.entities.end());
        }
        m_doc->ClearSelection();
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void AddObjectsCommand::redo()
    {
        auto& map = m_doc->GetMapMutable();
        std::set<uint32_t> selS, selE;
        for (const auto& s : m_solids)
        {
            map.worldSolids.push_back(s);
            selS.insert(s.id);
        }
        for (const auto& e : m_entities)
        {
            map.entities.push_back(e);
            selE.insert(e.id);
        }
        m_doc->SetSelection(selS, selE);
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    DeleteSelectionCommand::DeleteSelectionCommand(Document* doc, std::vector<MapFormat::MapSolid> removedWorldSolids,
                                                   std::vector<MapFormat::MapEntity> removedEntities)
        : QUndoCommand("Delete"), m_doc(doc), m_worldSolids(std::move(removedWorldSolids)), m_entities(std::move(removedEntities))
    {
    }

    void DeleteSelectionCommand::undo()
    {
        auto& map = m_doc->GetMapMutable();
        std::set<uint32_t> selS, selE;
        for (const auto& s : m_worldSolids)
        {
            map.worldSolids.push_back(s);
            selS.insert(s.id);
        }
        for (const auto& e : m_entities)
        {
            map.entities.push_back(e);
            selE.insert(e.id);
        }
        m_doc->SetSelection(selS, selE);
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void DeleteSelectionCommand::redo()
    {
        auto& map = m_doc->GetMapMutable();
        for (const auto& s : m_worldSolids)
        {
            map.worldSolids.erase(
                std::remove_if(map.worldSolids.begin(), map.worldSolids.end(), [&](const auto& x) { return x.id == s.id; }),
                map.worldSolids.end());
        }
        for (const auto& e : m_entities)
        {
            map.entities.erase(std::remove_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; }),
                               map.entities.end());
        }
        m_doc->ClearSelection();
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    TransformSelectionCommand::TransformSelectionCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> beforeSolids,
                                                         std::vector<MapFormat::MapSolid> afterSolids,
                                                         std::vector<MapFormat::MapEntity> beforeEntities,
                                                         std::vector<MapFormat::MapEntity> afterEntities)
        : QUndoCommand(text), m_doc(doc), m_beforeSolids(std::move(beforeSolids)), m_afterSolids(std::move(afterSolids)),
          m_beforeEntities(std::move(beforeEntities)), m_afterEntities(std::move(afterEntities))
    {
    }

    void TransformSelectionCommand::Apply(const std::vector<MapFormat::MapSolid>& solids, const std::vector<MapFormat::MapEntity>& entities)
    {
        auto& map = m_doc->GetMapMutable();
        for (const auto& src : solids)
        {
            for (auto& dst : map.worldSolids)
            {
                if (dst.id == src.id)
                {
                    dst = src;
                    break;
                }
            }
        }
        for (const auto& src : entities)
        {
            for (auto& dst : map.entities)
            {
                if (dst.id == src.id)
                {
                    dst = src;
                    break;
                }
            }
        }
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void TransformSelectionCommand::undo()
    {
        Apply(m_beforeSolids, m_beforeEntities);
    }
    void TransformSelectionCommand::redo()
    {
        Apply(m_afterSolids, m_afterEntities);
    }

    ReplaceSolidsCommand::ReplaceSolidsCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> oldSolids,
                                               std::vector<MapFormat::MapSolid> newSolids, bool selectResult)
        : QUndoCommand(text), m_doc(doc), m_oldSolids(std::move(oldSolids)), m_newSolids(std::move(newSolids)), m_selectResult(selectResult)
    {
    }

    void ReplaceSolidsCommand::undo()
    {
        auto& ws = m_doc->GetMapMutable().worldSolids;
        for (const auto& s : m_newSolids)
            ws.erase(std::remove_if(ws.begin(), ws.end(), [&](const auto& x) { return x.id == s.id; }), ws.end());
        std::set<uint32_t> sel;
        for (const auto& s : m_oldSolids)
        {
            ws.push_back(s);
            sel.insert(s.id);
        }
        m_doc->SetSelection(sel, {});
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void ReplaceSolidsCommand::redo()
    {
        auto& ws = m_doc->GetMapMutable().worldSolids;
        for (const auto& s : m_oldSolids)
            ws.erase(std::remove_if(ws.begin(), ws.end(), [&](const auto& x) { return x.id == s.id; }), ws.end());
        std::set<uint32_t> sel;
        for (const auto& s : m_newSolids)
        {
            ws.push_back(s);
            sel.insert(s.id);
        }
        if (m_selectResult)
            m_doc->SetSelection(sel, {});
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    ReplaceBrushesCommand::ReplaceBrushesCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> oldWorldSolids,
                                                 std::vector<MapFormat::MapSolid> newWorldSolids,
                                                 std::vector<MapFormat::MapEntity> oldEntities,
                                                 std::vector<MapFormat::MapEntity> newEntities, bool selectResult)
        : QUndoCommand(text), m_doc(doc), m_oldWorldSolids(std::move(oldWorldSolids)), m_newWorldSolids(std::move(newWorldSolids)),
          m_oldEntities(std::move(oldEntities)), m_newEntities(std::move(newEntities)), m_selectResult(selectResult)
    {
    }

    void ReplaceBrushesCommand::redo()
    {
        auto& map = m_doc->GetMapMutable();
        for (const auto& s : m_oldWorldSolids)
        {
            map.worldSolids.erase(
                std::remove_if(map.worldSolids.begin(), map.worldSolids.end(), [&](const auto& x) { return x.id == s.id; }),
                map.worldSolids.end());
        }
        for (const auto& s : m_newWorldSolids)
            map.worldSolids.push_back(s);
        for (const auto& e : m_oldEntities)
        {
            const bool kept = std::any_of(m_newEntities.begin(), m_newEntities.end(), [&](const auto& n) { return n.id == e.id; });
            if (!kept)
            {
                map.entities.erase(std::remove_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; }),
                                   map.entities.end());
            }
        }
        for (const auto& e : m_newEntities)
        {
            auto it = std::find_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; });
            if (it != map.entities.end())
                *it = e;
            else
                map.entities.push_back(e);
        }
        if (m_selectResult)
        {
            std::set<uint32_t> selS, selE;
            for (const auto& s : m_newWorldSolids)
                selS.insert(s.id);
            for (const auto& e : m_newEntities)
                selE.insert(e.id);
            m_doc->SetSelection(selS, selE);
        }
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void ReplaceBrushesCommand::undo()
    {
        auto& map = m_doc->GetMapMutable();
        for (const auto& s : m_newWorldSolids)
        {
            map.worldSolids.erase(
                std::remove_if(map.worldSolids.begin(), map.worldSolids.end(), [&](const auto& x) { return x.id == s.id; }),
                map.worldSolids.end());
        }
        for (const auto& s : m_oldWorldSolids)
            map.worldSolids.push_back(s);
        for (const auto& e : m_newEntities)
        {
            const bool kept = std::any_of(m_oldEntities.begin(), m_oldEntities.end(), [&](const auto& n) { return n.id == e.id; });
            if (!kept)
            {
                map.entities.erase(std::remove_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; }),
                                   map.entities.end());
            }
        }
        for (const auto& e : m_oldEntities)
        {
            auto it = std::find_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; });
            if (it != map.entities.end())
                *it = e;
            else
                map.entities.push_back(e);
        }
        std::set<uint32_t> selS, selE;
        for (const auto& s : m_oldWorldSolids)
            selS.insert(s.id);
        for (const auto& e : m_oldEntities)
            selE.insert(e.id);
        m_doc->SetSelection(selS, selE);
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    EditEntityCommand::EditEntityCommand(Document* doc, const MapFormat::MapEntity& before, const MapFormat::MapEntity& after)
        : QUndoCommand("Edit Entity"), m_doc(doc), m_before(before), m_after(after)
    {
    }

    void EditEntityCommand::undo()
    {
        for (auto& e : m_doc->GetMapMutable().entities)
        {
            if (e.id == m_before.id)
            {
                e = m_before;
                break;
            }
        }
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void EditEntityCommand::redo()
    {
        for (auto& e : m_doc->GetMapMutable().entities)
        {
            if (e.id == m_after.id)
            {
                e = m_after;
                break;
            }
        }
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    ReplaceEntityCommand::ReplaceEntityCommand(Document* doc, const MapFormat::MapEntity& before, std::vector<MapFormat::MapEntity> after)
        : QUndoCommand("Clip Brush"), m_doc(doc), m_before(before), m_after(std::move(after))
    {
    }

    void ReplaceEntityCommand::undo()
    {
        auto& entities = m_doc->GetMapMutable().entities;
        for (const auto& e : m_after)
            entities.erase(std::remove_if(entities.begin(), entities.end(), [&](const auto& x) { return x.id == e.id; }), entities.end());
        entities.push_back(m_before);
        m_doc->SetSelection({}, {m_before.id});
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void ReplaceEntityCommand::redo()
    {
        auto& entities = m_doc->GetMapMutable().entities;
        entities.erase(std::remove_if(entities.begin(), entities.end(), [&](const auto& x) { return x.id == m_before.id; }),
                       entities.end());
        std::set<uint32_t> selE;
        for (const auto& e : m_after)
        {
            entities.push_back(e);
            selE.insert(e.id);
        }
        m_doc->SetSelection({}, selE);
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    TieToEntityCommand::TieToEntityCommand(Document* doc, std::vector<MapFormat::MapSolid> worldSolids, MapFormat::MapEntity createdEntity)
        : QUndoCommand("Tie to Entity"), m_doc(doc), m_worldSolids(std::move(worldSolids)), m_entity(std::move(createdEntity))
    {
    }

    void TieToEntityCommand::undo()
    {
        auto& map = m_doc->GetMapMutable();
        map.entities.erase(std::remove_if(map.entities.begin(), map.entities.end(), [&](const auto& e) { return e.id == m_entity.id; }),
                           map.entities.end());
        std::set<uint32_t> sel;
        for (const auto& s : m_worldSolids)
        {
            map.worldSolids.push_back(s);
            sel.insert(s.id);
        }
        m_doc->SetSelection(sel, {});
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void TieToEntityCommand::redo()
    {
        auto& map = m_doc->GetMapMutable();
        for (const auto& s : m_worldSolids)
        {
            map.worldSolids.erase(
                std::remove_if(map.worldSolids.begin(), map.worldSolids.end(), [&](const auto& x) { return x.id == s.id; }),
                map.worldSolids.end());
        }
        map.entities.push_back(m_entity);
        m_doc->SelectSingleEntity(m_entity.id);
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    MoveToWorldCommand::MoveToWorldCommand(Document* doc, std::vector<MapFormat::MapEntity> removedEntities)
        : QUndoCommand("Move to World"), m_doc(doc), m_entities(std::move(removedEntities))
    {
    }

    void MoveToWorldCommand::undo()
    {
        auto& map = m_doc->GetMapMutable();
        std::set<uint32_t> selE;
        for (const auto& e : m_entities)
        {
            for (const auto& s : e.solids)
            {
                map.worldSolids.erase(
                    std::remove_if(map.worldSolids.begin(), map.worldSolids.end(), [&](const auto& x) { return x.id == s.id; }),
                    map.worldSolids.end());
            }
            map.entities.push_back(e);
            selE.insert(e.id);
        }
        m_doc->SetSelection({}, selE);
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }

    void MoveToWorldCommand::redo()
    {
        auto& map = m_doc->GetMapMutable();
        std::set<uint32_t> selS;
        for (const auto& e : m_entities)
        {
            map.entities.erase(std::remove_if(map.entities.begin(), map.entities.end(), [&](const auto& x) { return x.id == e.id; }),
                               map.entities.end());
            for (const auto& s : e.solids)
            {
                map.worldSolids.push_back(s);
                selS.insert(s.id);
            }
        }
        m_doc->SetSelection(selS, {});
        m_doc->SetDirty(true);
        m_doc->NotifyGeometryUpdated();
    }
} // namespace Editor
