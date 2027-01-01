/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "r_texture.h"
#include "camera.h"
#include <vector>
#include <memory>
#include <glm/glm.hpp>
#include <glad/glad.h>

struct WaterSurface
{
    uint32_t start;
    uint32_t count;
    float height;
    std::string textureName;
    glm::mat4 transform = glm::mat4(1.0f);
};

class R_Water
{
public:
    void Init(int width, int height);
    void AddSurface(const WaterSurface& surface);
    void ClearSurfaces();
    void RenderReflection(class Renderer* renderer, const Camera& mainCam);
    void Draw(const Camera& camera, GLuint vao, GLuint lightmap);
    void Shutdown();

private:
    R_Shader m_shader;
    std::vector<WaterSurface> m_surfaces;
    GLuint m_reflectFBO = 0;
    GLuint m_reflectTex = 0;
    GLuint m_reflectRBO = 0;
    glm::mat4 m_reflectView;
    glm::mat4 m_reflectProj;
    int m_width, m_height;
};