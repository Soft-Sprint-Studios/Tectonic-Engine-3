/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "camera.h"
#include "r_shader.h"
#include <glad/glad.h>

class R_MotionBlur
{
public:
    ~R_MotionBlur();

    bool Init(int width, int height);
    void Shutdown();
    void Rescale(int width, int height);
    void Render(GLuint sceneTex, GLuint depthTex, const Camera& camera, GLuint quadVAO);
    void Bind(const R_Shader& shader);

private:
    void CreateBuffers(int width, int height);
    void DeleteBuffers();

    R_Shader m_shader;
    GLuint m_fbo = 0;
    GLuint m_texture = 0;
    int m_width, m_height;
};