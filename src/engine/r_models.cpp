/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "camera.h"
#include "r_models.h"
#include "materials.h"
#include "physics.h"
#include "entities.h"
#include "env_model_animated.h"
#include "animation.h"
#include "gltf.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glad/glad.h>
#include <cfloat>
#include <filesystem>

R_Models::R_Models()
{
    m_blueprints.clear();
}

R_Models::~R_Models()
{
    Shutdown();
}

bool R_Models::Init(const BMAP::MapData& mapData)
{
    Shutdown();

    std::unordered_map<std::string, std::vector<const BMAP::StaticModel*>> grouped;
    for (const auto& sm : mapData.staticModels)
        grouped[sm.modelPath].push_back(&sm);

    for (const auto& [path, models] : grouped)
    {
        LoadModel(path);

        auto& group = m_propGroups[path];
        group.instanceCount = static_cast<uint32_t>(models.size());
        group.worldMins = glm::vec3(FLT_MAX);
        group.worldMaxs = glm::vec3(-FLT_MAX);

        std::vector<glm::mat4> transforms;
        std::vector<glm::vec4> lmUVs;
        transforms.reserve(group.instanceCount);
        lmUVs.reserve(group.instanceCount);

        bool anyLM = false;
        for (const auto* sm : models)
        {
            transforms.push_back(sm->transform);
            lmUVs.push_back(sm->hasLightmap ? sm->lmUVOffsetScale : glm::vec4(0.0f));
            if (sm->hasLightmap)
                anyLM = true;

            group.worldMins = glm::min(group.worldMins, sm->mins);
            group.worldMaxs = glm::max(group.worldMaxs, sm->maxs);

            if (group.physicsMesh)
            {
                glm::mat4 physMat = sm->transform;
                glm::vec3 scale(glm::length(glm::vec3(physMat[0])), glm::length(glm::vec3(physMat[1])), glm::length(glm::vec3(physMat[2])));
                if (scale.x > 0.0f)
                    physMat[0] /= scale.x;
                if (scale.y > 0.0f)
                    physMat[1] /= scale.y;
                if (scale.z > 0.0f)
                    physMat[2] /= scale.z;
                Physics::AddStaticBody(group.physicsMesh, physMat, scale);
            }
        }

        group.hasLightmap = anyLM;
        if (group.hasLightmap)
        {
            glCreateBuffers(1, &group.lmUVSSBO);
            glNamedBufferData(group.lmUVSSBO, lmUVs.size() * sizeof(glm::vec4), lmUVs.data(), GL_STATIC_DRAW);
        }

        glCreateBuffers(1, &group.transformSSBO);
        glNamedBufferData(group.transformSSBO, transforms.size() * sizeof(glm::mat4), transforms.data(), GL_STATIC_DRAW);
    }

    return true;
}

