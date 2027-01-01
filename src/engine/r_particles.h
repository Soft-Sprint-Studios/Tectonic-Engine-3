/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include <glad/glad.h>

class R_Particles
{
public:
    R_Particles();
    ~R_Particles();

    bool Init();
    void Draw(const Camera& camera, uint32_t depthTex);
    void Shutdown();

private:
    R_Shader m_shader;
    GLuint m_vao, m_vbo;

    struct PVertex
    {
        glm::vec3 pos;
        glm::vec4 col;
        float size;
    };
};