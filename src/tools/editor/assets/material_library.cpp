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
#include "material_library.h"
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QFont>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>

#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif
#ifndef GL_COMPRESSED_RED_RGTC1
#define GL_COMPRESSED_RED_RGTC1 0x8DBB
#define GL_COMPRESSED_RG_RGTC2 0x8DBD
#endif
#ifndef GL_COMPRESSED_RGBA_BPTC_UNORM
#define GL_COMPRESSED_RGBA_BPTC_UNORM 0x8E8C
#define GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM 0x8E8D
#endif
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif

namespace Editor
{
    namespace
    {
        std::string ToLower(std::string s)
        {
            std::replace(s.begin(), s.end(), '\\', '/');
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        bool EndsWith(const std::string& s, const std::string& suffix)
        {
            return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        QImage MakeToolTexture(const QColor& base, const char* label)
        {
            QImage img(128, 128, QImage::Format_RGBA8888);
            QColor fill = base;
            fill.setAlpha(110);
            img.fill(fill);
            QPainter painter(&img);
            QFont font = painter.font();
            font.setBold(true);
            font.setPixelSize(24);
            painter.setFont(font);
            painter.setPen(QColor(255, 255, 255, 255));
            painter.drawText(img.rect(), Qt::AlignCenter, QString::fromUtf8(label));
            painter.end();
            return img;
        }
    } // namespace

    void MaterialLibrary::SetGameDirectory(const QString& dir)
    {
        m_gameDir = dir;
        ReloadDefinitions();
    }

    void MaterialLibrary::ReloadDefinitions()
    {
        m_materials.clear();

        auto ensureTool = [&](const char* name, const QColor& base, const char* label)
        {
            MaterialEntry e;
            e.name = name;
            e.generatedImage = MakeToolTexture(base, label);
            if (e.name == "tools/nodraw")
            {
                for (int y = 0; y < e.generatedImage.height(); ++y)
                {
                    for (int x = 0; x < e.generatedImage.width(); ++x)
                    {
                        QColor c = e.generatedImage.pixelColor(x, y);
                        c.setAlpha(255);
                        e.generatedImage.setPixelColor(x, y, c);
                    }
                }
            }
            e.thumbnail = QPixmap::fromImage(e.generatedImage);
            m_materials[e.name] = e;
        };
        ensureTool("tools/nodraw", QColor(255, 140, 0), "NODRAW");
        ensureTool("tools/trigger", QColor(200, 80, 255), "TRIGGER");
        ensureTool("tools/clip", QColor(255, 70, 70), "CLIP");
        ensureTool("tools/water", QColor(60, 160, 255), "WATER");

        if (m_fallbackThumb.isNull())
        {
            QImage img(32, 32, QImage::Format_RGBA8888);
            for (int y = 0; y < 32; ++y)
            {
                for (int x = 0; x < 32; ++x)
                {
                    bool pink = (((x / 4) + (y / 4)) % 2) == 0;
                    img.setPixelColor(x, y, pink ? QColor(255, 0, 255) : QColor(0, 0, 0));
                }
            }
            m_fallbackThumb = QPixmap::fromImage(img.scaled(64, 64));
        }

        if (m_gameDir.isEmpty())
            return;

        QDir texDir(QDir(m_gameDir).filePath("textures"));
        if (!texDir.exists())
            return;

        QDirIterator it(texDir.absolutePath(), {"*.dds"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext())
        {
            QString absPath = it.next();
            QString relPath = texDir.relativeFilePath(absPath);
            std::string relLow = ToLower(relPath.toStdString());

            if (relLow.rfind("skybox/", 0) == 0 || relLow.rfind("interiors/", 0) == 0)
                continue;

            size_t dot = relLow.find_last_of('.');
            if (dot == std::string::npos)
                continue;
            std::string ext = relLow.substr(dot);
            std::string stem = relLow.substr(0, dot);

            if (EndsWith(stem, "_normal") || EndsWith(stem, "_mrao") || EndsWith(stem, "_dudv") || EndsWith(stem, "_specular") ||
                EndsWith(stem, "_height") || EndsWith(stem, "_flow"))
            {
                continue;
            }

            std::string matName = EndsWith(stem, "_diffuse") ? stem.substr(0, stem.size() - 8) : stem;
            auto& entry = m_materials[matName];
            entry.name = matName;
            if (entry.diffusePath.empty() || EndsWith(stem, "_diffuse") || ext == ".dds")
                entry.diffusePath = absPath.toStdString();
        }
    }

    void MaterialLibrary::ReleaseGL(QOpenGLFunctions_4_5_Core* gl)
    {
        if (!gl)
            return;
        for (auto& [k, e] : m_materials)
        {
            if (e.glTex)
            {
                gl->glDeleteTextures(1, &e.glTex);
                e.glTex = 0;
            }
        }
        if (m_fallbackTex)
        {
            gl->glDeleteTextures(1, &m_fallbackTex);
            m_fallbackTex = 0;
        }
    }

    void MaterialLibrary::EnsureAllThumbnails(QOpenGLFunctions_4_5_Core* gl)
    {
        if (!gl)
            return;
        for (auto& [name, entry] : m_materials)
            if (entry.glTex == 0 && !entry.diffusePath.empty())
                entry.glTex = LoadDDS(entry.diffusePath, gl, &entry.thumbnail);
    }

    void MaterialLibrary::EnsureFallbackGL(QOpenGLFunctions_4_5_Core* gl)
    {
        if (m_fallbackTex != 0)
            return;

        const int sz = 32;
        const int chk = 4;
        std::vector<uint8_t> data(sz * sz * 4);
        for (int y = 0; y < sz; ++y)
        {
            for (int x = 0; x < sz; ++x)
            {
                bool pink = (((x / chk) + (y / chk)) % 2) == 0;
                int idx = (y * sz + x) * 4;
                data[idx + 0] = pink ? 255 : 0;
                data[idx + 1] = 0;
                data[idx + 2] = pink ? 255 : 0;
                data[idx + 3] = 255;
            }
        }

        gl->glGenTextures(1, &m_fallbackTex);
        gl->glBindTexture(GL_TEXTURE_2D, m_fallbackTex);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, sz, sz, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
        gl->glGenerateMipmap(GL_TEXTURE_2D);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }

    GLuint MaterialLibrary::LoadDDS(const std::string& fullPath, QOpenGLFunctions_4_5_Core* gl, QPixmap* outThumb)
    {
        std::ifstream file(fullPath, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            qWarning() << "MaterialLibrary: DDS not found:" << QString::fromStdString(fullPath);
            return 0;
        }
        size_t sz = static_cast<size_t>(file.tellg());
        if (sz < 128)
            return 0;
        std::vector<uint8_t> buf(sz);
        file.seekg(0);
        file.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(sz));

        if (std::strncmp(reinterpret_cast<const char*>(buf.data()), "DDS ", 4) != 0)
            return 0;

        uint32_t h = *reinterpret_cast<uint32_t*>(&buf[12]);
        uint32_t w = *reinterpret_cast<uint32_t*>(&buf[16]);
        uint32_t mipCount = std::max(1u, *reinterpret_cast<uint32_t*>(&buf[28]));
        uint32_t pfFlags = *reinterpret_cast<uint32_t*>(&buf[80]);
        uint32_t fourCC = *reinterpret_cast<uint32_t*>(&buf[84]);
        uint32_t bpp = *reinterpret_cast<uint32_t*>(&buf[88]);
        uint32_t rMask = *reinterpret_cast<uint32_t*>(&buf[92]);

        size_t offset = 128;
        bool compressed = true;
        GLenum fmt = GL_RGBA8;
        GLenum srcFmt = GL_RGBA;
        uint32_t blockSize = 16;

        if ((pfFlags & 0x4) && fourCC == 0x30315844 && sz >= 148)
        {
            uint32_t dxgi = *reinterpret_cast<uint32_t*>(&buf[128]);
            offset = 148;
            if (dxgi >= 70 && dxgi <= 72)
            {
                fmt = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
                blockSize = 8;
            }
            else if (dxgi >= 73 && dxgi <= 75)
            {
                fmt = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
                blockSize = 16;
            }
            else if (dxgi >= 76 && dxgi <= 78)
            {
                fmt = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
                blockSize = 16;
            }
            else if (dxgi >= 79 && dxgi <= 81)
            {
                fmt = GL_COMPRESSED_RED_RGTC1;
                blockSize = 8;
            }
            else if (dxgi >= 82 && dxgi <= 84)
            {
                fmt = GL_COMPRESSED_RG_RGTC2;
                blockSize = 16;
            }
            else if (dxgi == 98 || dxgi == 97)
            {
                fmt = GL_COMPRESSED_RGBA_BPTC_UNORM;
                blockSize = 16;
            }
            else if (dxgi == 99)
            {
                fmt = GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM;
                blockSize = 16;
            }
            else if (dxgi >= 27 && dxgi <= 32)
            {
                compressed = false;
                fmt = GL_RGBA8;
                srcFmt = GL_RGBA;
                bpp = 32;
            }
            else if (dxgi == 87 || dxgi == 88 || dxgi == 90 || dxgi == 91)
            {
                compressed = false;
                fmt = GL_RGBA8;
                srcFmt = GL_BGRA;
                bpp = 32;
            }
            else
            {
                qWarning() << "MaterialLibrary: Unsupported DXGI format" << dxgi << "in" << QString::fromStdString(fullPath);
                return 0;
            }
        }
        else if (pfFlags & 0x4)
        {
            if (fourCC == 0x31545844)
            {
                fmt = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
                blockSize = 8;
            }
            else if (fourCC == 0x33545844)
            {
                fmt = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
                blockSize = 16;
            }
            else if (fourCC == 0x35545844)
            {
                fmt = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
                blockSize = 16;
            }
            else if (fourCC == 0x31495441 || fourCC == 0x55344342)
            {
                fmt = GL_COMPRESSED_RED_RGTC1;
                blockSize = 8;
            }
            else if (fourCC == 0x32495441 || fourCC == 0x55354342)
            {
                fmt = GL_COMPRESSED_RG_RGTC2;
                blockSize = 16;
            }
            else
            {
                qWarning() << "MaterialLibrary: Unsupported FourCC" << Qt::hex << fourCC << "in" << QString::fromStdString(fullPath);
                return 0;
            }
        }
        else
        {
            compressed = false;
            fmt = GL_RGBA8;
            srcFmt = (rMask == 0x00FF0000) ? GL_BGRA : GL_RGBA;
        }

        GLuint tex = 0;
        gl->glGenTextures(1, &tex);
        gl->glBindTexture(GL_TEXTURE_2D, tex);

        uint32_t mw = w, mh = h;
        uint32_t uploadedMips = 0;
        uint32_t thumbMip = 0, thumbW = w, thumbH = h;

        for (uint32_t i = 0; i < mipCount; ++i)
        {
            uint32_t levelSize = 0;
            if (compressed)
            {
                levelSize = ((mw + 3) / 4) * ((mh + 3) / 4) * blockSize;
                if (offset + levelSize > buf.size())
                    break;
                gl->glCompressedTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(i), fmt, static_cast<GLsizei>(mw), static_cast<GLsizei>(mh), 0,
                                           static_cast<GLsizei>(levelSize), buf.data() + offset);
            }
            else if (bpp == 24)
            {
                levelSize = mw * mh * 3;
                if (offset + levelSize > buf.size())
                    break;
                std::vector<uint8_t> rgba(static_cast<size_t>(mw) * mh * 4);
                const uint8_t* src = buf.data() + offset;
                bool bgr = (rMask == 0x00FF0000);
                for (size_t p = 0; p < static_cast<size_t>(mw) * mh; ++p)
                {
                    rgba[p * 4 + 0] = bgr ? src[p * 3 + 2] : src[p * 3 + 0];
                    rgba[p * 4 + 1] = src[p * 3 + 1];
                    rgba[p * 4 + 2] = bgr ? src[p * 3 + 0] : src[p * 3 + 2];
                    rgba[p * 4 + 3] = 255;
                }
                gl->glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(i), GL_RGBA8, static_cast<GLsizei>(mw), static_cast<GLsizei>(mh), 0,
                                 GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            }
            else
            {
                levelSize = mw * mh * 4;
                if (offset + levelSize > buf.size())
                    break;
                gl->glTexImage2D(GL_TEXTURE_2D, static_cast<GLint>(i), GL_RGBA8, static_cast<GLsizei>(mw), static_cast<GLsizei>(mh), 0,
                                 srcFmt, GL_UNSIGNED_BYTE, buf.data() + offset);
            }

            if (mw >= 64 && mh >= 64)
            {
                thumbMip = i;
                thumbW = mw;
                thumbH = mh;
            }
            offset += levelSize;
            mw = std::max(1u, mw / 2);
            mh = std::max(1u, mh / 2);
            ++uploadedMips;
        }

        if (uploadedMips == 0)
        {
            gl->glDeleteTextures(1, &tex);
            return 0;
        }

        if (uploadedMips == 1)
            gl->glGenerateMipmap(GL_TEXTURE_2D);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl->glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16.0f);

