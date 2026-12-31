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
#include "r_world.h"
#include "materials.h"
#include "entities.h"
#include <glad/glad.h>
#include <cstdint>

R_World::~R_World()
{
    Shutdown();
}

WorldDrawCall R_World::BuildDrawCall(const BMAP::DrawCall& dc, const std::string& mat2)
{
    WorldDrawCall draw;
    draw.texture = Materials::GetTexture(dc.material);
    draw.normalMap = Materials::GetNormalMap(dc.material);
    draw.mraoMap = Materials::GetMRAOMap(dc.material);
    if (!mat2.empty())
    {
        draw.texture2 = Materials::GetTexture(mat2);
        draw.normalMap2 = Materials::GetNormalMap(mat2);
        draw.mraoMap2 = Materials::GetMRAOMap(mat2);
    }
    else
    {
        draw.texture2 = draw.texture;
        draw.normalMap2 = draw.normalMap;
        draw.mraoMap2 = draw.mraoMap;
    }
    draw.start = dc.firstIndex;
    draw.count = dc.indexCount;
    draw.mins = dc.mins;
    draw.maxs = dc.maxs;
    return draw;
}

bool R_World::Init(const BMAP::MapData& map)
{
    Shutdown();
    if (!map.loaded)
        return false;

    if (!map.vertices.empty() && !map.indices.empty())
    {
        glCreateVertexArrays(1, &m_vao);
        glCreateBuffers(1, &m_vbo);
        glCreateBuffers(1, &m_ebo);

        glNamedBufferData(m_vbo, map.vertices.size() * sizeof(BMAP::Vertex), map.vertices.data(), GL_STATIC_DRAW);
        glNamedBufferData(m_ebo, map.indices.size() * sizeof(uint32_t), map.indices.data(), GL_STATIC_DRAW);

        glVertexArrayVertexBuffer(m_vao, 0, m_vbo, 0, sizeof(BMAP::Vertex));
        glVertexArrayElementBuffer(m_vao, m_ebo);

        glEnableVertexArrayAttrib(m_vao, 0);
        glVertexArrayAttribFormat(m_vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(BMAP::Vertex, position));
        glVertexArrayAttribBinding(m_vao, 0, 0);

        glEnableVertexArrayAttrib(m_vao, 1);
        glVertexArrayAttribFormat(m_vao, 1, 2, GL_FLOAT, GL_FALSE, offsetof(BMAP::Vertex, uv));
        glVertexArrayAttribBinding(m_vao, 1, 0);

        glEnableVertexArrayAttrib(m_vao, 2);
        glVertexArrayAttribFormat(m_vao, 2, 2, GL_FLOAT, GL_FALSE, offsetof(BMAP::Vertex, lmUV));
        glVertexArrayAttribBinding(m_vao, 2, 0);

        glEnableVertexArrayAttrib(m_vao, 4);
        glVertexArrayAttribFormat(m_vao, 4, 1, GL_FLOAT, GL_FALSE, offsetof(BMAP::Vertex, blendAlpha));
        glVertexArrayAttribBinding(m_vao, 4, 0);

        glEnableVertexArrayAttrib(m_vao, 5);
        glVertexArrayAttribFormat(m_vao, 5, 3, GL_FLOAT, GL_FALSE, offsetof(BMAP::Vertex, normal));
        glVertexArrayAttribBinding(m_vao, 5, 0);

        glEnableVertexArrayAttrib(m_vao, 6);
        glVertexArrayAttribFormat(m_vao, 6, 4, GL_FLOAT, GL_FALSE, offsetof(BMAP::Vertex, tangent));
        glVertexArrayAttribBinding(m_vao, 6, 0);
    }

    if (map.lightmapWidth > 0 && map.lightmapHeight > 0 && !map.lightmapColorRGBA16F.empty())
    {
        glCreateTextures(GL_TEXTURE_2D, 1, &m_lightmapTexture);
        glTextureStorage2D(m_lightmapTexture, 1, GL_RGBA16F, map.lightmapWidth, map.lightmapHeight);
        glTextureSubImage2D(m_lightmapTexture, 0, 0, 0, map.lightmapWidth, map.lightmapHeight, GL_RGBA, GL_HALF_FLOAT,
                            map.lightmapColorRGBA16F.data());
        glTextureParameteri(m_lightmapTexture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(m_lightmapTexture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(m_lightmapTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(m_lightmapTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    if (map.lightmapWidth > 0 && map.lightmapHeight > 0 && !map.lightmapDirRGBA8.empty())
    {
        glCreateTextures(GL_TEXTURE_2D, 1, &m_lightmapDirTexture);
        glTextureStorage2D(m_lightmapDirTexture, 1, GL_RGBA8, map.lightmapWidth, map.lightmapHeight);
        glTextureSubImage2D(m_lightmapDirTexture, 0, 0, 0, map.lightmapWidth, map.lightmapHeight, GL_RGBA, GL_UNSIGNED_BYTE,
                            map.lightmapDirRGBA8.data());
        glTextureParameteri(m_lightmapDirTexture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(m_lightmapDirTexture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(m_lightmapDirTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(m_lightmapDirTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    std::vector<bool> isBrushDC(map.drawCalls.size(), false);
    for (size_t i = 0; i < map.brushModels.size(); ++i)
    {
        const auto& src = map.brushModels[i];
        BrushModel bm;
        for (uint32_t j = 0; j < src.drawCallCount; ++j)
        {
            uint32_t idx = src.firstDrawCall + j;
            isBrushDC[idx] = true;
            const auto& dc = map.drawCalls[idx];
            if ((dc.flags & BMAP::DC_VISIBLE) && !(dc.flags & BMAP::DC_WATER))
                bm.drawCalls.push_back(BuildDrawCall(dc, ""));
        }
        m_subModels[static_cast<int>(i)] = std::move(bm);
    }

    for (size_t i = 0; i < map.drawCalls.size(); ++i)
    {
        if (isBrushDC[i])
            continue;
        const auto& dc = map.drawCalls[i];
        if ((dc.flags & BMAP::DC_VISIBLE) && !(dc.flags & BMAP::DC_WATER))
        {
            std::string mat2;
            for (const auto& di : map.dispInfos)
            {
                if (di.drawCallIndex == static_cast<uint32_t>(i))
                {
                    mat2 = di.material2;
                    break;
                }
            }
            m_drawCalls.push_back(BuildDrawCall(dc, mat2));
        }
    }

    for (size_t i = 0; i < map.drawCalls.size(); ++i)
    {
        if (isBrushDC[i])
            continue;
        const auto& dc = map.drawCalls[i];
        if ((dc.flags & BMAP::DC_CAST_SHADOW) && !(dc.flags & BMAP::DC_WATER))
            m_shadowDrawCalls.push_back(BuildDrawCall(dc, ""));
    }

    return true;
}

void R_World::Draw(const R_Shader& shader, const Frustum& frustum, bool depthOnly)
{
    if (m_vao == 0)
        return;

    glBindVertexArray(m_vao);

    for (auto& dc : (depthOnly ? m_shadowDrawCalls : m_drawCalls))
    {
        if (frustum.valid && !frustum.IsBoxVisible(dc.mins, dc.maxs))
            continue;

        if (!depthOnly)
        {
            (dc.texture ? dc.texture : Materials::GetTexture(""))->Bind(0);
            (dc.normalMap ? dc.normalMap : Materials::GetNormalMap(""))->Bind(1);
            (dc.mraoMap ? dc.mraoMap : Materials::GetMRAOMap(""))->Bind(2);
            (dc.texture2 ? dc.texture2 : Materials::GetTexture(""))->Bind(3);
            (dc.normalMap2 ? dc.normalMap2 : Materials::GetNormalMap(""))->Bind(4);
            (dc.mraoMap2 ? dc.mraoMap2 : Materials::GetMRAOMap(""))->Bind(5);
        }

        glDrawElements(GL_TRIANGLES, dc.count, GL_UNSIGNED_INT,
                       reinterpret_cast<void*>(static_cast<uintptr_t>(dc.start) * sizeof(uint32_t)));
    }

    if (!depthOnly)
    {
        for (auto& ent : EntityManager::GetEntities())
        {
            if (ent->IsRenderable() && ent->GetBModelIndex() >= 0)
            {
                glm::mat4 model = glm::translate(glm::mat4(1.0f), ent->GetOrigin());
                glm::vec3 ang = ent->GetAngles();
                model = glm::rotate(model, glm::radians(ang.y), glm::vec3(0, 1, 0));
                model = glm::rotate(model, glm::radians(ang.x), glm::vec3(1, 0, 0));
                model = glm::rotate(model, glm::radians(ang.z), glm::vec3(0, 0, 1));
                DrawBModel(ent->GetBModelIndex(), shader, model, depthOnly);
            }
        }
    }
}

void R_World::DrawBModel(int index, const R_Shader& shader, const glm::mat4& transform, bool depthOnly)
{
    if (m_vao == 0)
        return;

    auto it = m_subModels.find(index);
    if (it == m_subModels.end())
        return;

    shader.SetMat4("u_model", transform);
    shader.SetInt("u_isInstanced", 0);

    glBindVertexArray(m_vao);
    for (const auto& dc : it->second.drawCalls)
    {
        if (!depthOnly)
        {
            (dc.texture ? dc.texture : Materials::GetTexture(""))->Bind(0);
            (dc.normalMap ? dc.normalMap : Materials::GetNormalMap(""))->Bind(1);
            (dc.mraoMap ? dc.mraoMap : Materials::GetMRAOMap(""))->Bind(2);
            (dc.texture2 ? dc.texture2 : Materials::GetTexture(""))->Bind(3);
            (dc.normalMap2 ? dc.normalMap2 : Materials::GetNormalMap(""))->Bind(4);
            (dc.mraoMap2 ? dc.mraoMap2 : Materials::GetMRAOMap(""))->Bind(5);
        }

        glDrawElements(GL_TRIANGLES, dc.count, GL_UNSIGNED_INT,
                       reinterpret_cast<void*>(static_cast<uintptr_t>(dc.start) * sizeof(uint32_t)));
    }
}

void R_World::Shutdown()
{
    if (m_vao != 0)
    {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    if (m_vbo != 0)
    {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_ebo != 0)
    {
        glDeleteBuffers(1, &m_ebo);
        m_ebo = 0;
    }
    if (m_lightmapTexture != 0)
    {
        glDeleteTextures(1, &m_lightmapTexture);
        m_lightmapTexture = 0;
    }
    if (m_lightmapDirTexture != 0)
    {
        glDeleteTextures(1, &m_lightmapDirTexture);
        m_lightmapDirTexture = 0;
    }
    m_drawCalls.clear();
    m_shadowDrawCalls.clear();
    m_subModels.clear();
}
