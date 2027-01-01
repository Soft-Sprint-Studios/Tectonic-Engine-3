/* SPDX-License-Identifier: 0BSD */
#include "r_beams.h"
#include "timing.h"

void R_Beams::Init()
{
    m_shader.Load("shaders/beam.vert", "shaders/beam.frag");

    float verts[] = {0, -1, 1, -1, 1, 1, 0, -1, 1, 1, 0, 1};

    glCreateVertexArrays(1, &m_vao);
    glCreateBuffers(1, &m_vbo);
    glNamedBufferData(m_vbo, sizeof(verts), verts, GL_STATIC_DRAW);

    glVertexArrayVertexBuffer(m_vao, 0, m_vbo, 0, 2 * sizeof(float));
    glEnableVertexArrayAttrib(m_vao, 0);
    glVertexArrayAttribFormat(m_vao, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(m_vao, 0, 0);
}

void R_Beams::Draw(const Camera& camera, const std::vector<std::shared_ptr<Beam>>& beams)
{
    if (beams.empty())
        return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glCullFace(GL_FRONT);

    m_shader.Bind();
    m_shader.SetMat4("u_view", camera.GetViewMatrix());
    m_shader.SetMat4("u_projection", camera.GetProjectionMatrix());
    m_shader.SetVec3("u_viewPos", camera.position);
    m_shader.SetFloat("u_time", (float)Time::TotalTime());

    glBindVertexArray(m_vao);
    for (auto& b : beams)
    {
        if (!b->IsActive())
            continue;

        auto& d = b->GetDef();
        m_shader.SetVec3("u_startPos", d.startPos);
        m_shader.SetVec3("u_endPos", d.endPos);
        m_shader.SetVec3("u_color", d.color);
        m_shader.SetFloat("u_width", d.width);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    glCullFace(GL_BACK);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void R_Beams::Shutdown()
{
    if (m_vao)
        glDeleteVertexArrays(1, &m_vao);
    if (m_vbo)
        glDeleteBuffers(1, &m_vbo);
}