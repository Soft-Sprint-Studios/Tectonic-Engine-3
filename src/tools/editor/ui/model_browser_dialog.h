/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QOpenGLFunctions_4_5_Core>
#include <QPixmap>
#include <QString>
#include <QTimer>
#include <vector>

class QOffscreenSurface;
class QOpenGLContext;
class QOpenGLFramebufferObject;
class QOpenGLShaderProgram;

namespace Editor
{
    class ModelLibrary;
    class MaterialLibrary;
    struct EditorModelMesh;

    class ModelBrowserDialog : public QDialog
    {
        Q_OBJECT

    public:
        ModelBrowserDialog(ModelLibrary& models, MaterialLibrary& mats, const QString& currentModel, QWidget* parent = nullptr);
        ~ModelBrowserDialog() override;

        QString GetSelectedModel() const
        {
            return m_selected;
        }

    private slots:
        void ApplyFilter(const QString& filter);
        void RenderNextBatch();

    private:
        void Populate();
        bool InitGL();
        void CleanupGL();
        QPixmap RenderModelThumbnail(const EditorModelMesh& mesh);
        GLuint UploadRGBA(int width, int height, const uint8_t* rgba);

        ModelLibrary& m_models;
        MaterialLibrary& m_mats;
        QLineEdit* m_filter = nullptr;
        QListWidget* m_list = nullptr;
        QString m_selected;
        QPixmap m_placeholder;

        std::vector<QListWidgetItem*> m_pendingItems;
        QTimer* m_renderTimer = nullptr;

        QOffscreenSurface* m_surface = nullptr;
        QOpenGLContext* m_context = nullptr;
        QOpenGLFunctions_4_5_Core* m_gl = nullptr;
        QOpenGLFramebufferObject* m_fbo = nullptr;
        QOpenGLShaderProgram* m_shader = nullptr;
        GLuint m_vao = 0;
        GLuint m_vbo = 0;
        GLuint m_ebo = 0;
        bool m_glInitialized = false;
        bool m_glFailed = false;
    };
} // namespace Editor
