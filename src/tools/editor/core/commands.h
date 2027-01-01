/* SPDX-License-Identifier: 0BSD */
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
