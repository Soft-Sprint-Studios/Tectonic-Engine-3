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
#pragma once
#include "map_format.h"
#include <QUndoCommand>
#include <vector>

namespace Editor
{
    class Document;

    class AddObjectsCommand : public QUndoCommand
    {
    public:
        AddObjectsCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> solids,
                          std::vector<MapFormat::MapEntity> entities);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        std::vector<MapFormat::MapSolid> m_solids;
        std::vector<MapFormat::MapEntity> m_entities;
    };

    class DeleteSelectionCommand : public QUndoCommand
    {
    public:
        DeleteSelectionCommand(Document* doc, std::vector<MapFormat::MapSolid> removedWorldSolids,
                               std::vector<MapFormat::MapEntity> removedEntities);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        std::vector<MapFormat::MapSolid> m_worldSolids;
        std::vector<MapFormat::MapEntity> m_entities;
    };

    class TransformSelectionCommand : public QUndoCommand
    {
    public:
        TransformSelectionCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> beforeSolids,
                                  std::vector<MapFormat::MapSolid> afterSolids, std::vector<MapFormat::MapEntity> beforeEntities,
                                  std::vector<MapFormat::MapEntity> afterEntities);
        void undo() override;
        void redo() override;

    private:
        void Apply(const std::vector<MapFormat::MapSolid>& solids, const std::vector<MapFormat::MapEntity>& entities);
        Document* m_doc;
        std::vector<MapFormat::MapSolid> m_beforeSolids;
        std::vector<MapFormat::MapSolid> m_afterSolids;
        std::vector<MapFormat::MapEntity> m_beforeEntities;
        std::vector<MapFormat::MapEntity> m_afterEntities;
    };

    class ReplaceSolidsCommand : public QUndoCommand
    {
    public:
        ReplaceSolidsCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> oldSolids,
                             std::vector<MapFormat::MapSolid> newSolids, bool selectResult = true);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        std::vector<MapFormat::MapSolid> m_oldSolids;
        std::vector<MapFormat::MapSolid> m_newSolids;
        bool m_selectResult = true;
    };

    class ReplaceBrushesCommand : public QUndoCommand
    {
    public:
        ReplaceBrushesCommand(Document* doc, const QString& text, std::vector<MapFormat::MapSolid> oldWorldSolids,
                              std::vector<MapFormat::MapSolid> newWorldSolids, std::vector<MapFormat::MapEntity> oldEntities,
                              std::vector<MapFormat::MapEntity> newEntities, bool selectResult = true);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        std::vector<MapFormat::MapSolid> m_oldWorldSolids;
        std::vector<MapFormat::MapSolid> m_newWorldSolids;
        std::vector<MapFormat::MapEntity> m_oldEntities;
        std::vector<MapFormat::MapEntity> m_newEntities;
        bool m_selectResult = true;
    };

    class EditEntityCommand : public QUndoCommand
    {
    public:
        EditEntityCommand(Document* doc, const MapFormat::MapEntity& before, const MapFormat::MapEntity& after);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        MapFormat::MapEntity m_before;
        MapFormat::MapEntity m_after;
    };

    class ReplaceEntityCommand : public QUndoCommand
    {
    public:
        ReplaceEntityCommand(Document* doc, const MapFormat::MapEntity& before, std::vector<MapFormat::MapEntity> after);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        MapFormat::MapEntity m_before;
        std::vector<MapFormat::MapEntity> m_after;
    };

    class TieToEntityCommand : public QUndoCommand
    {
    public:
        TieToEntityCommand(Document* doc, std::vector<MapFormat::MapSolid> worldSolids, MapFormat::MapEntity createdEntity);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        std::vector<MapFormat::MapSolid> m_worldSolids;
        MapFormat::MapEntity m_entity;
    };

    class MoveToWorldCommand : public QUndoCommand
    {
    public:
        MoveToWorldCommand(Document* doc, std::vector<MapFormat::MapEntity> removedEntities);
        void undo() override;
        void redo() override;

    private:
        Document* m_doc;
        std::vector<MapFormat::MapEntity> m_entities;
    };
} // namespace Editor
