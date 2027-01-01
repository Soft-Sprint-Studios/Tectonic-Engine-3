/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <vector>
#include <memory>
#include <glad/glad.h>
#include "r_shader.h"
#include "camera.h"

#include <cstdio>
#include "pl_mpeg.h"
#include <map>

class Video;

class R_VideoInstance
{
public:
    ~R_VideoInstance();

    bool Load(const std::string& path, bool loop);
    void Update(float dt);
    void BindTextures();
    void Shutdown();

private:
    plm_t* m_plm = nullptr;
    GLuint m_texY = 0, m_texCb = 0, m_texCr = 0;
    bool m_loop = false;
    double m_time = 0.0;
    double m_nextFrameTime = 0.0;
};

class R_Video
{
public:
    void Init();
    void Draw(const Camera& camera, class R_World* world);
    void Shutdown();

private:
    R_Shader m_shader;
    std::map<Video*, std::unique_ptr<R_VideoInstance>> m_instances;
};