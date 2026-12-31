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
#include "cvar.h"
#include "r_texture.h"
#include "dds.h"
#include <algorithm>
#include <cctype>

R_Texture::R_Texture()
{
    m_id = 0;
    m_width = 0;
    m_height = 0;
}

R_Texture::~R_Texture()
{
    Release();
}

bool R_Texture::Load(const std::string& path, bool srgb)
{
    if (m_id != 0)
    {
        glDeleteTextures(1, &m_id);
        m_id = 0;
    }

    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (lower.size() < 4 || lower.compare(lower.size() - 4, 4, ".dds") != 0)
        return false;

    DDS::ImageInfo info;
    if (!DDS::Load(path, srgb, info))
        return false;

    m_width = info.width;
    m_height = info.height;
    CreateFromInfo(info);
    return true;
}

void R_Texture::CreateFromInfo(const DDS::ImageInfo& info)
{
    glCreateTextures(GL_TEXTURE_2D, 1, &m_id);

    GLenum internalFormat;
    switch (info.format)
    {
    case DDS::Format::BC1:
        internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        break;
    case DDS::Format::BC1_SRGB:
        internalFormat = GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT;
        break;
    case DDS::Format::BC2:
        internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
        break;
    case DDS::Format::BC2_SRGB:
        internalFormat = GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT;
        break;
    case DDS::Format::BC3:
        internalFormat = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        break;
    case DDS::Format::BC3_SRGB:
        internalFormat = GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT;
        break;
    case DDS::Format::BC7:
#ifndef GL_COMPRESSED_RGBA_BPTC_UNORM
#define GL_COMPRESSED_RGBA_BPTC_UNORM 0x8E8C
#endif
        internalFormat = GL_COMPRESSED_RGBA_BPTC_UNORM;
        break;
    case DDS::Format::BC7_SRGB:
#ifndef GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM
#define GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM 0x8E8D
#endif
        internalFormat = GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM;
        break;
    case DDS::Format::RGBA8:
        internalFormat = GL_RGBA8;
        break;
    case DDS::Format::SRGB8:
        internalFormat = GL_SRGB8_ALPHA8;
        break;
    default:
        internalFormat = GL_RGBA8;
        break;
    }

    glTextureStorage2D(m_id, (GLsizei)info.mips.size(), internalFormat, info.width, info.height);

    for (uint32_t i = 0; i < info.mips.size(); i++)
    {
        if (info.compressed)
        {
            glCompressedTextureSubImage2D(m_id, i, 0, 0, info.mips[i].width, info.mips[i].height, internalFormat, info.mips[i].size,
                                          &info.data[info.mips[i].offset]);
        }
        else
        {
            glTextureSubImage2D(m_id, i, 0, 0, info.mips[i].width, info.mips[i].height, GL_RGBA, GL_UNSIGNED_BYTE,
                                &info.data[info.mips[i].offset]);
        }
    }

    glTextureParameteri(m_id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(m_id, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(m_id, GL_TEXTURE_MIN_FILTER, info.mips.size() > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTextureParameteri(m_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameterf(m_id, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16.0f);
}

void R_Texture::Create(int width, int height, unsigned char* data, bool srgb)
{
    m_width = width;
    m_height = height;

    if (m_id != 0)
        glDeleteTextures(1, &m_id);

    glCreateTextures(GL_TEXTURE_2D, 1, &m_id);
    glTextureParameteri(m_id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(m_id, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(m_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(m_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLint internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;

    int levels = 1;
    int tempW = width;
    int tempH = height;
    while (tempW > 1 || tempH > 1)
    {
        tempW = std::max(1, tempW / 2);
        tempH = std::max(1, tempH / 2);
        levels++;
    }

    glTextureStorage2D(m_id, levels, internalFormat, m_width, m_height);
    glTextureSubImage2D(m_id, 0, 0, 0, m_width, m_height, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateTextureMipmap(m_id);
    glTextureParameterf(m_id, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16.0f);
}

void R_Texture::Bind(unsigned int unit) const
{
    glBindTextureUnit(unit, m_id);
}

void R_Texture::Release()
{
    if (m_id != 0)
    {
        glDeleteTextures(1, &m_id);
        m_id = 0;
    }
}