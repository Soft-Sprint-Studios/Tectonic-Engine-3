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
#include "brush_math.h"
#include "material_library.h"
#include "entity_defs.h"
#include "model_library.h"
#include "sprinkle_defs.h"
#include <QObject>
#include <QUndoStack>
#include <QString>
#include <QStringList>
#include <set>
#include <vector>

namespace Editor
{
    enum class EditorTool
    {
        Select,
        Block,
        Entity,
        FaceEdit,
        Decal,
        VertexEdit,
        Clip,
        Polygon,
        Sprinkle
    };

    enum class BrushPrimitive
    {
        Block = 0,
        Cylinder,
        Wedge,
        Spike,
        Sphere,
        Arch,
        Torus
    };

    enum class HandleMode2D
    {
        Resize = 0,
        Rotate = 1,
        Shear = 2
    };
    enum class GizmoMode
    {
        Move = 0,
        Rotate = 1,
        Scale = 2
    };

    enum class ClipKeepMode
    {
        Both = 0,
        Front = 1,
        Back = 2
    };

    struct FaceRef
    {
        uint32_t solidId = 0;
        uint32_t entityId = 0;
        size_t faceIndex = 0;
        bool valid = false;
    };

    struct EditorCordon
    {
        uint32_t id = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
        bool active = true;
    };

    enum class TextureReplaceScope
    {
        SelectedFaces = 0,
        SelectedBrushes = 1,
        EntireMap = 2
    };

    class Document : public QObject
    {
        Q_OBJECT

    public:
        explicit Document(QObject* parent = nullptr);

        void NewMap();
        bool LoadFromFile(const QString& path, QString& outError);
        bool SaveToFile(const QString& path, QString& outError);
        void SetGameDirectory(const QString& dir);

        void RebuildGeometry();
        void NotifyGeometryUpdated();
        void NotifyThumbnailsReady();

        const MapFormat::MapFile& GetMap() const
        {
            return m_map;
        }
        MapFormat::MapFile& GetMapMutable()
        {
            return m_map;
        }
        const std::vector<RenderSolid>& GetRenderSolids() const
        {
            return m_renderSolids;
        }
        MaterialLibrary& GetMaterials()
        {
            return m_materials;
        }
        EntityDefLibrary& GetEntityDefs()
        {
            return m_entityDefs;
        }
        ModelLibrary& GetModels()
        {
            return m_models;
        }
        SprinkleDefLibrary& GetSprinkleDefs()
        {
            return m_sprinkleDefs;
        }

        QUndoStack* GetUndoStack()
        {
            return &m_undoStack;
        }
        const QString& GetFilePath() const
        {
            return m_filePath;
        }
        bool IsDirty() const
        {
            return m_dirty;
        }
        void SetDirty(bool dirty);

        float GetGridSize() const
        {
            return m_gridSize;
        }
        void SetGridSize(float size);
        void IncreaseGrid();
        void DecreaseGrid();

        EditorTool GetActiveTool() const
        {
            return m_activeTool;
        }
        void SetActiveTool(EditorTool tool);
        HandleMode2D GetHandleMode2D() const
        {
            return m_handleMode2D;
        }
        void SetHandleMode2D(HandleMode2D mode);
        void CycleHandleMode2D();
        GizmoMode GetGizmoMode() const
        {
            return m_gizmoMode;
        }
        void SetGizmoMode(GizmoMode mode);

        BrushPrimitive GetActivePrimitive() const
        {
            return m_activePrimitive;
        }
        void SetActivePrimitive(BrushPrimitive prim);
        int GetPrimitiveSides() const
        {
            return m_primitiveSides;
        }
        void SetPrimitiveSides(int sides);

        const std::string& GetActiveMaterial() const
        {
            return m_activeMaterial;
        }
        void SetActiveMaterial(const std::string& mat);

        const std::string& GetActiveEntityClass() const
        {
            return m_activeEntityClass;
        }
        void SetActiveEntityClass(const std::string& cls);

        const std::set<uint32_t>& GetSelectedSolids() const
        {
            return m_selectedSolids;
        }
        const std::set<uint32_t>& GetSelectedEntities() const
        {
            return m_selectedEntities;
        }
        void SetSelection(const std::set<uint32_t>& solids, const std::set<uint32_t>& entities);
        void ClearSelection();
        void BeginSelectionDrag(const glm::vec3& min, const glm::vec3& max, bool additive);
        void UpdateSelectionDrag(const glm::vec3& min, const glm::vec3& max);
        void CommitSelectionDrag();
        void CancelSelectionDrag();
        bool HasSelectionDrag() const
        {
            return m_hasSelectionDrag;
        }
        const glm::vec3& GetSelectionDragMin() const
        {
            return m_selectionDragMin;
        }
        const glm::vec3& GetSelectionDragMax() const
        {
            return m_selectionDragMax;
        }
        void SelectSingleSolid(uint32_t id);
        void ToggleSolidSelection(uint32_t id);
        void SelectSingleEntity(uint32_t id);
        void ToggleEntitySelection(uint32_t id);

