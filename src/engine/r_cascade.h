/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "camera.h"
#include "r_shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

class R_World;
class R_Models;

class R_Cascade
{
public:
    R_Cascade();
    ~R_Cascade();

    void Init(int resolution = 4096);
    void Shutdown();

    void Render(const Camera& camera, R_Shader& shadowShader, class Renderer* renderer);
    void Bind(R_Shader& shader, const glm::vec3& sunColor, const glm::vec3& sunDir, bool enabled, float sunVolIntensity, int sunVolSteps);

private:
    void UpdateMatrices(const Camera& cam, const glm::vec3& sunDir);
    std::vector<glm::vec4> GetFrustumCornersWorldSpace(const glm::mat4& proj, const glm::mat4& view);

    GLuint m_fbo = 0;
    GLuint m_texArray = 0;
    GLuint m_dummyTex = 0;
    GLuint m_sunSSBO = 0;

    struct GPUSunData
    {
        glm::mat4 matrices[4];
        glm::vec4 splits;
        glm::vec4 sunDir_vol;
        glm::vec4 sunColor_en;
        float split4;
        float volSteps;
        float pad[2];
    };

    int m_resolution;

    std::vector<glm::mat4> m_matrices;
    std::vector<float> m_splits;
};