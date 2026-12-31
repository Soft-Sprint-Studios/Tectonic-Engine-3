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
