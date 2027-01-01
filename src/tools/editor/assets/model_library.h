/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QString>
#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <vector>

namespace Editor
{
    struct ModelPrimitive
    {
        std::string materialName;
        int materialIndex = -1;
        std::vector<uint32_t> indices;
    };

    struct EditorModelMesh
    {
        std::string modelStem;
        std::vector<glm::vec3> positions;
        std::vector<glm::vec3> normals;
        std::vector<glm::vec2> uvs;
        std::vector<ModelPrimitive> primitives;
        glm::vec3 mins{-0.3f};
        glm::vec3 maxs{0.3f};
        bool valid = false;
    };

    class ModelLibrary
    {
    public:
        void SetGameDirectory(const QString& dir);
        const EditorModelMesh* GetModel(const std::string& relativePath);
        const EditorModelMesh* GetErrorModel();

    private:
        QString m_gameDir;
        std::unordered_map<std::string, EditorModelMesh> m_cache;
    };
} // namespace Editor
