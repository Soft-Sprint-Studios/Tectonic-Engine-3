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
#include "r_cubemap.h"
#include "cubemap.h"
#include "renderer.h"
#include "camera.h"
#include "entities.h"
#include "filesystem.h"
#include "dds.h"
#include "cvar.h"
#include <glad/glad.h>
#include <vector>
#include <fstream>

namespace R_Cubemap
{
    CVar r_cubemap_res("r_cubemap_resolution", "512", "Resolution of rendered cubemap faces.", CVAR_SAVE);

    uint32_t CreateFromFiles(const std::string& basePath)
    {
#ifndef GL_COMPRESSED_RGBA_BPTC_UNORM
#define GL_COMPRESSED_RGBA_BPTC_UNORM 0x8E8C
#endif
#ifndef GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM
#define GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM 0x8E8D
#endif
        auto toGLFormat = [](DDS::Format fmt) -> GLenum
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
        };

        uint32_t id = 0;
        glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &id);

        const char* faces[] = {"_right", "_left", "_top", "_bottom", "_front", "_back"};
        bool allocated = false;
        uint32_t allocW = 0, allocH = 0;
        GLsizei allocLevels = 1;
        GLenum allocFormat = GL_SRGB8_ALPHA8;
        bool allocCompressed = false;
        bool needsMipgen = false;

        for (int i = 0; i < 6; i++)
        {
            DDS::ImageInfo info;
            if (!DDS::Load(basePath + faces[i] + ".dds", true, info) || info.mips.empty())
                continue;

            GLenum faceFmt = toGLFormat(info.format);
            if (!allocated)
            {
                allocW = info.width;
                allocH = info.height;
                allocFormat = faceFmt;
                allocCompressed = info.compressed;
                if (info.compressed || info.mips.size() > 1)
                {
                    allocLevels = static_cast<GLsizei>(info.mips.size());
                }
                else
                {
                    allocLevels = 1;
                    uint32_t tw = allocW, th = allocH;
                    while (tw > 1 || th > 1)
                    {
                        tw = std::max(1u, tw / 2);
                        th = std::max(1u, th / 2);
                        ++allocLevels;
                    }
                    needsMipgen = allocLevels > 1;
                }
                glTextureStorage2D(id, allocLevels, allocFormat, allocW, allocH);
                allocated = true;
            }

            if (info.width != allocW || info.height != allocH || faceFmt != allocFormat || info.compressed != allocCompressed)
                continue;

            GLsizei uploadLevels = std::min(allocLevels, static_cast<GLsizei>(info.mips.size()));
            for (GLsizei lvl = 0; lvl < uploadLevels; ++lvl)
            {
                const auto& mip = info.mips[lvl];
                if (info.compressed)
                {
                    glCompressedTextureSubImage3D(id, lvl, 0, 0, i, mip.width, mip.height, 1, allocFormat, mip.size,
                                                  &info.data[mip.offset]);
                }
                else
                {
                    glTextureSubImage3D(id, lvl, 0, 0, i, mip.width, mip.height, 1, GL_RGBA, GL_UNSIGNED_BYTE, &info.data[mip.offset]);
                }
            }
        }

        if (!allocated)
        {
            glTextureStorage2D(id, 1, GL_SRGB8_ALPHA8, 1, 1);
            uint8_t black[4] = {0, 0, 0, 255};
            for (int i = 0; i < 6; ++i)
                glTextureSubImage3D(id, 0, 0, 0, i, 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, black);
        }

        glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, allocLevels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (needsMipgen)
            glGenerateTextureMipmap(id);
        return id;
    }

    void BuildProbes(const std::string& mapName, Renderer* renderer)
    {
        auto ents = EntityManager::GetEntities();
        std::vector<std::shared_ptr<Entity>> probes;
        for (auto& e : ents)
            if (e->GetClassName() == "env_cubemap_box")
                probes.push_back(e);

        if (probes.empty())
            return;

        int res = r_cubemap_res.GetInt();
        uint32_t fbo, rbo;
        glCreateFramebuffers(1, &fbo);
        glCreateRenderbuffers(1, &rbo);
        glNamedRenderbufferStorage(rbo, GL_DEPTH24_STENCIL8, res, res);
        glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

        std::string dir = "cubemaps/" + mapName + "/";
        Filesystem::CreateDirectory(dir);

        Camera cam(90.0f, 1.0f, 0.1f, 2000.0f);
        const char* faceNames[] = {"right", "left", "top", "bottom", "front", "back"};

        for (size_t i = 0; i < probes.size(); i++)
        {
            uint32_t tex;
            glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &tex);
            glTextureStorage2D(tex, 1, GL_RGB8, res, res);

            glm::vec3 bmin = probes[i]->GetOrigin();
            glm::vec3 bmax = bmin;
            probes[i]->GetPhysicsAABB(bmin, bmax);
            glm::vec3 origin = (bmin + bmax) * 0.5f;
            cam.position = origin;

            for (int j = 0; j < 6; j++)
            {
                cam.yaw = (j == 0) ? 0.0f : (j == 1) ? 180.0f : (j == 4) ? 90.0f : (j == 5) ? -90.0f : -90.0f;
                cam.pitch = (j == 2) ? 90.0f : (j == 3) ? -90.0f : 0.0f;

                glNamedFramebufferTextureLayer(fbo, GL_COLOR_ATTACHMENT0, tex, 0, j);
                glBindFramebuffer(GL_FRAMEBUFFER, fbo);
                glViewport(0, 0, res, res);
                renderer->RenderWorld(cam, 0);

                std::vector<uint8_t> buffer(res * res * 4);
                glGetTextureSubImage(tex, 0, 0, 0, j, res, res, 1, GL_RGBA, GL_UNSIGNED_BYTE, (GLsizei)buffer.size(), buffer.data());
                DDS::WriteUncompressedRGB(Filesystem::GetFullPath(dir + "cubemap_" + std::to_string(i) + "_" + faceNames[j] + ".dds"), res,
                                          res, buffer.data());
            }

            std::ofstream meta(Filesystem::GetFullPath(dir + "cubemap_" + std::to_string(i) + ".txt"));
            meta << origin.x << " " << origin.y << " " << origin.z << "\n";
            meta << bmin.x << " " << bmin.y << " " << bmin.z << "\n";
            meta << bmax.x << " " << bmax.y << " " << bmax.z << "\n";

            glDeleteTextures(1, &tex);
        }

        glDeleteFramebuffers(1, &fbo);
        glDeleteRenderbuffers(1, &rbo);
        Cubemap::LoadForMap(mapName);
    }

    void Release(uint32_t id)
    {
        if (id != 0)
            glDeleteTextures(1, &id);
    }
} // namespace R_Cubemap