        const FaceRef& GetSelectedFace() const
        {
            return m_selectedFace;
        }
        void SetSelectedFace(const FaceRef& ref);
        MapFormat::MapFace* GetMutableFace(const FaceRef& ref);
        const MapFormat::MapSolid* FindSolid(uint32_t id) const;
        MapFormat::MapSolid* FindSolidMutable(uint32_t id);
        uint32_t FindSolidEntityId(uint32_t id) const;
        bool TryMergeVertex(uint32_t solidId, const glm::vec3& origPos, const glm::vec3& dropPos,
                            const std::vector<MapFormat::MapSolid>& beforeSolids, const std::vector<MapFormat::MapEntity>& beforeEntities);

        const std::vector<FaceRef>& GetSelectedFaces() const
        {
            return m_selectedFaces;
        }
        void SetFaceSelection(const std::vector<FaceRef>& faces);
        void ToggleFaceSelection(const FaceRef& ref);
        void SewSelectedDisplacements();
        int ReplaceTexture(const std::string& from, const std::string& to, TextureReplaceScope scope);

        bool IsSolidVisible(const MapFormat::MapSolid& s) const;
        bool IsEntityVisible(const MapFormat::MapEntity& e) const;
        bool IsRenderSolidVisible(const RenderSolid& rs) const;
        uint32_t CreateVisgroup(const std::string& name);
        void DeleteVisgroup(uint32_t id);
        void SetEntityVisgroup(uint32_t entityId, uint32_t visgroupId);
        void SetSolidVisgroup(uint32_t solidId, uint32_t visgroupId);
        void SetVisgroupVisible(uint32_t id, bool visible);
        void SetAutoVisgroupVisible(const QString& category, bool visible);
        bool IsAutoVisgroupVisible(const QString& category) const;
        void AssignSelectionToVisgroup(uint32_t id);

        std::vector<EditorCordon> GetCordons() const;
        uint32_t GetSelectedCordonId() const;
        void SetSelectedCordon(uint32_t id);
        uint32_t CreateCordon(const glm::vec3& mins, const glm::vec3& maxs);
        void DeleteCordon(uint32_t id);
        void SetCordonActive(uint32_t id, bool active);
        void SetCordonBounds(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs);
        MapFormat::MapFile MakeCompileMap();
        bool GetEntityWorldBounds(const MapFormat::MapEntity& e, glm::vec3& outMin, glm::vec3& outMax);
        bool GetSelectionBounds(glm::vec3& outMin, glm::vec3& outMax);
        void DeleteSelected();
        void GroupSelection();
        void UngroupSelection();
        void CopySelection();
        bool HasClipboard() const
        {
            return !m_clipSolids.empty() || !m_clipEntities.empty();
        }
        void PasteClipboard(const glm::vec3* targetCenter = nullptr);
        void DuplicateSelection();

        QStringList GetPrefabNames() const;
        bool CreatePrefabFromSelection(const QString& name, QString& outError);
        bool LoadPrefab(const QString& name, QString& outError);
        void ClearActivePrefab();
        const QString& GetActivePrefab() const
        {
            return m_activePrefab;
        }
        void PlaceActivePrefab(const glm::vec3& newMin, const glm::vec3& newMax);

        void ApplyActiveMaterialToSelection();
        void FitSelectedFace();
        void MakeHollow(float wallThickness);
        bool BeginCarve();
        void CancelCarve();
        void CarveClickedSolid(uint32_t targetId);
        bool IsCarving() const
        {
            return !m_carveCutterIds.empty();
        }
        size_t GetCarveCutterCount() const
        {
            return m_carveCutterIds.size();
        }
        void TieSelectionToEntity(const std::string& className);
        void MoveSelectedEntitiesToWorld();

        void PlaceEntityAt(const glm::vec3& pos);
        void PlaceDecalAt(const glm::vec3& pos);
        void CommitNewPrimitive(const glm::vec3& mins, const glm::vec3& maxs, const ArchParams* arch = nullptr,
                                const TorusParams* torus = nullptr);
        uint32_t AllocateNextId();
        uint32_t AllocateNextGroupId() const;

