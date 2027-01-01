/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include <glad/glad.h>

class R_Overlay
{
public:
    void Init();
    void Draw();
    void Shutdown();

private:
    R_Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};