/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "gltf.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>

namespace Animation
{
    struct NodeState
    {
        glm::vec3 translation;
        glm::quat rotation;
        glm::vec3 scale;
        glm::mat4 globalMatrix;
    };

    void UpdateHierarchy(const GLTF::ModelData& model, std::vector<NodeState>& states, int clipIndex, float time);
    void GetSkinMatrices(const GLTF::ModelData& model, const std::vector<NodeState>& states, std::vector<glm::mat4>& outMatrices);
} // namespace Animation