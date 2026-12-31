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
#include "model_browser_dialog.h"
#include "material_library.h"
#include "model_library.h"
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHash>
#include <QImage>
#include <QLabel>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFramebufferObjectFormat>
#include <QOpenGLShaderProgram>
#include <QSurfaceFormat>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Editor
{
    namespace
    {
        constexpr int kThumbSize = 144;

        struct ThumbVertex
        {
            glm::vec3 pos;
            glm::vec3 normal;
            glm::vec2 uv;
        };

        struct CachedThumb
        {
            qint64 mtimeMs = 0;
            QPixmap pixmap;
        };

        QHash<QString, CachedThumb>& GetThumbCache()
        {
            static QHash<QString, CachedThumb> s_cache;
            return s_cache;
        }

        class ContextRestorer
        {
        public:
            ContextRestorer(QOpenGLContext* ctx, QSurface* surf)
                : m_prevCtx(QOpenGLContext::currentContext()), m_prevSurf(m_prevCtx ? m_prevCtx->surface() : nullptr), m_curCtx(ctx)
            {
                m_active = (m_curCtx && surf && m_curCtx->makeCurrent(surf));
            }

            ~ContextRestorer()
            {
                if (!m_active)
                    return;
                if (m_prevCtx && m_prevSurf)
                    m_prevCtx->makeCurrent(m_prevSurf);
                else
                    m_curCtx->doneCurrent();
            }

            bool IsActive() const
            {
                return m_active;
            }

        private:
            QOpenGLContext* m_prevCtx = nullptr;
            QSurface* m_prevSurf = nullptr;
            QOpenGLContext* m_curCtx = nullptr;
            bool m_active = false;
        };

        QPixmap MakePlaceholderPixmap()
        {
            QImage img(kThumbSize, kThumbSize, QImage::Format_RGBA8888);
            img.fill(QColor(46, 46, 51));
            return QPixmap::fromImage(img);
        }
    } // namespace

    ModelBrowserDialog::ModelBrowserDialog(ModelLibrary& models, MaterialLibrary& mats, const QString& currentModel, QWidget* parent)
        : QDialog(parent), m_models(models), m_mats(mats), m_selected(currentModel)
    {
        setWindowTitle("Model Browser");
        resize(920, 620);

        m_placeholder = MakePlaceholderPixmap();

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(8, 8, 8, 8);
        root->setSpacing(6);

        m_list = new QListWidget(this);
        m_list->setViewMode(QListWidget::IconMode);
        m_list->setIconSize(QSize(kThumbSize, kThumbSize));
        m_list->setGridSize(QSize(kThumbSize + 20, kThumbSize + 34));
        m_list->setResizeMode(QListWidget::Adjust);
        m_list->setMovement(QListWidget::Static);
        m_list->setUniformItemSizes(true);
        m_list->setWordWrap(false);
        m_list->setSpacing(4);
        m_list->setStyleSheet("QListWidget { background: #26262a; border: 1px solid #3c3c44; outline: 0; }"
                              "QListWidget::item { color: #dcdce2; padding: 4px; border-radius: 3px; }"
                              "QListWidget::item:hover { background: #36363e; }"
                              "QListWidget::item:selected { background: #5a3c24; border: 1px solid #e67828; color: #ffffff; }");
        root->addWidget(m_list, 1);

        auto* bottomRow = new QHBoxLayout();
        bottomRow->addWidget(new QLabel("Filter:", this));
        m_filter = new QLineEdit(this);
        m_filter->setPlaceholderText("Filter models...");
        m_filter->setClearButtonEnabled(true);
        bottomRow->addWidget(m_filter, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        bottomRow->addWidget(buttons);
        root->addLayout(bottomRow);

        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(m_filter, &QLineEdit::textChanged, this, &ModelBrowserDialog::ApplyFilter);
        connect(m_list, &QListWidget::currentItemChanged, this,
                [this](QListWidgetItem* item, QListWidgetItem*)
                {
                    if (item)
                        m_selected = item->data(Qt::UserRole).toString();
                });
        connect(m_list, &QListWidget::itemDoubleClicked, this,
                [this](QListWidgetItem* item)
                {
                    if (item)
                    {
                        m_selected = item->data(Qt::UserRole).toString();
                        accept();
                    }
                });

        m_renderTimer = new QTimer(this);
        m_renderTimer->setInterval(0);
        connect(m_renderTimer, &QTimer::timeout, this, &ModelBrowserDialog::RenderNextBatch);

        Populate();
    }

    ModelBrowserDialog::~ModelBrowserDialog()
    {
        if (m_renderTimer)
            m_renderTimer->stop();
        CleanupGL();
    }

    void ModelBrowserDialog::Populate()
    {
        m_list->clear();
        m_pendingItems.clear();

        QString gameDir = m_mats.GetGameDirectory();
        if (gameDir.isEmpty())
            return;

        QDir baseDir(gameDir);
        QDir modelsDir(baseDir.filePath("models"));
        if (!modelsDir.exists())
            return;

        struct ModelFileEntry
        {
            QString absPath;
            QString relPath;
            QString displayName;
            qint64 mtimeMs = 0;
        };

        std::vector<ModelFileEntry> entries;
        QDirIterator it(modelsDir.absolutePath(), {"*.glb", "*.GLB"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext())
        {
            QString absPath = it.next();
            QString relPath = QDir::fromNativeSeparators(baseDir.relativeFilePath(absPath));
            QString displayName = QDir::fromNativeSeparators(modelsDir.relativeFilePath(absPath));
            qint64 mtimeMs = QFileInfo(absPath).lastModified().toMSecsSinceEpoch();
            entries.push_back({absPath, relPath, displayName, mtimeMs});
        }

        std::sort(entries.begin(), entries.end(), [](const ModelFileEntry& a, const ModelFileEntry& b)
                  { return QString::compare(a.displayName, b.displayName, Qt::CaseInsensitive) < 0; });

        QString normalizedSel = QDir::fromNativeSeparators(m_selected);
        auto& cache = GetThumbCache();
        QListWidgetItem* selectedItem = nullptr;

        for (const auto& entry : entries)
        {
            auto* item = new QListWidgetItem(entry.displayName, m_list);
            item->setData(Qt::UserRole, entry.relPath);
            item->setData(Qt::UserRole + 1, entry.absPath);
            item->setData(Qt::UserRole + 2, entry.mtimeMs);
            item->setToolTip(entry.relPath);
            item->setTextAlignment(Qt::AlignHCenter | Qt::AlignTop);

            auto cit = cache.constFind(entry.absPath);
            if (cit != cache.constEnd() && cit->mtimeMs == entry.mtimeMs && !cit->pixmap.isNull())
            {
                item->setIcon(QIcon(cit->pixmap));
            }
            else
            {
                item->setIcon(QIcon(m_placeholder));
                m_pendingItems.push_back(item);
            }

            if (!normalizedSel.isEmpty() && QString::compare(entry.relPath, normalizedSel, Qt::CaseInsensitive) == 0)
                selectedItem = item;
        }

        if (selectedItem)
        {
            m_list->setCurrentItem(selectedItem);
            m_list->scrollToItem(selectedItem, QAbstractItemView::PositionAtCenter);
        }

        if (!m_pendingItems.empty())
            m_renderTimer->start();
    }

    void ModelBrowserDialog::ApplyFilter(const QString& filter)
    {
        for (int i = 0; i < m_list->count(); ++i)
        {
            QListWidgetItem* item = m_list->item(i);
            bool match = filter.isEmpty() || item->data(Qt::UserRole).toString().contains(filter, Qt::CaseInsensitive);
            item->setHidden(!match);
        }
    }

    bool ModelBrowserDialog::InitGL()
    {
        if (m_glInitialized)
            return true;
        if (m_glFailed)
            return false;

        QSurfaceFormat fmt;
        fmt.setRenderableType(QSurfaceFormat::OpenGL);
        fmt.setVersion(4, 6);
        fmt.setProfile(QSurfaceFormat::CoreProfile);
        fmt.setDepthBufferSize(24);
        fmt.setSamples(0);

        m_surface = new QOffscreenSurface();
        m_surface->setFormat(fmt);
        m_surface->create();
        if (!m_surface->isValid())
        {
            m_glFailed = true;
            return false;
        }

        m_context = new QOpenGLContext();
        m_context->setFormat(fmt);
        if (!m_context->create())
        {
            m_glFailed = true;
            return false;
        }

        ContextRestorer guard(m_context, m_surface);
        if (!guard.IsActive())
        {
            m_glFailed = true;
            return false;
        }

        m_gl = new QOpenGLFunctions_4_5_Core();
        if (!m_gl->initializeOpenGLFunctions())
        {
            m_glFailed = true;
            return false;
        }

        QOpenGLFramebufferObjectFormat fboFmt;
        fboFmt.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        fboFmt.setInternalTextureFormat(GL_RGBA8);
        m_fbo = new QOpenGLFramebufferObject(kThumbSize, kThumbSize, fboFmt);
        if (!m_fbo->isValid())
        {
            m_glFailed = true;
            return false;
        }

        const char* vs = R"(
            #version 460 core
            layout(location = 0) in vec3 aPos;
            layout(location = 1) in vec3 aNormal;
            layout(location = 2) in vec2 aUV;
            uniform mat4 u_mvp;
            out vec3 vPos;
            out vec3 vNormal;
            out vec2 vUV;
            void main()
            {
                vPos = aPos;
                vNormal = aNormal;
                vUV = aUV;
                gl_Position = u_mvp * vec4(aPos, 1.0);
            }
        )";

        const char* fs = R"(
            #version 460 core
            in vec3 vPos;
            in vec3 vNormal;
            in vec2 vUV;
            uniform sampler2D u_tex;
            uniform int u_hasTex;
            uniform vec3 u_camPos;
            out vec4 FragColor;
            void main()
            {
                vec4 base = (u_hasTex == 1) ? texture(u_tex, vUV) : vec4(0.76, 0.76, 0.78, 1.0);
                if (base.a < 0.1)
                {
                    discard;
                }

                float nLen = length(vNormal);
                vec3 N = (nLen > 0.0001) ? (vNormal / nLen) : normalize(cross(dFdx(vPos), dFdy(vPos)));
                if (!gl_FrontFacing)
                {
                    N = -N;
                }

                vec3 keyDir  = normalize(vec3(0.55, 0.75, 0.65));
                vec3 fillDir = normalize(vec3(-0.65, 0.25, -0.35));
                float keyDiff  = max(dot(N, keyDir), 0.0);
                float fillDiff = max(dot(N, fillDir), 0.0);
                float amb = max(N.y, 0.0) * 0.14 + 0.22;

                vec3 V = normalize(u_camPos - vPos);
                vec3 H = normalize(keyDir + V);
                float spec = pow(max(dot(N, H), 0.0), 32.0) * 0.16;

                vec3 lit = base.rgb * (vec3(amb) + vec3(0.86, 0.85, 0.83) * keyDiff + vec3(0.32, 0.36, 0.42) * fillDiff) + vec3(spec);
                FragColor = vec4(lit, 1.0);
            }
        )";

        m_shader = new QOpenGLShaderProgram();
        if (!m_shader->addShaderFromSourceCode(QOpenGLShader::Vertex, vs) ||
            !m_shader->addShaderFromSourceCode(QOpenGLShader::Fragment, fs) || !m_shader->link())
        {
            m_glFailed = true;
            return false;
        }

        m_gl->glGenVertexArrays(1, &m_vao);
        m_gl->glGenBuffers(1, &m_vbo);
        m_gl->glGenBuffers(1, &m_ebo);

        m_gl->glBindVertexArray(m_vao);
        m_gl->glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        m_gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);

        m_gl->glEnableVertexAttribArray(0);
        m_gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ThumbVertex), reinterpret_cast<void*>(offsetof(ThumbVertex, pos)));
        m_gl->glEnableVertexAttribArray(1);
        m_gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ThumbVertex), reinterpret_cast<void*>(offsetof(ThumbVertex, normal)));
        m_gl->glEnableVertexAttribArray(2);
        m_gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(ThumbVertex), reinterpret_cast<void*>(offsetof(ThumbVertex, uv)));

        m_gl->glBindVertexArray(0);

        m_glInitialized = true;
        return true;
    }

    void ModelBrowserDialog::CleanupGL()
    {
        if (m_context && m_surface)
        {
            ContextRestorer guard(m_context, m_surface);
            if (guard.IsActive() && m_gl)
            {
                if (m_vao)
                {
                    m_gl->glDeleteVertexArrays(1, &m_vao);
                    m_vao = 0;
                }
                if (m_vbo)
                {
                    m_gl->glDeleteBuffers(1, &m_vbo);
                    m_vbo = 0;
                }
                if (m_ebo)
                {
                    m_gl->glDeleteBuffers(1, &m_ebo);
                    m_ebo = 0;
                }
                delete m_shader;
                m_shader = nullptr;
                delete m_fbo;
                m_fbo = nullptr;
            }
        }
        delete m_gl;
        m_gl = nullptr;
        delete m_context;
        m_context = nullptr;
        delete m_surface;
        m_surface = nullptr;
        m_glInitialized = false;
    }

    GLuint ModelBrowserDialog::UploadRGBA(int width, int height, const uint8_t* rgba)
    {
        if (!rgba || width <= 0 || height <= 0)
            return 0;
        GLuint tex = 0;
        m_gl->glGenTextures(1, &tex);
        m_gl->glBindTexture(GL_TEXTURE_2D, tex);
        m_gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        m_gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        m_gl->glGenerateMipmap(GL_TEXTURE_2D);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        return tex;
    }

    QPixmap ModelBrowserDialog::RenderModelThumbnail(const EditorModelMesh& mesh)
    {
        if (!mesh.valid || mesh.positions.empty() || mesh.primitives.empty())
            return m_placeholder;
        if (mesh.mins.x > mesh.maxs.x || mesh.mins.y > mesh.maxs.y || mesh.mins.z > mesh.maxs.z)
            return m_placeholder;

        std::vector<ThumbVertex> verts(mesh.positions.size());
        for (size_t i = 0; i < mesh.positions.size(); ++i)
        {
            verts[i].pos = mesh.positions[i];
            verts[i].normal = (i < mesh.normals.size()) ? mesh.normals[i] : glm::vec3(0.0f);
            verts[i].uv = (i < mesh.uvs.size()) ? mesh.uvs[i] : glm::vec2(0.0f);
        }

        m_fbo->bind();
        m_gl->glViewport(0, 0, kThumbSize, kThumbSize);
        m_gl->glEnable(GL_DEPTH_TEST);
        m_gl->glDepthMask(GL_TRUE);
        m_gl->glDisable(GL_CULL_FACE);
        m_gl->glDisable(GL_BLEND);
        m_gl->glClearColor(0.18f, 0.18f, 0.20f, 1.0f);
        m_gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::vec3 center = (mesh.mins + mesh.maxs) * 0.5f;
        glm::vec3 extent = mesh.maxs - mesh.mins;
        float radius = std::max(0.01f, glm::length(extent) * 0.5f);
        glm::vec3 viewDir = glm::normalize(glm::vec3(1.0f, 0.55f, 1.0f));
        float dist = (radius / std::sin(glm::radians(19.0f))) * 1.08f;
        glm::vec3 camPos = center + viewDir * dist;

        float nearPlane = std::max(0.001f, dist - radius * 2.5f);
        float farPlane = dist + radius * 2.5f;
        glm::mat4 proj = glm::perspective(glm::radians(38.0f), 1.0f, nearPlane, farPlane);
        glm::mat4 view = glm::lookAt(camPos, center, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 mvp = proj * view;

        m_shader->bind();
        m_gl->glUniformMatrix4fv(m_shader->uniformLocation("u_mvp"), 1, GL_FALSE, glm::value_ptr(mvp));
        m_shader->setUniformValue("u_camPos", camPos.x, camPos.y, camPos.z);
        m_shader->setUniformValue("u_tex", 0);

        m_gl->glBindVertexArray(m_vao);
        m_gl->glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        m_gl->glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size() * sizeof(ThumbVertex)), verts.data(), GL_DYNAMIC_DRAW);

        m_gl->glActiveTexture(GL_TEXTURE0);
        std::vector<GLuint> tempFallbackTex;

        for (const auto& prim : mesh.primitives)
        {
            if (prim.indices.empty())
                continue;

            GLuint tex = 0;
            if (!prim.materialName.empty())
            {
                std::string lookupName = "models/" + mesh.modelStem + "/" + prim.materialName;
                QPixmap pm = m_mats.GetThumbnail(lookupName);
                if (!pm.isNull())
                {
                    QImage rgba = pm.toImage().convertToFormat(QImage::Format_RGBA8888);
                    tex = UploadRGBA(rgba.width(), rgba.height(), rgba.constBits());
                    if (tex != 0)
                        tempFallbackTex.push_back(tex);
                }
            }

            if (tex != 0)
            {
                m_gl->glBindTexture(GL_TEXTURE_2D, tex);
                m_shader->setUniformValue("u_hasTex", 1);
            }
            else
            {
                m_shader->setUniformValue("u_hasTex", 0);
            }

            m_gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
            m_gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(prim.indices.size() * sizeof(uint32_t)),
                               prim.indices.data(), GL_DYNAMIC_DRAW);
            m_gl->glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(prim.indices.size()), GL_UNSIGNED_INT, nullptr);
        }

        m_gl->glBindVertexArray(0);
        m_shader->release();
        m_fbo->release();

        for (GLuint tex : tempFallbackTex)
            m_gl->glDeleteTextures(1, &tex);

        return QPixmap::fromImage(m_fbo->toImage());
    }

    void ModelBrowserDialog::RenderNextBatch()
    {
        if (m_pendingItems.empty())
        {
            m_renderTimer->stop();
            return;
        }
        if (!InitGL())
        {
            m_renderTimer->stop();
            return;
        }

        ContextRestorer guard(m_context, m_surface);
        if (!guard.IsActive())
        {
            m_renderTimer->stop();
            return;
        }

        auto& cache = GetThumbCache();
        constexpr int kBatchCount = 4;
        int rendered = 0;

        while (!m_pendingItems.empty() && rendered < kBatchCount)
        {
            QListWidgetItem* item = m_pendingItems.front();
            m_pendingItems.erase(m_pendingItems.begin());

            QString relPath = item->data(Qt::UserRole).toString();
            QString absPath = item->data(Qt::UserRole + 1).toString();
            qint64 mtimeMs = item->data(Qt::UserRole + 2).toLongLong();

            const EditorModelMesh* mesh = m_models.GetModel(relPath.toStdString());
            QPixmap pm = mesh ? RenderModelThumbnail(*mesh) : m_placeholder;
            item->setIcon(QIcon(pm));
            cache.insert(absPath, {mtimeMs, pm});
            ++rendered;
        }

        if (m_pendingItems.empty())
            m_renderTimer->stop();
    }
} // namespace Editor
