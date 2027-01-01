/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "bmap.h"
#include "gltf.h"
#include "camera.h"
#include "r_shader.h"
#include "r_texture.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <glm/glm.hpp>
#include <box3d/box3d.h>

struct ModelMesh
{
    uint32_t vao = 0;
    std::vector<uint32_t> vbos;
    uint32_t ebo = 0;
    uint32_t indexCount = 0;
    uint32_t indexType = 0;
    std::shared_ptr<R_Texture> texture;
    std::shared_ptr<R_Texture> normalMap;
    std::shared_ptr<R_Texture> mraoMap;
    uint32_t vertexOffset;
    uint32_t vertexCount;
};

class R_Models
{
public:
    R_Models();
    ~R_Models();

    bool Init(const BMAP::MapData& mapData);

    void LoadModel(const std::string& path);

    void Draw(const R_Shader& shader, const Frustum& frustum, bool depthOnly = false);
    void DrawSkinned(const R_Shader& shader, const std::string& modelPath, const glm::mat4& transform,
                     const std::vector<glm::mat4>& boneMatrices);

    // For animated models
    GLTF::ModelData* GetModelData(const std::string& path);
    b3MeshData* GetPhysicsMesh(const std::string& path);

    void Shutdown();

private:
    std::unordered_map<std::string, GLTF::ModelData> m_blueprints;

    struct PropGroup
    {
        std::vector<ModelMesh> meshes;

        uint32_t instanceCount = 0;
        uint32_t totalVertices = 0;

        GLuint transformSSBO = 0;
        GLuint lmUVSSBO = 0;
        bool hasLightmap = false;

        b3MeshData* physicsMesh = nullptr;
        glm::vec3 localMins = glm::vec3(1e10f);
        glm::vec3 localMaxs = glm::vec3(-1e10f);
        glm::vec3 worldMins = glm::vec3(1e10f);
        glm::vec3 worldMaxs = glm::vec3(-1e10f);
    };

    std::unordered_map<std::string, PropGroup> m_propGroups;
};