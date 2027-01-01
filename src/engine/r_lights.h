/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "dynamic_light.h"
#include "r_shader.h"
#include "camera.h"
#include "r_cascade.h"
#include <glad/glad.h>
#include <memory>

class R_World;
class R_Models;

class R_Lights
{
public:
    R_Lights();
    ~R_Lights();

    bool Init();
    void RenderShadowMaps(Camera& camera, class Renderer* renderer);
    void Bind(const R_Shader& shader);
    void Shutdown();

private:
    void SetupShadowMap(std::shared_ptr<DynamicLight> light);

    struct GPULight
    {
        glm::vec4 posRadius;
        glm::vec4 colorVol;
        glm::vec4 dirInner;
        glm::vec4 shadowData;
        glm::mat4 lightSpace;
        float shadowLayer;
        float pad1;
        float pad2;
        float pad3;
    };

    GLuint m_lightSSBO = 0;
    GLuint m_shadowFBO = 0;
    int m_nextSpotLayer = 0;
    int m_nextPointLayer = 0;

    R_Shader m_shadowSpotShader;
    R_Shader m_shadowCascadeShader;
    R_Shader m_shadowPointShader;

    GLuint m_SpotShadow;
    GLuint m_PointDepth;

    std::unique_ptr<R_Cascade> m_cascade;
};