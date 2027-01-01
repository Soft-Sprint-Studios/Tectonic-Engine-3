/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include "beams.h"
#include <glad/glad.h>

class R_Beams
{
public:
    void Init();
    void Draw(const Camera& camera, const std::vector<std::shared_ptr<Beam>>& beams);
    void Shutdown();

private:
    R_Shader m_shader;
    GLuint m_vao = 0, m_vbo = 0;
};