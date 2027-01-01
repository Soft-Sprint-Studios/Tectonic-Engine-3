/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include "r_lights.h"
#include <glad/glad.h>

class R_Volumetrics
{
public:
    ~R_Volumetrics();

    bool Init(int width, int height);
    void Shutdown();
    void Rescale(int width, int height);
    void Render(GLuint depthTexture, const Camera& camera, R_Lights* lights, GLuint quadVAO, int screenW, int screenH);
    void Bind(const R_Shader& shader);

private:
    void CreateBuffers(int width, int height);
    void DeleteBuffers();

    GLuint m_fbo = 0;
    GLuint m_texture = 0;
    GLuint m_blurFbo[2] = {0, 0};
    GLuint m_blurTexture[2] = {0, 0};

    R_Shader m_volShader;
    R_Shader m_blurShader;

    int m_width, m_height;
};