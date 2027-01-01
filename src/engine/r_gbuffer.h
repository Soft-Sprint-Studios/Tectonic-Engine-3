/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "r_ui.h"
#include <glad/glad.h>

class R_GBuffer
{
public:
    ~R_GBuffer();

    bool Init(int width, int height);
    void Shutdown();
    void Rescale(int width, int height);

    void Bind();
    void Unbind();

    void DrawDebug(int w, int h, GLuint lightmapTex = 0, GLuint lightmapDirTex = 0);

    GLuint GetFBO() const;
    GLuint GetNormalTex() const;
    GLuint GetAlbedoTex() const;
    GLuint GetMRAOTex() const;
    GLuint GetLightmapUVTex() const;
    GLuint GetDepthTex() const;

private:
    GLuint m_fbo = 0;
    GLuint m_normalTex = 0;
    GLuint m_albedoTex = 0;
    GLuint m_mraoTex = 0;
    GLuint m_lightmapUVTex = 0;
    GLuint m_depthTex = 0;

    R_Shader m_debugShader;
    GLuint m_quadVAO = 0;
    GLuint m_quadVBO = 0;
    void InitDebugQuad();

    int m_width = 0;
    int m_height = 0;
};