void R_Models::LoadModel(const std::string& path)
{
    if (m_propGroups.count(path) && m_propGroups[path].totalVertices > 0)
        return;

    if (m_blueprints.find(path) == m_blueprints.end())
        m_blueprints[path] = GLTF::Load(path);

    GLTF::ModelData& modelData = m_blueprints[path];

    std::filesystem::path p(path);
    std::string modelName = p.stem().string();
    if (!modelData.valid)
    {
        if (path != "models/error.glb")
        {
            LoadModel("models/error.glb");
            m_propGroups[path] = m_propGroups["models/error.glb"];
            m_propGroups[path].instanceCount = 0;
        }
        return;
    }

    PropGroup group;
    uint32_t currentVertexOffset = 0;

    group.localMins = modelData.localMins;
    group.localMaxs = modelData.localMaxs;

    for (const auto& prim : modelData.primitives)
    {
        ModelMesh m = {};
        m.vertexOffset = currentVertexOffset;
        m.vertexCount = (uint32_t)prim.positions.size();

        glCreateVertexArrays(1, &m.vao);

        if (!prim.positions.empty())
        {
            GLuint vbo;
            glCreateBuffers(1, &vbo);
            glNamedBufferData(vbo, prim.positions.size() * sizeof(glm::vec3), prim.positions.data(), GL_STATIC_DRAW);
            m.vbos.push_back(vbo);
            glVertexArrayVertexBuffer(m.vao, 0, vbo, 0, sizeof(glm::vec3));
            glEnableVertexArrayAttrib(m.vao, 0);
            glVertexArrayAttribFormat(m.vao, 0, 3, GL_FLOAT, GL_FALSE, 0);
            glVertexArrayAttribBinding(m.vao, 0, 0);
        }

        if (!prim.uvs.empty())
        {
            GLuint vbo;
            glCreateBuffers(1, &vbo);
            glNamedBufferData(vbo, prim.uvs.size() * sizeof(glm::vec2), prim.uvs.data(), GL_STATIC_DRAW);
            m.vbos.push_back(vbo);
            glVertexArrayVertexBuffer(m.vao, 1, vbo, 0, sizeof(glm::vec2));
            glEnableVertexArrayAttrib(m.vao, 1);
            glVertexArrayAttribFormat(m.vao, 1, 2, GL_FLOAT, GL_FALSE, 0);
            glVertexArrayAttribBinding(m.vao, 1, 1);
        }

        if (!prim.normals.empty())
        {
            GLuint vbo;
            glCreateBuffers(1, &vbo);
            glNamedBufferData(vbo, prim.normals.size() * sizeof(glm::vec3), prim.normals.data(), GL_STATIC_DRAW);
            m.vbos.push_back(vbo);
            glVertexArrayVertexBuffer(m.vao, 5, vbo, 0, sizeof(glm::vec3));
            glEnableVertexArrayAttrib(m.vao, 5);
            glVertexArrayAttribFormat(m.vao, 5, 3, GL_FLOAT, GL_FALSE, 0);
            glVertexArrayAttribBinding(m.vao, 5, 5);
        }

        if (!prim.tangents.empty())
        {
            GLuint vbo;
            glCreateBuffers(1, &vbo);
            glNamedBufferData(vbo, prim.tangents.size() * sizeof(glm::vec4), prim.tangents.data(), GL_STATIC_DRAW);
            m.vbos.push_back(vbo);
            glVertexArrayVertexBuffer(m.vao, 6, vbo, 0, sizeof(glm::vec4));
            glEnableVertexArrayAttrib(m.vao, 6);
            glVertexArrayAttribFormat(m.vao, 6, 4, GL_FLOAT, GL_FALSE, 0);
            glVertexArrayAttribBinding(m.vao, 6, 6);
        }

        if (!prim.joints.empty())
        {
            GLuint vbo;
            glCreateBuffers(1, &vbo);
            glNamedBufferData(vbo, prim.joints.size() * sizeof(glm::uvec4), prim.joints.data(), GL_STATIC_DRAW);
            m.vbos.push_back(vbo);
            glVertexArrayVertexBuffer(m.vao, 7, vbo, 0, sizeof(glm::uvec4));
            glEnableVertexArrayAttrib(m.vao, 7);
            glVertexArrayAttribIFormat(m.vao, 7, 4, GL_UNSIGNED_INT, 0);
            glVertexArrayAttribBinding(m.vao, 7, 7);
        }

        if (!prim.weights.empty())
        {
            GLuint vbo;
            glCreateBuffers(1, &vbo);
            glNamedBufferData(vbo, prim.weights.size() * sizeof(glm::vec4), prim.weights.data(), GL_STATIC_DRAW);
            m.vbos.push_back(vbo);
            glVertexArrayVertexBuffer(m.vao, 8, vbo, 0, sizeof(glm::vec4));
            glEnableVertexArrayAttrib(m.vao, 8);
            glVertexArrayAttribFormat(m.vao, 8, 4, GL_FLOAT, GL_FALSE, 0);
            glVertexArrayAttribBinding(m.vao, 8, 8);
        }

        if (!prim.indices.empty())
        {
            glCreateBuffers(1, &m.ebo);
            glNamedBufferData(m.ebo, prim.indices.size() * sizeof(uint32_t), prim.indices.data(), GL_STATIC_DRAW);
            glVertexArrayElementBuffer(m.vao, m.ebo);
            m.indexCount = (uint32_t)prim.indices.size();
            m.indexType = GL_UNSIGNED_INT;
        }

        std::string lookupName = prim.materialName.empty() ? "" : ("models/" + modelName + "/" + prim.materialName);
        m.texture = Materials::GetTexture(lookupName);
        m.normalMap = Materials::GetNormalMap(lookupName);
        m.mraoMap = Materials::GetMRAOMap(lookupName);

        currentVertexOffset += m.vertexCount;
        group.meshes.push_back(m);
    }

    group.totalVertices = currentVertexOffset;
    group.physicsMesh = Physics::CreateStaticMeshShape(modelData.physicsPositions, modelData.physicsIndices);

    m_propGroups[path] = group;
}

