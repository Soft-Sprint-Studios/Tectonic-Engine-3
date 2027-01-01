/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include <glad/glad.h>

class R_AutoExposure
{
public:
    ~R_AutoExposure();

    void Init();
    void Update(GLuint screenTexture, int width, int height);
    void Bind();
    void Shutdown();

private:
    R_Shader m_histogramShader;
    R_Shader m_averageShader;
    GLuint m_histogramBuffer = 0;
    GLuint m_lumBuffer = 0;
};