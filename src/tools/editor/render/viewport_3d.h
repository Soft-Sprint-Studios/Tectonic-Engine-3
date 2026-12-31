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
#include <QOpenGLWidget>
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLShaderProgram>
#include <QPushButton>
#include <QTimer>
#include <QSet>
#include <set>
#include <unordered_map>
#include <utility>
#include <glm/glm.hpp>
#include <vector>

namespace Editor
{
    class Document;

    class Viewport3D : public QOpenGLWidget, protected QOpenGLFunctions_4_5_Core
    {
        Q_OBJECT

    public:
        struct PreviewVertex
        {
            glm::vec3 pos;
            glm::vec3 normal;
            glm::vec2 uv;
            glm::vec3 color;
            float blendAlpha = 0.0f;
            glm::vec2 lmGridUV{0.0f};
            float lmScale = 16.0f;
        };

        explicit Viewport3D(Document* doc, QWidget* parent = nullptr);
        ~Viewport3D() override;

        void PrepareTextureThumbnails();
        void GetCameraState(glm::vec3& pos, float& yaw, float& pitch) const;
        void SetCameraState(const glm::vec3& pos, float yaw, float pitch);
        void ToggleMouseLook();
        void EnterPointPickMode();

    signals:
        void ContextMenuRequested(const QPoint& globalPos);
        void PropertiesRequested();
        void RequestCommitEnter();
        void PointPicked(const glm::vec3& worldPos);

    protected:
        void initializeGL() override;
        void resizeGL(int w, int h) override;
        void paintGL() override;

        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void keyPressEvent(QKeyEvent* event) override;
        void keyReleaseEvent(QKeyEvent* event) override;
        void focusOutEvent(QFocusEvent* event) override;

    private:
        enum class RenderMode3D
        {
            Textured,
            Shaded,
            Wireframe,
            LightmapGrid
        };
        enum class Drag3D
        {
            None,
            Pan,
            DrawBlock,
            DragVertex,
            DrawClip,
            GizmoMove,
            GizmoRotate,
            GizmoScale,
            SculptDisp,
            SprinkleDrag,
            MoveCordon
        };

        struct DrawBatch
        {
            std::string material;
            GLint first = 0;
            GLsizei count = 0;
        };

        void RebuildMeshes();
        void ComputeRay(const QPointF& pos, glm::vec3& outRo, glm::vec3& outRd) const;
        static bool RayPlaneHit(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& p0, const glm::vec3& n, glm::vec3& outHit);
        bool RaycastWorld(const glm::vec3& ro, const glm::vec3& rd, glm::vec3& outHitPos, glm::vec3& outHitNormal) const;
        int PickGizmoAxis(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& center, float gizmoLen) const;
        void DrawGizmo(const glm::mat4& mvp);
        void DrawLightSprites(const glm::mat4& mvp);
        static void AppendSolidBox(std::vector<PreviewVertex>& out, const glm::vec3& c, float r, const glm::vec3& col);
        void SnapshotSelection();
        void HandleLeftPress(const QPointF& pos, bool ctrl);
        glm::vec3 GetForward() const;

        Document* m_doc = nullptr;
        RenderMode3D m_renderMode = RenderMode3D::Textured;
        QOpenGLShaderProgram m_shader;
        QPushButton* m_modeBtn = nullptr;

        GLuint m_triVao = 0, m_triVbo = 0;
        std::vector<DrawBatch> m_triBatches;
        GLuint m_dispBlendVao = 0, m_dispBlendVbo = 0;
        std::vector<DrawBatch> m_dispBlendBatches;

        GLuint m_entSolidVao = 0, m_entSolidVbo = 0;
        GLsizei m_entSolidCount = 0;

        GLuint m_lineVao = 0, m_lineVbo = 0;
        GLsizei m_lineCount = 0;

        GLuint m_gridVao = 0, m_gridVbo = 0;
        GLsizei m_gridCount = 0;

        GLuint m_overlayVao = 0, m_overlayVbo = 0;
        GLsizei m_overlayCount = 0;

        GLuint m_gizmoVao = 0, m_gizmoVbo = 0;
        GLuint m_spriteVao = 0, m_spriteVbo = 0;
        GLuint m_lightIconTex = 0;

        bool m_meshesDirty = true;

        glm::vec3 m_camPos{0.0f, 2.5f, 3.8f};
        float m_yaw = -90.0f;
        float m_pitch = -12.0f;

        Drag3D m_drag = Drag3D::None;
        bool m_mouseLook = false;
        bool m_pointPickMode = false;
        void SetMouseLook(bool enable);
        QPointF m_lastMouse;
        QSet<int> m_keysDown;
        QTimer m_flyTimer;

        bool m_blockDraggingFootprint = false;
        bool m_blockExtrudingHeight = false;
        int m_blockNormalAxis = 1;
        float m_blockExtrudeSign = 1.0f;
        float m_blockBasePlaneVal = 0.0f;
        glm::vec3 m_blockStart3D{0.0f};
        glm::vec3 m_blockFootprintMin{0.0f};
        glm::vec3 m_blockFootprintMax{0.0f};
        QPointF m_blockExtrudeMouseStart;

        uint32_t m_vtxSolidId = 0;
        glm::vec3 m_vtxOrigPos{0.0f};
        glm::vec3 m_vtxDragPos{0.0f};
        glm::vec3 m_vtxPlaneNormal{0.0f, 0.0f, 1.0f};
        float m_vtxPlaneDist = 0.0f;

        int m_gizmoAxis = -1;
        glm::vec3 m_gizmoOrigin{0.0f};
        glm::vec3 m_gizmoStartHit{0.0f};
        glm::vec3 m_gizmoDragNormal{0.0f, 0.0f, 1.0f};
        float m_gizmoRotStart = 0.0f;
        glm::vec3 m_gizmoStartMin{0.0f};
        glm::vec3 m_gizmoStartMax{0.0f};
        uint32_t m_cordonDragId = 0;

        std::vector<MapFormat::MapSolid> m_beforeSolids;
        std::vector<MapFormat::MapEntity> m_beforeEntities;

        glm::vec3 m_clipP0{0.0f};
        bool m_dispHasHover = false;
        glm::vec3 m_dispHoverPos{0.0f};
        glm::vec3 m_dispHoverNormal{0.0f, 1.0f, 0.0f};
        float m_dispFlattenDist = 0.0f;
        bool m_dispDragLower = false;
        std::vector<MapFormat::MapEntity> m_sprinklePlaced;
        std::vector<MapFormat::MapEntity> m_sprinkleRemoved;
        std::set<std::pair<int, int>> m_sprinkleCells;
        void ApplySprinkleStroke(const QPointF& pos);
        void ApplyDispSculptStroke(const QPointF& pos, bool lower, bool isInitialPress);
        bool StartDispSculpt(const QPointF& pos, bool lower);
    };
} // namespace Editor