void R_Models::Draw(const R_Shader& shader, const Frustum& frustum, bool depthOnly)
{
    // Render static props
    shader.SetInt("u_isInstanced", 1);

    for (auto& [path, group] : m_propGroups)
    {
        if (group.instanceCount == 0)
            continue;

        if (frustum.valid && !frustum.IsBoxVisible(group.worldMins, group.worldMaxs))
            continue;

        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, group.transformSSBO);

        if (!depthOnly)
        {
            shader.SetInt("u_hasLM", group.hasLightmap ? 1 : 0);
            if (group.hasLightmap)
                glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, group.lmUVSSBO);
        }

        for (auto& mesh : group.meshes)
        {
            if (mesh.indexCount == 0)
                continue;

            glBindVertexArray(mesh.vao);
            if (!depthOnly)
            {
                (mesh.texture ? mesh.texture : Materials::GetTexture(""))->Bind(0);
                (mesh.normalMap ? mesh.normalMap : Materials::GetNormalMap(""))->Bind(1);
                (mesh.mraoMap ? mesh.mraoMap : Materials::GetMRAOMap(""))->Bind(2);
            }

            glDrawElementsInstanced(GL_TRIANGLES, mesh.indexCount, mesh.indexType, 0, group.instanceCount);
        }
    }

    shader.SetInt("u_isInstanced", 0);

    // Render Animated Props
    for (auto& ent : EntityManager::GetEntities())
    {
        if (ent->GetClassName() != "env_model_animated" || !ent->IsRenderable())
            continue;

        auto* p = static_cast<PropAnimation*>(ent.get());
        LoadModel(p->m_modelPath);

        auto* data = GetModelData(p->m_modelPath);
        if (!data)
            continue;

        if (!ent->HasPhysObject())
        {
            b3MeshData* mesh = GetPhysicsMesh(p->m_modelPath);
            if (mesh)
            {
                glm::vec3 a = ent->GetAngles();
                glm::mat4 mat = glm::translate(glm::mat4(1.0f), ent->GetOrigin());
                mat = glm::rotate(mat, glm::radians(a.y), {0, 1, 0});
                mat = glm::rotate(mat, glm::radians(a.x), {1, 0, 0});
                mat = glm::rotate(mat, glm::radians(a.z), {0, 0, 1});
                mat = glm::scale(mat, glm::vec3(p->m_scale));
                b3BodyId body = Physics::CreateRigidBody(0.0f, mat, mesh, ent.get(), p->m_scale);
                if (b3Body_IsValid(body))
                    ent->SetPhysObject(body);
            }
        }

        if (p->m_nodeStates.empty())
            for (const auto& n : data->nodes)
                p->m_nodeStates.push_back({n.translation, n.rotation, n.scale});

        int idx = -1;
        if (!p->m_animName.empty())
        {
            for (int i = 0; i < (int)data->animations.size(); ++i)
                if (data->animations[i].name == p->m_animName)
                    idx = i;

            if (idx != -1 && !data->animations.empty())
            {
                float duration = data->animations[idx].duration;
                if (!p->m_looping && p->m_animTime > duration)
                {
                    p->m_animTime = duration;
                    if (p->m_playing)
                    {
                        p->m_playing = false;
                        p->FireOutput("OnAnimationDone");
                    }
                }
            }
        }

        if (!depthOnly)
            Animation::UpdateHierarchy(*data, p->m_nodeStates, idx, p->m_animTime);

        glm::vec3 a = ent->GetAngles();
        glm::mat4 mat = glm::translate(glm::mat4(1.0f), ent->GetOrigin());
        mat = glm::rotate(mat, glm::radians(a.y), {0, 1, 0});
        mat = glm::rotate(mat, glm::radians(a.x), {1, 0, 0});
        mat = glm::rotate(mat, glm::radians(a.z), {0, 0, 1});
        mat = glm::scale(mat, glm::vec3(p->m_scale));

        if (!data->skin.joints.empty())
        {
            std::vector<glm::mat4> bones;
            Animation::GetSkinMatrices(*data, p->m_nodeStates, bones);
            DrawSkinned(shader, p->m_modelPath, mat, bones);
        }
        else
        {
            DrawSkinned(shader, p->m_modelPath, mat * p->m_nodeStates[0].globalMatrix, {});
        }
    }

    // Render player model
    for (auto& ent : EntityManager::GetEntities())
    {
        if (ent->IsPlayer() && ent->IsRenderable())
        {
            // error mdl for now
            std::string modelPath = "models/error.glb";
            LoadModel(modelPath);

            auto* data = GetModelData(modelPath);
            if (data)
            {
                glm::vec3 a = ent->GetAngles();
                glm::mat4 mat = glm::translate(glm::mat4(1.0f), ent->GetOrigin());
                mat = glm::rotate(mat, glm::radians(a.y), {0, 1, 0});
                mat = glm::scale(mat, glm::vec3(0.025f));

                DrawSkinned(shader, modelPath, mat, {});
            }
        }
    }
}

