/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <cstdint>
#include <box3d/box3d.h>

class Entity;

namespace Physics
{
    enum CollisionGroups
    {
        COL_NOTHING = 0,
        COL_WORLD = (1 << 0),
        COL_PLAYER = (1 << 1),
        COL_ALL = (COL_WORLD | COL_PLAYER)
    };

    void Init();
    void Update(float deltaTime);
    void Shutdown();

    void AddWorldCollision(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices);

    b3MeshData* CreateStaticMeshShape(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices);
    void AddStaticBody(b3MeshData* mesh, const glm::mat4& transform, const glm::vec3& scale = glm::vec3(1.0f));

    b3BodyId CreateRigidBody(float mass, const glm::mat4& transform, b3MeshData* mesh, void* userPtr, float scale = 1.0f);

    b3BodyId CreateGhostObject(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices, const glm::vec3& origin,
                               bool sensor);

    b3WorldId GetWorld();

    void RegisterCharacterTouch(Entity* entity, const b3Pos* position, const b3Capsule* capsule);
    void UnregisterCharacterTouch(Entity* entity);
} // namespace Physics
