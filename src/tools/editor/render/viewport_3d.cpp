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
#include "editor_icons.h"
#include "entity_helpers.h"
#include <QAction>
#include <QCursor>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Editor
{
    Viewport3D::Viewport3D(Document* doc, QWidget* parent) : QOpenGLWidget(parent), m_doc(doc)
    {
        setFocusPolicy(Qt::ClickFocus);
        setMouseTracking(true);

        m_modeBtn = new QPushButton("3D Textured", this);
        m_modeBtn->setStyleSheet("QPushButton { color: #e0e0e5; background: rgba(22,22,26,195); border: 1px solid #4a4a55; "
                                 "padding: 2px 8px; font-weight: bold; border-radius: 2px; } "
                                 "QPushButton:hover { background: rgba(45,45,55,230); border-color: #e67828; }");
        m_modeBtn->move(6, 6);

        auto* modeMenu = new QMenu(this);
        auto* actTex = modeMenu->addAction("3D Textured");
        auto* actSha = modeMenu->addAction("3D Shaded");
        auto* actWir = modeMenu->addAction("3D Wireframe");
        auto* actLM = modeMenu->addAction("3D Lightmap Grid");
        actTex->setCheckable(true);
        actSha->setCheckable(true);
        actWir->setCheckable(true);
        actLM->setCheckable(true);
        actTex->setChecked(true);

        auto updateMode = [this, actTex, actSha, actWir, actLM](RenderMode3D m, const QString& title)
        {
            m_renderMode = m;
            m_modeBtn->setText(title);
            actTex->setChecked(m == RenderMode3D::Textured);
            actSha->setChecked(m == RenderMode3D::Shaded);
            actWir->setChecked(m == RenderMode3D::Wireframe);
            actLM->setChecked(m == RenderMode3D::LightmapGrid);
            m_meshesDirty = true;
            update();
        };
        connect(actTex, &QAction::triggered, this, [=]() { updateMode(RenderMode3D::Textured, "3D Textured"); });
        connect(actSha, &QAction::triggered, this, [=]() { updateMode(RenderMode3D::Shaded, "3D Shaded"); });
        connect(actWir, &QAction::triggered, this, [=]() { updateMode(RenderMode3D::Wireframe, "3D Wireframe"); });
        connect(actLM, &QAction::triggered, this, [=]() { updateMode(RenderMode3D::LightmapGrid, "3D Lightmap Grid"); });
        m_modeBtn->setMenu(modeMenu);

        connect(m_doc, &Document::GizmoModeChanged, this, [this](GizmoMode) { update(); });
        connect(m_doc, &Document::DocumentChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::SelectionChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::FaceSelectionChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::PendingBoxChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::PrimitivePreviewChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::ClipLineChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::PolygonChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::ToolChanged, this,
                [this](EditorTool)
                {
                    m_blockDraggingFootprint = false;
                    m_blockExtrudingHeight = false;
                    m_dispHasHover = false;
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::GameDirectoryChanged, this,
                [this]()
                {
                    m_meshesDirty = true;
                    update();
                });
        connect(m_doc, &Document::DispSculptActiveChanged, this,
                [this](bool active)
                {
                    if (!active)
                        m_dispHasHover = false;
                    m_meshesDirty = true;
                    update();
                });

        m_flyTimer.setInterval(16);
        connect(&m_flyTimer, &QTimer::timeout, this,
                [this]()
                {
                    if (!m_mouseLook || m_keysDown.isEmpty())
                        return;
                    float speed = m_keysDown.contains(Qt::Key_Shift) ? 0.35f : 0.14f;
                    glm::vec3 fwd = GetForward();
                    glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));
                    glm::vec3 up(0.0f, 1.0f, 0.0f);
                    if (m_keysDown.contains(Qt::Key_W))
                        m_camPos += fwd * speed;
                    if (m_keysDown.contains(Qt::Key_S))
                        m_camPos -= fwd * speed;
                    if (m_keysDown.contains(Qt::Key_D))
                        m_camPos += right * speed;
                    if (m_keysDown.contains(Qt::Key_A))
                        m_camPos -= right * speed;
                    if (m_keysDown.contains(Qt::Key_E) || m_keysDown.contains(Qt::Key_Space))
                        m_camPos += up * speed;
                    if (m_keysDown.contains(Qt::Key_Q))
                        m_camPos -= up * speed;
                    update();
                });
    }

    Viewport3D::~Viewport3D()
    {
        makeCurrent();
        m_doc->GetMaterials().ReleaseGL(this);
        if (m_triVao)
            glDeleteVertexArrays(1, &m_triVao);
        if (m_triVbo)
            glDeleteBuffers(1, &m_triVbo);
        if (m_dispBlendVao)
            glDeleteVertexArrays(1, &m_dispBlendVao);
        if (m_dispBlendVbo)
            glDeleteBuffers(1, &m_dispBlendVbo);
        if (m_entSolidVao)
            glDeleteVertexArrays(1, &m_entSolidVao);
        if (m_entSolidVbo)
            glDeleteBuffers(1, &m_entSolidVbo);
        if (m_lineVao)
            glDeleteVertexArrays(1, &m_lineVao);
        if (m_lineVbo)
            glDeleteBuffers(1, &m_lineVbo);
        if (m_gridVao)
            glDeleteVertexArrays(1, &m_gridVao);
        if (m_gridVbo)
            glDeleteBuffers(1, &m_gridVbo);
        if (m_overlayVao)
            glDeleteVertexArrays(1, &m_overlayVao);
        if (m_overlayVbo)
            glDeleteBuffers(1, &m_overlayVbo);
        if (m_gizmoVao)
            glDeleteVertexArrays(1, &m_gizmoVao);
        if (m_gizmoVbo)
            glDeleteBuffers(1, &m_gizmoVbo);
        if (m_spriteVao)
            glDeleteVertexArrays(1, &m_spriteVao);
        if (m_spriteVbo)
            glDeleteBuffers(1, &m_spriteVbo);
        if (m_lightIconTex)
            glDeleteTextures(1, &m_lightIconTex);
        doneCurrent();
    }

    void Viewport3D::PrepareTextureThumbnails()
    {
        makeCurrent();
        m_doc->GetMaterials().EnsureAllThumbnails(this);
        doneCurrent();
        m_doc->NotifyThumbnailsReady();
    }

    void Viewport3D::GetCameraState(glm::vec3& pos, float& yaw, float& pitch) const
    {
        pos = m_camPos;
        yaw = m_yaw;
        pitch = m_pitch;
    }

    void Viewport3D::SetCameraState(const glm::vec3& pos, float yaw, float pitch)
    {
        m_camPos = pos;
        m_yaw = yaw;
        m_pitch = glm::clamp(pitch, -89.0f, 89.0f);
        update();
    }

    glm::vec3 Viewport3D::GetForward() const
    {
        float y = glm::radians(m_yaw);
        float p = glm::radians(m_pitch);
        return glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
    }

    void Viewport3D::ToggleMouseLook()
    {
        SetMouseLook(!m_mouseLook);
    }

    void Viewport3D::EnterPointPickMode()
    {
        m_pointPickMode = true;
        setCursor(Qt::CrossCursor);
    }

    void Viewport3D::SetMouseLook(bool enable)
    {
        if (m_mouseLook == enable)
            return;
        m_mouseLook = enable;
        if (m_mouseLook)
        {
            setFocus();
            setCursor(Qt::BlankCursor);
            QPoint center(width() / 2, height() / 2);
            QCursor::setPos(mapToGlobal(center));
            m_lastMouse = QPointF(center);
            m_flyTimer.start();
        }
        else
        {
            m_flyTimer.stop();
            m_keysDown.clear();
            unsetCursor();
        }
        update();
    }

    void Viewport3D::initializeGL()
    {
        initializeOpenGLFunctions();
        m_doc->GetMaterials().EnsureAllThumbnails(this);
        m_doc->NotifyThumbnailsReady();

        const char* vs = R"(
            #version 460 core
            layout(location = 0) in vec3 aPos;
            layout(location = 1) in vec3 aNormal;
            layout(location = 2) in vec2 aUV;
            layout(location = 3) in vec3 aColor;
            layout(location = 4) in float aAlpha;
            layout(location = 5) in vec2 aLMGridUV;
            layout(location = 6) in float aLMScale;
            uniform mat4 u_mvp;
            uniform int u_shaded;
            out vec3 vColor;
            out vec2 vUV;
            out float vAlpha;
            out vec2 vLMGridUV;
            out float vLMScale;
            void main()
            {
                gl_Position = u_mvp * vec4(aPos, 1.0);
                vUV = aUV;
                vAlpha = aAlpha;
                vLMGridUV = aLMGridUV;
                vLMScale = aLMScale;
                if (u_shaded == 1)
                {
                    vec3 lightDir = normalize(vec3(0.45, 0.85, 0.35));
                    float shade = 0.45 + 0.55 * max(dot(normalize(aNormal), lightDir), 0.0);
                    vColor = aColor * shade;
                }
                else
                {
                    vColor = aColor;
                }
            }
        )";

        const char* fs = R"(
            #version 460 core
            in vec3 vColor;
            in vec2 vUV;
            in float vAlpha;
            in vec2 vLMGridUV;
            in float vLMScale;
            uniform sampler2D u_tex;
            uniform int u_textured;
            uniform int u_alphaCutout;
            uniform float u_alpha;
            uniform int u_useVertAlpha;
            uniform int u_lmMode;
            out vec4 FragColor;
            void main()
            {
                if (u_lmMode == 1)
                {
                    vec3 lmCol = vec3(1.0, 0.92, 0.25);
                    if (vLMScale <= 0.5) lmCol = vec3(0.25, 0.30, 0.55);
                    else if (vLMScale < 16.0) lmCol = mix(vec3(1.0, 0.42, 0.18), vec3(1.0, 0.92, 0.25), clamp((vLMScale - 4.0) / 12.0, 0.0, 1.0));
                    else lmCol = mix(vec3(1.0, 0.92, 0.25), vec3(0.35, 0.55, 1.0), clamp((vLMScale - 16.0) / 32.0, 0.0, 1.0));

                    vec2 coord = vLMGridUV;
                    vec2 grid = abs(fract(coord - 0.5) - 0.5) / max(fwidth(coord), vec2(0.0001));
                    float line = min(grid.x, grid.y);
                    float lineFactor = 1.0 - min(line, 1.0);
                    vec3 col = mix(lmCol * vColor, vec3(0.08, 0.10, 0.22), lineFactor * 0.85);
                    FragColor = vec4(col, 1.0);
                }
                else if (u_textured == 1)
                {
                    vec4 tex = texture(u_tex, vUV);
                    if (u_alphaCutout == 1 && tex.a < 0.15) discard;
                    float a = (u_useVertAlpha == 1) ? vAlpha : 1.0;
                    FragColor = vec4(tex.rgb * vColor, tex.a * u_alpha * a);
                }
                else
                {
                    FragColor = vec4(vColor, u_alpha);
                }
            }
        )";

        m_shader.addShaderFromSourceCode(QOpenGLShader::Vertex, vs);
        m_shader.addShaderFromSourceCode(QOpenGLShader::Fragment, fs);
        m_shader.link();

        auto setupVAO = [&](GLuint& vao, GLuint& vbo)
        {
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &vbo);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex), reinterpret_cast<void*>(offsetof(PreviewVertex, pos)));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex),
                                  reinterpret_cast<void*>(offsetof(PreviewVertex, normal)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex), reinterpret_cast<void*>(offsetof(PreviewVertex, uv)));
            glEnableVertexAttribArray(3);
            glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex), reinterpret_cast<void*>(offsetof(PreviewVertex, color)));
            glEnableVertexAttribArray(4);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex),
                                  reinterpret_cast<void*>(offsetof(PreviewVertex, blendAlpha)));
            glEnableVertexAttribArray(5);
            glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex),
                                  reinterpret_cast<void*>(offsetof(PreviewVertex, lmGridUV)));
            glEnableVertexAttribArray(6);
            glVertexAttribPointer(6, 1, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex),
                                  reinterpret_cast<void*>(offsetof(PreviewVertex, lmScale)));
        };

        setupVAO(m_triVao, m_triVbo);
        setupVAO(m_dispBlendVao, m_dispBlendVbo);
        setupVAO(m_entSolidVao, m_entSolidVbo);
        setupVAO(m_lineVao, m_lineVbo);
        setupVAO(m_gridVao, m_gridVbo);
        setupVAO(m_overlayVao, m_overlayVbo);
        setupVAO(m_gizmoVao, m_gizmoVbo);
        setupVAO(m_spriteVao, m_spriteVbo);

        QImage bulb = CreateLightIconImage(QColor(255, 255, 255), 64);
        glGenTextures(1, &m_lightIconTex);
        glBindTexture(GL_TEXTURE_2D, m_lightIconTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, bulb.width(), bulb.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, bulb.constBits());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        std::vector<PreviewVertex> grid;
        for (int i = -32; i <= 32; ++i)
        {
            glm::vec3 col = (i == 0) ? glm::vec3(0.25f, 0.45f, 0.7f) : ((i % 4 == 0) ? glm::vec3(0.24f) : glm::vec3(0.16f));
            grid.push_back({glm::vec3(static_cast<float>(i), -0.002f, -32.0f), glm::vec3(0.0f), glm::vec2(0.0f), col});
            grid.push_back({glm::vec3(static_cast<float>(i), -0.002f, 32.0f), glm::vec3(0.0f), glm::vec2(0.0f), col});

            col = (i == 0) ? glm::vec3(0.7f, 0.25f, 0.25f) : ((i % 4 == 0) ? glm::vec3(0.24f) : glm::vec3(0.16f));
            grid.push_back({glm::vec3(-32.0f, -0.002f, static_cast<float>(i)), glm::vec3(0.0f), glm::vec2(0.0f), col});
            grid.push_back({glm::vec3(32.0f, -0.002f, static_cast<float>(i)), glm::vec3(0.0f), glm::vec2(0.0f), col});
        }
        m_gridCount = static_cast<GLsizei>(grid.size());
        glBindBuffer(GL_ARRAY_BUFFER, m_gridVbo);
        glBufferData(GL_ARRAY_BUFFER, grid.size() * sizeof(PreviewVertex), grid.data(), GL_STATIC_DRAW);

        m_meshesDirty = true;
    }

    void Viewport3D::DrawLightSprites(const glm::mat4& mvp)
    {
        glm::vec3 fwd = GetForward();
        glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 up = glm::normalize(glm::cross(right, fwd));

        std::vector<PreviewVertex> sprites;
        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!e.solids.empty() || !m_doc->IsEntityVisible(e) || !IsLightEntity(e, m_doc->GetEntityDefs()))
                continue;
            glm::vec3 col = ParseLightColor(e);
            float sz = 0.34f;
            glm::vec3 r = right * sz, u = up * sz;
            glm::vec3 c = e.origin;
            sprites.push_back({c - r - u, glm::vec3(0), {0, 1}, col});
            sprites.push_back({c + r - u, glm::vec3(0), {1, 1}, col});
            sprites.push_back({c + r + u, glm::vec3(0), {1, 0}, col});
            sprites.push_back({c - r - u, glm::vec3(0), {0, 1}, col});
            sprites.push_back({c + r + u, glm::vec3(0), {1, 0}, col});
            sprites.push_back({c - r + u, glm::vec3(0), {0, 0}, col});
        }
        if (sprites.empty())
            return;

        glBindBuffer(GL_ARRAY_BUFFER, m_spriteVbo);
        glBufferData(GL_ARRAY_BUFFER, sprites.size() * sizeof(PreviewVertex), sprites.data(), GL_DYNAMIC_DRAW);

        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        m_shader.setUniformValue("u_mvp", QMatrix4x4(glm::value_ptr(mvp)).transposed());
        m_shader.setUniformValue("u_shaded", 0);
        m_shader.setUniformValue("u_textured", 1);
        m_shader.setUniformValue("u_alphaCutout", 1);
        m_shader.setUniformValue("u_alpha", 1.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_lightIconTex);
        glBindVertexArray(m_spriteVao);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(sprites.size()));
        m_shader.setUniformValue("u_alphaCutout", 0);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
    }

    void Viewport3D::DrawGizmo(const glm::mat4& mvp)
    {
        if (m_doc->GetActiveTool() != EditorTool::Select)
            return;
        glm::vec3 bMin, bMax;
        if (!m_doc->GetSelectionBounds(bMin, bMax))
            return;

        glm::vec3 center = (bMin + bMax) * 0.5f;
        float dist = std::max(1.0f, glm::length(center - m_camPos));
        float len = dist * 0.16f;

        glm::vec3 cols[3] = {{0.95f, 0.25f, 0.25f}, {0.25f, 0.90f, 0.30f}, {0.25f, 0.50f, 0.98f}};
        if (m_gizmoAxis >= 0 && m_gizmoAxis < 3)
            cols[m_gizmoAxis] = glm::vec3(1.0f, 0.92f, 0.2f);

        std::vector<PreviewVertex> gLines, gTips;
        GizmoMode gm = m_doc->GetGizmoMode();

        if (gm == GizmoMode::Move || gm == GizmoMode::Scale)
        {
            for (int a = 0; a < 3; ++a)
            {
                glm::vec3 dir(0.0f);
                dir[a] = 1.0f;
                glm::vec3 tip = center + dir * len;
                gLines.push_back({center, glm::vec3(0), {0, 0}, cols[a]});
                gLines.push_back({tip, glm::vec3(0), {0, 0}, cols[a]});
                AppendSolidBox(gTips, tip, len * (gm == GizmoMode::Scale ? 0.08f : 0.055f), cols[a]);
            }
        }
        else
        {
            constexpr int SEGS = 32;
            for (int a = 0; a < 3; ++a)
            {
                glm::vec3 u(0.0f), v(0.0f);
                u[(a + 1) % 3] = 1.0f;
                v[(a + 2) % 3] = 1.0f;
                for (int i = 0; i < SEGS; ++i)
                {
                    float a0 = 2.0f * 3.14159265f * static_cast<float>(i) / static_cast<float>(SEGS);
                    float a1 = 2.0f * 3.14159265f * static_cast<float>(i + 1) / static_cast<float>(SEGS);
                    gLines.push_back({center + (u * std::cos(a0) + v * std::sin(a0)) * len, glm::vec3(0), {0, 0}, cols[a]});
                    gLines.push_back({center + (u * std::cos(a1) + v * std::sin(a1)) * len, glm::vec3(0), {0, 0}, cols[a]});
                }
            }
        }

        glDisable(GL_DEPTH_TEST);
        glLineWidth(2.5f);
        m_shader.setUniformValue("u_mvp", QMatrix4x4(glm::value_ptr(mvp)).transposed());
        m_shader.setUniformValue("u_shaded", 0);
        m_shader.setUniformValue("u_textured", 0);
        m_shader.setUniformValue("u_alpha", 1.0f);

        glBindBuffer(GL_ARRAY_BUFFER, m_gizmoVbo);
        glBufferData(GL_ARRAY_BUFFER, gLines.size() * sizeof(PreviewVertex), gLines.data(), GL_DYNAMIC_DRAW);
        glBindVertexArray(m_gizmoVao);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(gLines.size()));

        if (!gTips.empty())
        {
            glBufferData(GL_ARRAY_BUFFER, gTips.size() * sizeof(PreviewVertex), gTips.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(gTips.size()));
        }

        glLineWidth(1.0f);
        if (m_renderMode != RenderMode3D::Wireframe)
            glEnable(GL_DEPTH_TEST);
    }

    void Viewport3D::resizeGL(int, int)
    {
    }

    void Viewport3D::paintGL()
    {
        if (m_meshesDirty)
            RebuildMeshes();

        glDisable(GL_BLEND);
        if (m_renderMode == RenderMode3D::Wireframe)
        {
            glDisable(GL_DEPTH_TEST);
            glDepthMask(GL_FALSE);
        }
        else
        {
            glEnable(GL_DEPTH_TEST);
            glDepthMask(GL_TRUE);
            glDepthFunc(GL_LESS);
        }
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glClearColor(0.11f, 0.11f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float aspect = (height() > 0) ? (static_cast<float>(width()) / static_cast<float>(height())) : 1.0f;
        glm::mat4 proj = glm::perspective(glm::radians(70.0f), aspect, 0.1f, 1000.0f);
        glm::mat4 view = glm::lookAt(m_camPos, m_camPos + GetForward(), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 mvp = proj * view;

        m_shader.bind();
        m_shader.setUniformValue("u_mvp", QMatrix4x4(glm::value_ptr(mvp)).transposed());
        m_shader.setUniformValue("u_tex", 0);
        m_shader.setUniformValue("u_alpha", 1.0f);
        m_shader.setUniformValue("u_alphaCutout", 0);
        m_shader.setUniformValue("u_useVertAlpha", 0);
        m_shader.setUniformValue("u_lmMode", 0);

        m_shader.setUniformValue("u_shaded", 0);
        m_shader.setUniformValue("u_textured", 0);
        glBindVertexArray(m_gridVao);
        glDrawArrays(GL_LINES, 0, m_gridCount);

        if (!m_triBatches.empty() && m_renderMode != RenderMode3D::Wireframe)
        {
            glEnable(GL_DEPTH_TEST);
            glDepthMask(GL_TRUE);
            glDepthFunc(GL_LESS);
            glEnable(GL_CULL_FACE);
            m_shader.setUniformValue("u_shaded", 1);
            if (m_renderMode == RenderMode3D::Textured)
            {
                m_shader.setUniformValue("u_textured", 1);
                glBindVertexArray(m_triVao);
                glActiveTexture(GL_TEXTURE0);
                for (const auto& b : m_triBatches)
                {
                    bool toolMat = b.material.rfind("tools/", 0) == 0;
                    if (toolMat)
                    {
                        glEnable(GL_BLEND);
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                        glDepthMask(GL_FALSE);
                    }
                    GLuint tex = m_doc->GetMaterials().GetGLTexture(b.material, this);
                    glBindTexture(GL_TEXTURE_2D, tex);
                    glDrawArrays(GL_TRIANGLES, b.first, b.count);
                    if (toolMat)
                    {
                        glDepthMask(GL_TRUE);
                        glDisable(GL_BLEND);
                    }
                }
            }
            else if (m_renderMode == RenderMode3D::LightmapGrid)
            {
                m_shader.setUniformValue("u_lmMode", 1);
                m_shader.setUniformValue("u_textured", 0);
                glBindVertexArray(m_triVao);
                for (const auto& b : m_triBatches)
                    glDrawArrays(GL_TRIANGLES, b.first, b.count);
                m_shader.setUniformValue("u_lmMode", 0);
            }
            else
            {
                m_shader.setUniformValue("u_textured", 0);
                glBindVertexArray(m_triVao);
                for (const auto& b : m_triBatches)
                    glDrawArrays(GL_TRIANGLES, b.first, b.count);
            }
            glDisable(GL_CULL_FACE);
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glEnable(GL_DEPTH_TEST);
            glDepthMask(GL_TRUE);
            glDepthFunc(GL_LEQUAL);
            m_shader.setUniformValue("u_alphaCutout", 0);
            glBindVertexArray(m_triVao);
            for (const auto& b : m_triBatches)
                glDrawArrays(GL_TRIANGLES, b.first, b.count);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthFunc(GL_LESS);
            glEnable(GL_CULL_FACE);
        }

        if (!m_dispBlendBatches.empty() && m_renderMode == RenderMode3D::Textured)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthFunc(GL_LEQUAL);
            glDepthMask(GL_FALSE);
            m_shader.setUniformValue("u_shaded", 1);
            m_shader.setUniformValue("u_textured", 1);
            m_shader.setUniformValue("u_useVertAlpha", 1);
            m_shader.setUniformValue("u_alpha", 1.0f);
            glBindVertexArray(m_dispBlendVao);
            glActiveTexture(GL_TEXTURE0);
            for (const auto& b : m_dispBlendBatches)
            {
                glBindTexture(GL_TEXTURE_2D, m_doc->GetMaterials().GetGLTexture(b.material, this));
                glDrawArrays(GL_TRIANGLES, b.first, b.count);
            }
            m_shader.setUniformValue("u_useVertAlpha", 0);
            glDepthMask(GL_TRUE);
            glDepthFunc(GL_LESS);
            glDisable(GL_BLEND);
        }

        if (m_entSolidCount > 0)
        {
            m_shader.setUniformValue("u_shaded", 1);
            m_shader.setUniformValue("u_textured", 0);
            if (m_renderMode == RenderMode3D::LightmapGrid)
                m_shader.setUniformValue("u_lmMode", 1);
            glBindVertexArray(m_entSolidVao);
            glDrawArrays(GL_TRIANGLES, 0, m_entSolidCount);
            m_shader.setUniformValue("u_lmMode", 0);
        }

        if (m_lineCount > 0)
        {
            if (m_renderMode != RenderMode3D::Wireframe)
                glDepthFunc(GL_LEQUAL);
            m_shader.setUniformValue("u_shaded", 0);
            m_shader.setUniformValue("u_textured", 0);
            glBindVertexArray(m_lineVao);
            glDrawArrays(GL_LINES, 0, m_lineCount);
            if (m_renderMode != RenderMode3D::Wireframe)
                glDepthFunc(GL_LESS);
        }

        if (m_overlayCount > 0)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDisable(GL_CULL_FACE);
            glDepthMask(GL_FALSE);
            m_shader.setUniformValue("u_shaded", 0);
            m_shader.setUniformValue("u_textured", 0);
            m_shader.setUniformValue("u_alpha", 0.25f);
            glBindVertexArray(m_overlayVao);
            glDrawArrays(GL_TRIANGLES, 0, m_overlayCount);
            if (m_renderMode == RenderMode3D::Wireframe)
                glDepthMask(GL_FALSE);
            else
                glDepthMask(GL_TRUE);
            glEnable(GL_CULL_FACE);
            glDisable(GL_BLEND);
        }

        DrawLightSprites(mvp);
        DrawGizmo(mvp);

        glBindVertexArray(0);
        m_shader.release();
    }

    void Viewport3D::wheelEvent(QWheelEvent* event)
    {
        float step = (event->angleDelta().y() > 0) ? 0.8f : -0.8f;
        m_camPos += GetForward() * step;
        update();
    }

    void Viewport3D::focusOutEvent(QFocusEvent* event)
    {
        if (m_mouseLook)
            SetMouseLook(false);
        QOpenGLWidget::focusOutEvent(event);
    }

    void Viewport3D::keyPressEvent(QKeyEvent* event)
    {
        if (event->key() == Qt::Key_Escape)
        {
            if (m_mouseLook)
            {
                SetMouseLook(false);
                return;
            }
            if (m_blockDraggingFootprint || m_blockExtrudingHeight)
            {
                m_blockDraggingFootprint = false;
                m_blockExtrudingHeight = false;
                m_doc->ClearPendingBox();
                update();
                return;
            }
        }
        if (!(event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier)))
        {
            if (!m_mouseLook)
            {
                if (event->key() == Qt::Key_W)
                    m_doc->SetGizmoMode(GizmoMode::Move);
                else if (event->key() == Qt::Key_E)
                    m_doc->SetGizmoMode(GizmoMode::Rotate);
                else if (event->key() == Qt::Key_R)
                    m_doc->SetGizmoMode(GizmoMode::Scale);
            }
        }
        m_keysDown.insert(event->key());
        QOpenGLWidget::keyPressEvent(event);
    }

    void Viewport3D::keyReleaseEvent(QKeyEvent* event)
    {
        m_keysDown.remove(event->key());
        QOpenGLWidget::keyReleaseEvent(event);
    }
} // namespace Editor
