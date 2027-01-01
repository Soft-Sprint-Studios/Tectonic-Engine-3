/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QOpenGLFunctions_4_5_Core>
#include <QPixmap>
#include <QImage>
#include <QString>
#include <QStringList>
#include <unordered_map>
#include <string>
#include <vector>

namespace Editor
{
    struct MaterialEntry
    {
        std::string name;
        std::string diffusePath;
        GLuint glTex = 0;
        QPixmap thumbnail;
        QImage generatedImage;
    };

    class MaterialLibrary
    {
    public:
        void SetGameDirectory(const QString& dir);
        const QString& GetGameDirectory() const
        {
            return m_gameDir;
        }

        void ReloadDefinitions();
        void ReleaseGL(QOpenGLFunctions_4_5_Core* gl);
        void EnsureAllThumbnails(QOpenGLFunctions_4_5_Core* gl);

        GLuint GetGLTexture(const std::string& materialName, QOpenGLFunctions_4_5_Core* gl);
        QPixmap GetThumbnail(const std::string& materialName);
        QStringList GetMaterialNames() const;
        std::string ResolveMaterialName(const std::string& name) const;

    private:
        void EnsureFallbackGL(QOpenGLFunctions_4_5_Core* gl);
        GLuint LoadDDS(const std::string& fullPath, QOpenGLFunctions_4_5_Core* gl, QPixmap* outThumb);

        QString m_gameDir;
        std::unordered_map<std::string, MaterialEntry> m_materials;
        GLuint m_fallbackTex = 0;
        QPixmap m_fallbackThumb;
    };
} // namespace Editor
