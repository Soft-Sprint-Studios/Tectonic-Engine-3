/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "r_gbuffer.h"
#include "r_bloom.h"
#include "r_volumetrics.h"
#include "r_autoexposure.h"
#include "r_ssao.h"
#include "r_motionblur.h"
#include "r_cas.h"
#include "camera.h"
#include "r_shader.h"
#include <glad/glad.h>
#include <memory>

class R_PostProcess
{
public:
    R_PostProcess();
    ~R_PostProcess();

    bool Init(int width, int height);
    void Begin();
    void End();
    void Draw(const Camera& camera, class R_Lights* lights, class R_GBuffer* gbuffer);
    void Rescale(int width, int height);
    void Shutdown();

    GLuint GetActiveFBO();

private:
    GLuint m_fbo;
    GLuint m_texture;

    GLuint m_quadVAO;
    GLuint m_quadVBO;
    R_Shader m_shader;

    int m_width, m_height;
    void SetupBuffers();

    // Postprocess subrenderers
    std::unique_ptr<R_Bloom> m_bloom;
    std::unique_ptr<R_Volumetrics> m_volumetrics;
    std::unique_ptr<R_AutoExposure> m_autoExposure;
    std::unique_ptr<R_SSAO> m_ssao;
    std::unique_ptr<R_MotionBlur> m_motionBlur;
    std::unique_ptr<R_CAS> m_cas;
};