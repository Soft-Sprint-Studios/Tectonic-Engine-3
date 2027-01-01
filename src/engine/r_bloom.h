/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include <glad/glad.h>
#include <vector>
#include <glm/glm.hpp>

class R_Bloom
{
public:
    ~R_Bloom();

    bool Init(int width, int height);
    void Shutdown();
    void Rescale(int width, int height);
    void Bind(const R_Shader& shader);
    void Render(GLuint sourceTexture, GLuint quadVAO, int screenW, int screenH);

private:
    struct Mip
    {
        glm::ivec2 size;
        GLuint texture = 0;
        GLuint fbo = 0;
    };

    void CreateChain(int width, int height);
    void DeleteChain();

    R_Shader m_downsampleShader;
    R_Shader m_upsampleShader;

    std::vector<Mip> m_mipChain;
};