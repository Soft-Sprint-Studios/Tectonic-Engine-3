/* SPDX-License-Identifier: 0BSD */
#include "r_overlay.h"
#include "materials.h"
#include "screen_overlay.h"

void R_Overlay::Init()
{
    m_shader.Load("shaders/overlay.vert", "shaders/overlay.frag");

    float quad[] = {-1.0f, 1.0f, 0.0f, 1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, -1.0f, 1.0f, 0.0f,
                    -1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  -1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  1.0f, 1.0f};

    glCreateVertexArrays(1, &m_vao);
    glCreateBuffers(1, &m_vbo);
    glNamedBufferData(m_vbo, sizeof(quad), quad, GL_STATIC_DRAW);

    glVertexArrayVertexBuffer(m_vao, 0, m_vbo, 0, 4 * sizeof(float));

    glEnableVertexArrayAttrib(m_vao, 0);
    glVertexArrayAttribFormat(m_vao, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(m_vao, 0, 0);

    glEnableVertexArrayAttrib(m_vao, 1);
    glVertexArrayAttribFormat(m_vao, 1, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float));
    glVertexArrayAttribBinding(m_vao, 1, 0);
}

void R_Overlay::Draw()
{
    const auto& s = ScreenOverlay::GetSettings();
    if (!s.active || s.textureName.empty())
        return;

    auto tex = Materials::GetTexture(s.textureName);
    if (!tex)
        return;

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);

    switch (s.renderMode)
    {
    case 0:
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        break;

    case 1:
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        break;

    case 2:
        glBlendFunc(GL_DST_COLOR, GL_ZERO);
        break;

    case 3:
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
        break;

    default:
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        break;
    }

    m_shader.Bind();
    tex->Bind(0);
    m_shader.SetFloat("u_alpha", s.alpha);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}

void R_Overlay::Shutdown()
{
    if (m_vao)
        glDeleteVertexArrays(1, &m_vao);
    if (m_vbo)
        glDeleteBuffers(1, &m_vbo);
}