        bool HasPendingBox() const
        {
            return m_hasPendingBox;
        }
        void SetPendingBox(const glm::vec3& mins, const glm::vec3& maxs);
        void ClearPendingBox();
        void SetPrimitivePreview(std::vector<MapFormat::MapSolid> solids);
        void ClearPrimitivePreview();
        bool HasPrimitivePreview() const
        {
            return !m_primitivePreviewSolids.empty();
        }
        const std::vector<MapFormat::MapSolid>& GetPrimitivePreviewSolids() const
        {
            return m_primitivePreviewSolids;
        }
        const glm::vec3& GetPendingBoxMin() const
        {
            return m_pendingMin;
        }
        const glm::vec3& GetPendingBoxMax() const
        {
            return m_pendingMax;
        }

        bool HasClipLine() const
        {
            return m_hasClipLine;
        }
        void SetClipLine(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& planeNormal);
        void ClearClipLine();
        ClipKeepMode GetClipKeepMode() const
        {
            return m_clipKeep;
        }
        void CycleClipMode();
        const glm::vec3& GetClipPoint0() const
        {
            return m_clipP0;
        }
        const glm::vec3& GetClipPoint1() const
        {
            return m_clipP1;
        }
        const glm::vec3& GetClipNormal() const
        {
            return m_clipNormal;
        }
        void CommitClip();

        bool HasPolygonPoints() const
        {
            return !m_polyPoints.empty();
        }
        const std::vector<glm::vec3>& GetPolygonPoints() const
        {
            return m_polyPoints;
        }
        const glm::vec3& GetPolygonNormal() const
        {
            return m_polyNormal;
        }
        void AddPolygonPoint(const glm::vec3& pt, const glm::vec3& normal);
        void PopPolygonPoint();
        void ClearPolygonPoints();
        void CommitPolygon(float height = 2.0f);

        bool IsDispSculptActive() const
        {
            return m_dispSculptActive;
        }
        void SetDispSculptActive(bool active)
        {
            if (m_dispSculptActive != active)
            {
                m_dispSculptActive = active;
                emit DispSculptActiveChanged(active);
            }
        }
        int GetDispBrushMode() const
        {
            return m_dispBrushMode;
        }
        void SetDispBrushMode(int mode)
        {
            m_dispBrushMode = mode;
        }
        float GetDispBrushRadius() const
        {
            return m_dispBrushRadius;
        }
        void SetDispBrushRadius(float r)
        {
            m_dispBrushRadius = r;
        }
        float GetDispBrushStrength() const
        {
            return m_dispBrushStrength;
        }
        bool GetSprinkleRandomYaw() const
        {
            return m_sprinkleRandomYaw;
        }
        void SetSprinkleRandomYaw(bool b)
        {
            m_sprinkleRandomYaw = b;
        }
        const std::string& GetSprinkleType() const
        {
            return m_sprinkleType;
        }
        void SetSprinkleType(const std::string& t)
        {
            m_sprinkleType = t;
        }
        int GetSprinkleMode() const
        {
            return m_sprinkleMode;
        }
        void SetSprinkleMode(int m)
        {
            m_sprinkleMode = m;
        }
        int GetSprinkleDensity() const
        {
            return m_sprinkleDensity;
        }
        void SetSprinkleDensity(int d)
        {
            m_sprinkleDensity = d;
        }
        glm::vec2 GetSprinkleGridOffset() const
        {
            return m_sprinkleOffset;
        }
        void SetSprinkleGridOffset(const glm::vec2& o)
        {
            m_sprinkleOffset = o;
        }
        glm::vec2 GetSprinkleGridSize() const
        {
            return m_sprinkleGridSize;
        }
        void SetSprinkleGridSize(const glm::vec2& s)
        {
            m_sprinkleGridSize = s;
        }
        bool GetSprinkleUseDefGrid() const
        {
            return m_sprinkleUseDefGrid;
        }
        void SetSprinkleUseDefGrid(bool b)
        {
            m_sprinkleUseDefGrid = b;
        }
        float GetSprinkleRadius() const
        {
            return m_sprinkleRadius;
        }
        void SetSprinkleRadius(float r)
        {
            m_sprinkleRadius = r;
        }
        MapFormat::MapEntity MakeSprinkleEntity(const glm::vec3& pos) const;
        void SetFacePaintSettings(const glm::vec2& shift, const glm::vec2& scale, float rot, float lmScale)
        {
            m_faceShift = shift;
            m_faceScale = scale;
            m_faceRot = rot;
            m_faceLMScale = lmScale;
        }
        bool GetTextureLock() const
        {
            return m_textureLock;
        }
        void SetTextureLock(bool lock)
        {
            if (m_textureLock != lock)
            {
                m_textureLock = lock;
                emit TextureLockChanged(lock);
            }
        }
        void ApplyFacePaintTo(const FaceRef& ref, bool entireSolid);
        void SetDispBrushStrength(float s)
        {
            m_dispBrushStrength = s;
        }