void R_Models::DrawSkinned(const R_Shader& shader, const std::string& modelPath, const glm::mat4& transform,
                           const std::vector<glm::mat4>& boneMatrices)
{
    if (m_propGroups.find(modelPath) == m_propGroups.end())
        return;

    auto& group = m_propGroups[modelPath];

    shader.SetMat4("u_model", transform);
    shader.SetInt("u_isInstanced", 0);
    shader.SetInt("u_isAnimated", boneMatrices.empty() ? 0 : 1);

    // For now animated models dont have baked lighting
    shader.SetInt("u_hasLM", 0);

    for (size_t i = 0; i < boneMatrices.size() && i < 128; ++i)
        shader.SetMat4("u_bones[" + std::to_string(i) + "]", boneMatrices[i]);

    for (auto& mesh : group.meshes)
    {
        glBindVertexArray(mesh.vao);
        (mesh.texture ? mesh.texture : Materials::GetTexture(""))->Bind(0);
        (mesh.normalMap ? mesh.normalMap : Materials::GetNormalMap(""))->Bind(1);
        (mesh.mraoMap ? mesh.mraoMap : Materials::GetMRAOMap(""))->Bind(2);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, mesh.indexType, 0);
    }

    shader.SetInt("u_isAnimated", 0);
}

GLTF::ModelData* R_Models::GetModelData(const std::string& path)
{
    if (m_blueprints.find(path) != m_blueprints.end())
        return &m_blueprints[path];
    return nullptr;
}

b3MeshData* R_Models::GetPhysicsMesh(const std::string& path)
{
    return m_propGroups.count(path) ? m_propGroups[path].physicsMesh : nullptr;
}

void R_Models::Shutdown()
{
    for (auto& [path, group] : m_propGroups)
    {
        for (auto& mesh : group.meshes)
        {
            if (mesh.vao != 0)
                glDeleteVertexArrays(1, &mesh.vao);
            if (!mesh.vbos.empty())
                glDeleteBuffers((GLsizei)mesh.vbos.size(), mesh.vbos.data());
            if (mesh.ebo != 0)
                glDeleteBuffers(1, &mesh.ebo);
        }

        if (group.transformSSBO != 0)
            glDeleteBuffers(1, &group.transformSSBO);
        if (group.lmUVSSBO != 0)
            glDeleteBuffers(1, &group.lmUVSSBO);

        group.physicsMesh = nullptr;
    }

    m_propGroups.clear();
    m_blueprints.clear();
}