        if (outThumb && thumbW > 0 && thumbH > 0)
        {
            std::vector<uint8_t> rgba(static_cast<size_t>(thumbW) * thumbH * 4);
            gl->glGetTexImage(GL_TEXTURE_2D, static_cast<GLint>(thumbMip), GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            QImage img(rgba.data(), static_cast<int>(thumbW), static_cast<int>(thumbH), QImage::Format_RGBA8888);
            *outThumb = QPixmap::fromImage(img.scaled(96, 96, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        }

        return tex;
    }

    GLuint MaterialLibrary::GetGLTexture(const std::string& materialName, QOpenGLFunctions_4_5_Core* gl)
    {
        EnsureFallbackGL(gl);
        std::string resolved = ResolveMaterialName(materialName);
        auto it = m_materials.find(resolved);
        if (it == m_materials.end())
            return m_fallbackTex;

        if (it->second.glTex == 0 && !it->second.diffusePath.empty())
            it->second.glTex = LoadDDS(it->second.diffusePath, gl, &it->second.thumbnail);
        if (it->second.glTex == 0 && !it->second.generatedImage.isNull())
        {
            QImage rgba = it->second.generatedImage.convertToFormat(QImage::Format_RGBA8888);
            gl->glGenTextures(1, &it->second.glTex);
            gl->glBindTexture(GL_TEXTURE_2D, it->second.glTex);
            gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba.width(), rgba.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.constBits());
            gl->glGenerateMipmap(GL_TEXTURE_2D);
            gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            gl->glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16.0f);
        }
        return (it->second.glTex != 0) ? it->second.glTex : m_fallbackTex;
    }

    QPixmap MaterialLibrary::GetThumbnail(const std::string& materialName)
    {
        std::string resolved = ResolveMaterialName(materialName);
        auto it = m_materials.find(resolved);
        if (it != m_materials.end() && !it->second.thumbnail.isNull())
            return it->second.thumbnail;
        return m_fallbackThumb;
    }

    std::string MaterialLibrary::ResolveMaterialName(const std::string& name) const
    {
        if (name.empty())
            return "";
        std::string key = ToLower(name);
        if (m_materials.count(key))
            return key;

        size_t slash = key.find_last_of('/');
        if (slash != std::string::npos)
        {
            std::string base = key.substr(slash + 1);
            if (m_materials.count(base))
                return base;
        }
        else
        {
            std::string suffix = "/" + key;
            for (const auto& [k, _] : m_materials)
                if (k.size() >= suffix.size() && k.compare(k.size() - suffix.size(), suffix.size(), suffix) == 0)
                    return k;
        }
        return key;
    }

    QStringList MaterialLibrary::GetMaterialNames() const
    {
        QStringList list;
        for (const auto& [k, _] : m_materials)
            list.push_back(QString::fromStdString(k));
        list.sort();
        return list;
    }
} // namespace Editor