    signals:
        void DocumentChanged();
        void SelectionChanged();
        void SelectionDragChanged();
        void FaceSelectionChanged();
        void GridChanged(float newGrid);
        void ToolChanged(EditorTool tool);
        void HandleMode2DChanged(HandleMode2D mode);
        void GizmoModeChanged(GizmoMode mode);
        void ActiveMaterialChanged(const QString& mat);
        void ActiveEntityClassChanged(const QString& cls);
        void PendingBoxChanged();
        void PrimitivePreviewChanged();
        void ClipLineChanged();
        void PolygonChanged();
        void VisgroupsChanged();
        void GameDirectoryChanged();
        void PrefabsChanged();
        void DispSculptActiveChanged(bool active);
        void TextureLockChanged(bool locked);
        void CarveModeChanged();
        void ThumbnailsReady();

    private:
        QString PrefabDirectory() const;
        void ExpandGroupSelection(std::set<uint32_t>& solids, std::set<uint32_t>& entities) const;
        void ToggleGroupSelection(uint32_t solidId, uint32_t entityId);

        MapFormat::MapFile m_map;
        std::vector<RenderSolid> m_renderSolids;
        MaterialLibrary m_materials;
        EntityDefLibrary m_entityDefs;
        ModelLibrary m_models;
        SprinkleDefLibrary m_sprinkleDefs;
        QUndoStack m_undoStack;
        QString m_filePath;
        bool m_dirty = false;
        float m_gridSize = 0.5f;
        EditorTool m_activeTool = EditorTool::Select;
        HandleMode2D m_handleMode2D = HandleMode2D::Resize;
        GizmoMode m_gizmoMode = GizmoMode::Move;
        BrushPrimitive m_activePrimitive = BrushPrimitive::Block;
        int m_primitiveSides = 8;
        std::string m_activeMaterial;
        std::string m_activeEntityClass = "info_player_start";

        std::set<uint32_t> m_selectedSolids;
        std::set<uint32_t> m_selectedEntities;
        uint32_t m_selectedCordonId = 0;
        bool m_hasSelectionDrag = false;
        bool m_selectionDragAdditive = false;
        glm::vec3 m_selectionDragMin{0.0f};
        glm::vec3 m_selectionDragMax{0.0f};
        FaceRef m_selectedFace;
        std::vector<FaceRef> m_selectedFaces;
        std::vector<uint32_t> m_carveCutterIds;

        std::set<QString> m_hiddenAutoVisgroups;

        std::vector<MapFormat::MapSolid> m_clipSolids;
        std::vector<MapFormat::MapEntity> m_clipEntities;
        glm::vec3 m_clipCenter{0.0f};

        std::vector<MapFormat::MapSolid> m_prefabSolids;
        std::vector<MapFormat::MapEntity> m_prefabEntities;
        glm::vec3 m_prefabCenter{0.0f};
        glm::vec3 m_prefabMin{0.0f};
        glm::vec3 m_prefabMax{0.0f};
        QString m_activePrefab;

        bool m_hasPendingBox = false;
        glm::vec3 m_pendingMin{-1.0f, 0.0f, -1.0f};
        glm::vec3 m_pendingMax{1.0f, 2.0f, 1.0f};
        std::vector<MapFormat::MapSolid> m_primitivePreviewSolids;

        bool m_hasClipLine = false;
        ClipKeepMode m_clipKeep = ClipKeepMode::Both;
        glm::vec3 m_clipP0{0.0f};
        glm::vec3 m_clipP1{0.0f};
        glm::vec3 m_clipNormal{1.0f, 0.0f, 0.0f};
        std::vector<glm::vec3> m_polyPoints;
        glm::vec3 m_polyNormal{0.0f, 1.0f, 0.0f};
        bool m_dispSculptActive = false;
        int m_dispBrushMode = 0;
        float m_dispBrushRadius = 1.5f;
        float m_dispBrushStrength = 0.25f;
        bool m_sprinkleRandomYaw = true;
        std::string m_sprinkleType = "Barrels";
        int m_sprinkleMode = 0;
        int m_sprinkleDensity = 45;
        glm::vec2 m_sprinkleOffset{0.0f, 0.0f};
        glm::vec2 m_sprinkleGridSize{2.0f, 2.0f};
        bool m_sprinkleUseDefGrid = true;
        float m_sprinkleRadius = 2.0f;
        glm::vec2 m_faceShift{0.0f, 0.0f};
        glm::vec2 m_faceScale{2.0f, 2.0f};
        float m_faceRot = 0.0f;
        float m_faceLMScale = 16.0f;
        bool m_textureLock = false;
    };
} // namespace Editor
