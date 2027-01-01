/* SPDX-License-Identifier: 0BSD */
#include <resources.h>
#include "r_glass.h"
#include "camera.h"
#include "entities.h"
#include "r_world.h"

void R_Glass::Init(int width, int height)
{
    m_shader.Load("shaders/glass.vert", "shaders/glass.frag");
    Rescale(width, height);
}

void R_Glass::Rescale(int width, int height)
{
    if (m_refractTex != 0)
        glDeleteTextures(1, &m_refractTex);

    glCreateTextures(GL_TEXTURE_2D, 1, &m_refractTex);
    glTextureStorage2D(m_refractTex, 1, GL_RGB16F, width, height);
    glTextureParameteri(m_refractTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(m_refractTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_refractTex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_refractTex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (m_fbo == 0)
        glCreateFramebuffers(1, &m_fbo);
    glNamedFramebufferTexture(m_fbo, GL_COLOR_ATTACHMENT0, m_refractTex, 0);
}

void R_Glass::CaptureScreen(GLuint screenFBO, int width, int height)
{
    glBlitNamedFramebuffer(screenFBO, m_fbo, 0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void R_Glass::Draw(const Camera& camera, R_World* world)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    m_shader.Bind();
    m_shader.SetMat4("u_projection", camera.GetProjectionMatrix());
    m_shader.SetMat4("u_view", camera.GetViewMatrix());

    glBindTextureUnit(10, m_refractTex);

    for (auto& ent : EntityManager::GetEntities())
    {
        if (ent->GetClassName() == "func_glass" && ent->IsEnabled())
        {
            std::string normName = ent->GetValue("normal", "water_normal.dds");
            auto normTex = Resources::LoadTexture("textures/" + normName, false);
            if (normTex)
                normTex->Bind(0);

            glm::mat4 model = glm::translate(glm::mat4(1.0f), ent->GetOrigin());
            m_shader.SetMat4("u_model", model);
            m_shader.SetFloat("u_amount", ent->GetFloat("refractamount", 0.1f));

            world->DrawBModel(ent->GetBModelIndex(), m_shader, model, true);
        }
    }

    glDepthMask(GL_TRUE);
}

void R_Glass::Shutdown()
{
    if (m_fbo)
        glDeleteFramebuffers(1, &m_fbo);
    if (m_refractTex)
        glDeleteTextures(1, &m_refractTex);
}