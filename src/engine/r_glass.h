/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include <glad/glad.h>

class R_Glass
{
public:
    void Init(int width, int height);
    void CaptureScreen(GLuint screenFBO, int width, int height);
    void Draw(const class Camera& camera, class R_World* world);
    void Shutdown();
    void Rescale(int width, int height);

private:
    R_Shader m_shader;
    GLuint m_refractTex = 0;
    GLuint m_fbo = 0;
};