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
#include <QWidget>
#include <QPointF>
#include <glm/glm.hpp>
#include <vector>

namespace Editor
{
    class Document;

    enum class OrthoAxis
    {
        TopXZ,
        FrontXY,
        SideZY
    };

    class Viewport2D : public QWidget
    {
        Q_OBJECT

    public:
        Viewport2D(Document* doc, OrthoAxis axis, QWidget* parent = nullptr);

    signals:
        void CursorWorldMoved(const glm::vec3& pos);
        void ContextMenuRequested(const QPoint& globalPos, const glm::vec3& worldPos);
        void PropertiesRequested();

    protected:
        void paintEvent(QPaintEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;

    private:
        enum class DragMode
        {
            None,
            Pan,
            SelectDrag,
            MoveSelectionDrag,
            ResizeSelectionDrag,
            MoveSelection,
            CloneDrag,
            ResizeSelection,
            RotateSelection,
            ShearSelection,
            DrawBlock,
            ResizePendingBox,
            MovePendingBox,
            DragVertex,
            DrawClip,
            MoveCordon,
            ResizeCordon
        };

        glm::vec2 ToPlane(const glm::vec3& p) const;
        QPointF WorldToScreen(const glm::vec3& p) const;
        QPointF PlaneToScreen(const glm::vec2& uv) const;
        glm::vec2 ScreenToPlane(const QPointF& s) const;
        glm::vec3 PlaneToWorld(const glm::vec2& uv, float thirdCoord = 0.0f) const;
        glm::vec3 PlaneNormalToWorld(const glm::vec2& dir2D) const;
        int NormalAxisIndex() const;

        int HitResizeHandle(const QPointF& mouse, const glm::vec3& bMin, const glm::vec3& bMax) const;
        int HitRotateHandle(const QPointF& mouse, const glm::vec3& bMin, const glm::vec3& bMax) const;
        int HitShearHandle(const QPointF& mouse, const glm::vec3& bMin, const glm::vec3& bMax) const;
        bool PickObjectAt(const glm::vec2& planePt, uint32_t& outSolidId, uint32_t& outEntityId) const;
        bool PickBrushAt(const glm::vec2& planePt, uint32_t& outSolidId) const;
        void SnapshotSelection();
        void UpdateDrag(const QPointF& pos, const glm::vec2& planePt, float grid, bool altModifier);
        QString AxisTitle() const;

        Document* m_doc = nullptr;
        OrthoAxis m_axis;
        glm::vec2 m_pan{0.0f, 0.0f};
        float m_zoom = 32.0f;

        DragMode m_drag = DragMode::None;
        QPointF m_lastMouse;
        QPointF m_lmbPressPos;
        QPointF m_rmbPressPos;
        bool m_rmbDown = false;
        bool m_pendingClickCycle = false;
        bool m_dragMoved = false;
        bool m_hasSelectDrag = false;
        bool m_selectAdditive = false;
        glm::vec2 m_selectStart2D{0.0f};
        glm::vec2 m_selectEnd2D{0.0f};
        glm::vec2 m_dragStartPlane{0.0f};
        glm::vec3 m_dragStartMin{0.0f};
        glm::vec3 m_dragStartMax{0.0f};
        float m_rotStartAngle = 0.0f;
        int m_activeHandle = -1;
        glm::vec3 m_pendingDragStartMin{0.0f};
        glm::vec3 m_pendingDragStartMax{0.0f};
        uint32_t m_cordonDragId = 0;

        uint32_t m_vtxSolidId = 0;
        glm::vec3 m_vtxOrigPos{0.0f};
        glm::vec3 m_vtxDragPos{0.0f};

        glm::vec2 m_clipStart2D{0.0f};
        glm::vec2 m_clipEnd2D{0.0f};
        int m_clipHandleIdx = -1;

        std::vector<MapFormat::MapSolid> m_beforeSolids;
        std::vector<MapFormat::MapEntity> m_beforeEntities;
        std::vector<MapFormat::MapSolid> m_cloneSolids;
        std::vector<MapFormat::MapEntity> m_cloneEntities;
    };
} // namespace Editor
