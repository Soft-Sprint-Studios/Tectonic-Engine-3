/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include <glad/glad.h>
#include <vector>
#include <glm/glm.hpp>

class R_SSAO
{
public:
    ~R_SSAO();

    bool Init(int width, int height);
    void Shutdown();
    void Rescale(int width, int height);
    void Render(GLuint depthTexture, const Camera& camera, GLuint quadVAO, int screenW, int screenH);
    void Bind(const R_Shader& shader);

private:
    void CreateBuffers(int width, int height);
    void DeleteBuffers();
    void GenerateSampleKernel();
    void GenerateNoiseTexture();

    GLuint m_fbo = 0;
    GLuint m_texture = 0;
    GLuint m_blurFbo[2] = {0, 0};
    GLuint m_blurTexture[2] = {0, 0};
    GLuint m_noiseTexture = 0;

    R_Shader m_ssaoShader;
    R_Shader m_blurShader;

    std::vector<glm::vec3> m_ssaoKernel;

    int m_width, m_height;
};