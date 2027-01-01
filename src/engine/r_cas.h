/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include <glad/glad.h>

class R_CAS
{
public:
    ~R_CAS();

    bool Init(int width, int height);
    void Rescale(int width, int height);
    void Shutdown();

    GLuint GetInputFBO() const
    {
        return m_inputFbo;
    }

    void Render(GLuint quadVAO, int width, int height);

private:
    void CreateBuffers(int width, int height);
    void DeleteBuffers();

    R_Shader m_computeShader;
    R_Shader m_blitShader;

    GLuint m_inputFbo = 0;
    GLuint m_inputTex = 0;
    GLuint m_outputTex = 0;
};