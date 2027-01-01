/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include "sprite.h"
#include <glad/glad.h>
#include <memory>
#include <vector>

class R_Sprites
{
public:
    void Init();
    void Draw(const Camera& camera, const std::vector<std::shared_ptr<Sprite>>& sprites);
    void Shutdown();

private:
    R_Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};