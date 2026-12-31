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
