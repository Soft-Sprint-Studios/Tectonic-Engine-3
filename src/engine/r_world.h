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
#include "bmap.h"
#include "camera.h"
#include "r_shader.h"
#include "r_texture.h"
#include <memory>
#include <unordered_map>
#include <vector>

struct WorldDrawCall
{
    std::shared_ptr<R_Texture> texture;
    std::shared_ptr<R_Texture> normalMap;
    std::shared_ptr<R_Texture> mraoMap;
    std::shared_ptr<R_Texture> texture2;
    std::shared_ptr<R_Texture> normalMap2;
    std::shared_ptr<R_Texture> mraoMap2;

    uint32_t start = 0;
    uint32_t count = 0;
    glm::vec3 mins{0.0f};
    glm::vec3 maxs{0.0f};
};

struct BrushModel
{
    std::vector<WorldDrawCall> drawCalls;
};

class R_World
{
public:
    ~R_World();

    bool Init(const BMAP::MapData& mapData);
    void Draw(const R_Shader& shader, const Frustum& frustum, bool depthOnly = false);
    void DrawBModel(int index, const R_Shader& shader, const glm::mat4& transform, bool depthOnly = false);
    void Shutdown();

    GLuint GetVAO() const
    {
        return m_vao;
    }

    GLuint GetLightmapTexture() const
    {
        return m_lightmapTexture;
    }

    GLuint GetLightmapDirTexture() const
    {
        return m_lightmapDirTexture;
    }

private:
    WorldDrawCall BuildDrawCall(const BMAP::DrawCall& dc, const std::string& mat2);

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLuint m_lightmapTexture = 0;
    GLuint m_lightmapDirTexture = 0;
    std::vector<WorldDrawCall> m_drawCalls;
    std::vector<WorldDrawCall> m_shadowDrawCalls;
    std::unordered_map<int, BrushModel> m_subModels;
};
