/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_shader.h"
#include "camera.h"
#include "monitors.h"
#include <glad/glad.h>
#include <map>

class R_World;

class R_Monitors
{
public:
    void Init();
    void RenderTextures(class Renderer* renderer);
    void Draw(const Camera& camera, R_World* world);
    void Shutdown();

private:
    struct RenderTarget
    {
        GLuint fbo = 0;
        GLuint texture = 0;
        GLuint rbo = 0;
        int res = 0;
    };

    RenderTarget& GetTarget(Monitor* monitor);

    R_Shader m_shader;
    std::map<Monitor*, RenderTarget> m_targets;
};