/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include <glad/glad.h>
#include <string>

class R_Sky
{
public:
    R_Sky();
    ~R_Sky();

    bool Init(const std::string& skyName);
    void Draw(const Camera& camera);
    void Shutdown();

private:
    GLuint m_vao, m_vbo;
    GLuint m_cubemapTexture;
    R_Shader m_shader;
    bool m_hasCubemap = false;

    void LoadCubemap(const std::string& skyName);
};
