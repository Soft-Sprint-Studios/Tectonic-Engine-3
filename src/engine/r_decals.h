/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include "decals.h"
#include <glad/glad.h>
#include <memory>
#include <vector>

struct DecalVertex
{
    glm::vec3 position;
    glm::vec2 uv;
};

class R_Decals
{
public:
    void Init();
    void Draw(const Camera& camera, const Frustum& frustum, const std::vector<std::shared_ptr<Decal>>& decals);
    void Shutdown();

private:
    R_Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLuint m_instanceSSBO = 0;
};