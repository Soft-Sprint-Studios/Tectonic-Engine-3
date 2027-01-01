/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include "cables.h"
#include <glad/glad.h>

class R_Cables
{
public:
    void Init();
    void Draw(const Camera& camera, const std::vector<std::shared_ptr<Cable>>& cables);
    void Shutdown();

private:
    R_Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};