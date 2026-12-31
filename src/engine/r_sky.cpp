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
#include "timing.h"
#include "r_sky.h"
#include "dynamic_sky.h"
#include "dds.h"
#include <algorithm>
#include <vector>

#ifndef GL_COMPRESSED_RGBA_BPTC_UNORM
#define GL_COMPRESSED_RGBA_BPTC_UNORM 0x8E8C
#endif
#ifndef GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM
#define GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM 0x8E8D
#endif

CVar r_sky_steps_primary("r_sky_steps_primary", "8", "Primary raymarching steps for dynamic sky.", CVAR_SAVE);
CVar r_sky_steps_light("r_sky_steps_light", "3", "Secondary light-sampling steps for dynamic sky.", CVAR_SAVE);

namespace
{
    GLenum DDSFormatToGL(DDS::Format fmt)
    {
        switch (fmt)
        {
        case DDS::Format::BC1:
            return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        case DDS::Format::BC1_SRGB:
            return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT;
        case DDS::Format::BC2:
            return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
        case DDS::Format::BC2_SRGB:
            return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT;
        case DDS::Format::BC3:
            return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        case DDS::Format::BC3_SRGB:
            return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT;
        case DDS::Format::BC7:
            return GL_COMPRESSED_RGBA_BPTC_UNORM;
        case DDS::Format::BC7_SRGB:
            return GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM;
        case DDS::Format::SRGB8:
            return GL_SRGB8_ALPHA8;
        case DDS::Format::RGBA8:
        default:
            return GL_RGBA8;
        }
    }
} // namespace

R_Sky::R_Sky() : m_vao(0), m_vbo(0), m_cubemapTexture(0)
{
}

R_Sky::~R_Sky()
{
    Shutdown();
}

bool R_Sky::Init(const std::string& skyName)
{
    if (m_cubemapTexture != 0)
    {
        glDeleteTextures(1, &m_cubemapTexture);
        m_cubemapTexture = 0;
    }

    m_shader.Load("shaders/sky.vert", "shaders/sky.frag");

    if (m_vao == 0)
    {
        float skyboxVertices[] = {
            -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f,
            -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,
            1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,
            -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f,
            -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f};

        glCreateVertexArrays(1, &m_vao);
        glCreateBuffers(1, &m_vbo);
        glNamedBufferData(m_vbo, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);

        glVertexArrayVertexBuffer(m_vao, 0, m_vbo, 0, 3 * sizeof(float));
        glEnableVertexArrayAttrib(m_vao, 0);
        glVertexArrayAttribFormat(m_vao, 0, 3, GL_FLOAT, GL_FALSE, 0);
        glVertexArrayAttribBinding(m_vao, 0, 0);
    }

    LoadCubemap(skyName);
    return true;
}

void R_Sky::LoadCubemap(const std::string& skyName)
{
    m_hasCubemap = false;
    glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &m_cubemapTexture);
    glTextureParameteri(m_cubemapTexture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_cubemapTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_cubemapTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_cubemapTexture, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    const char* faces[] = {"right", "left", "top", "bottom", "front", "back"};

    bool allocated = false;
    uint32_t allocW = 0, allocH = 0;
    GLsizei allocLevels = 1;
    GLenum allocFormat = GL_SRGB8_ALPHA8;
    bool allocCompressed = false;

    for (unsigned int i = 0; i < 6; ++i)
    {
        std::string path = "textures/skybox/" + skyName + "_" + faces[i] + ".dds";
        DDS::ImageInfo info;
        if (!DDS::Load(path, true, info) || info.mips.empty())
            continue;

        GLenum faceFmt = DDSFormatToGL(info.format);
        if (!allocated)
        {
            allocW = info.width;
            allocH = info.height;
            allocFormat = faceFmt;
            allocCompressed = info.compressed;
            allocLevels = static_cast<GLsizei>(info.mips.size());
            glTextureStorage2D(m_cubemapTexture, allocLevels, allocFormat, allocW, allocH);
            allocated = true;
        }

        if (info.width != allocW || info.height != allocH || faceFmt != allocFormat || info.compressed != allocCompressed)
            continue;

        m_hasCubemap = true;
        GLsizei uploadLevels = std::min(allocLevels, static_cast<GLsizei>(info.mips.size()));
        for (GLsizei lvl = 0; lvl < uploadLevels; ++lvl)
        {
            const auto& mip = info.mips[lvl];
            if (info.compressed)
            {
                glCompressedTextureSubImage3D(m_cubemapTexture, lvl, 0, 0, i, mip.width, mip.height, 1, allocFormat, mip.size,
                                              &info.data[mip.offset]);
            }
            else
            {
                glTextureSubImage3D(m_cubemapTexture, lvl, 0, 0, i, mip.width, mip.height, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                                    &info.data[mip.offset]);
            }
        }
    }

    if (!allocated)
    {
        glTextureStorage2D(m_cubemapTexture, 1, GL_SRGB8_ALPHA8, 1, 1);
        uint8_t black[4] = {0, 0, 0, 255};
        for (int i = 0; i < 6; ++i)
            glTextureSubImage3D(m_cubemapTexture, 0, 0, 0, i, 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, black);
    }

    glTextureParameteri(m_cubemapTexture, GL_TEXTURE_MIN_FILTER, allocLevels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
}

void R_Sky::Draw(const Camera& camera)
{
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    m_shader.Bind();

    glm::mat4 view = glm::mat4(glm::mat3(camera.GetViewMatrix()));
    m_shader.SetMat4("u_view", view);
    m_shader.SetMat4("u_projection", camera.GetProjectionMatrix());

    const auto& sky = DynamicSky::GetSettings();
    bool useDynamic = sky.useDynamic || (sky.hasCSM && CVar::GetInt("r_csm") > 0) || (!m_hasCubemap && sky.hasSun);
    m_shader.SetInt("u_use_dynamic", useDynamic ? 1 : 0);
    m_shader.SetInt("u_sky_steps_primary", r_sky_steps_primary.GetInt());
    m_shader.SetInt("u_sky_steps_light", r_sky_steps_light.GetInt());
    m_shader.SetVec3("u_sunDir", sky.sunDir);
    m_shader.SetVec3("u_sunColor", sky.sunColor);
    m_shader.SetVec3("u_viewPos", camera.position);
    m_shader.SetFloat("u_time", (float)Time::TotalTime());

    glBindVertexArray(m_vao);
    glBindTextureUnit(0, m_cubemapTexture);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void R_Sky::Shutdown()
{
    if (m_vao)
    {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    if (m_vbo)
    {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_cubemapTexture)
    {
        glDeleteTextures(1, &m_cubemapTexture);
        m_cubemapTexture = 0;
    }
}
