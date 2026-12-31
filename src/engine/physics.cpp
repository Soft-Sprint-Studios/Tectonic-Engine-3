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

#include "physics.h"
#include "entities.h"
#include "cvar.h"
#include <glm/gtc/quaternion.hpp>
#include <set>
#include <algorithm>
#include <memory>
#include <cmath>

namespace Physics
{
    CVar sv_gravity("sv_gravity", "-9.81", "World gravity force.", CVAR_SAVE);

    struct MeshHolder
    {
        std::vector<b3Vec3> vertices;
        std::vector<int32_t> indices;
        b3MeshData* mesh = nullptr;
    };

    static b3WorldId s_world = {};
    static b3BodyId s_worldBody = {};
    static std::vector<std::unique_ptr<MeshHolder>> s_meshHolders;
    static std::vector<b3BodyId> s_bodies;
    static std::set<std::pair<Entity*, Entity*>> s_lastFramePairs;

    struct CharacterTouch
    {
        Entity* entity;
        const b3Pos* position;
        const b3Capsule* capsule;
    };

    static std::vector<CharacterTouch> s_characterTouches;

    static b3Vec3 ToB3Vec3(const glm::vec3& v)
    {
        return {v.x, v.y, v.z};
    }

    static b3Quat ToB3Quat(const glm::quat& q)
    {
        return {{q.x, q.y, q.z}, q.w};
    }

    static void SetBodyTransform(b3BodyDef& def, const glm::mat4& transform)
    {
        def.position = ToB3Vec3(glm::vec3(transform[3]));
        def.rotation = ToB3Quat(glm::quat(glm::mat3(transform)));
    }

    static b3MeshData* CreateMesh(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices)
    {
        if (vertices.empty() || indices.empty())
            return nullptr;

        auto holder = std::make_unique<MeshHolder>();
        holder->vertices.reserve(vertices.size());
        for (const auto& v : vertices)
            holder->vertices.push_back(ToB3Vec3(v));
        holder->indices.reserve(indices.size());
        for (uint32_t index : indices)
            holder->indices.push_back(static_cast<int32_t>(index));

        b3MeshDef def = {};
        def.vertices = holder->vertices.data();
        def.indices = holder->indices.data();
        def.vertexCount = static_cast<int>(holder->vertices.size());
        def.triangleCount = static_cast<int>(holder->indices.size() / 3);
        def.weldTolerance = 0.001f;
        def.weldVertices = true;
        def.identifyEdges = true;

        holder->mesh = b3CreateMesh(&def, nullptr, 0);
        if (!holder->mesh)
            return nullptr;

        b3MeshData* mesh = holder->mesh;
        s_meshHolders.push_back(std::move(holder));
        return mesh;
    }

    static MeshHolder* FindMeshHolder(b3MeshData* mesh)
    {
        for (auto& holder : s_meshHolders)
            if (holder->mesh == mesh)
                return holder.get();
        return nullptr;
    }

    static float GetMeshVolume(b3MeshData* mesh)
    {
        MeshHolder* holder = FindMeshHolder(mesh);
        if (holder)
        {
            float volume = 0.0f;
            for (size_t i = 0; i + 2 < holder->indices.size(); i += 3)
            {
                const b3Vec3& a = holder->vertices[holder->indices[i]];
                const b3Vec3& b = holder->vertices[holder->indices[i + 1]];
                const b3Vec3& c = holder->vertices[holder->indices[i + 2]];
                volume += (a.x * (b.y * c.z - b.z * c.y) + a.y * (b.z * c.x - b.x * c.z) + a.z * (b.x * c.y - b.y * c.x)) / 6.0f;
            }
            return std::abs(volume);
        }
        return 0.0f;
    }

    static b3ShapeDef MakeShapeDef(uint64_t category, uint64_t mask, float friction, bool sensor, void* userData)
    {
        b3ShapeDef def = b3DefaultShapeDef();
        def.filter.categoryBits = category;
        def.filter.maskBits = mask;
        def.baseMaterial.friction = friction;
        def.isSensor = sensor;
        def.enableSensorEvents = sensor;
        def.enableContactEvents = !sensor;
        def.userData = userData;
        return def;
    }

    static Entity* ResolveEntity(b3ShapeId shapeId)
    {
        if (!b3Shape_IsValid(shapeId))
            return nullptr;
        if (void* userData = b3Shape_GetUserData(shapeId))
            return static_cast<Entity*>(userData);
        b3BodyId bodyId = b3Shape_GetBody(shapeId);
        if (!b3Body_IsValid(bodyId))
            return nullptr;
        return static_cast<Entity*>(b3Body_GetUserData(bodyId));
    }

    struct CharacterOverlapContext
    {
        Entity* character;
        std::set<std::pair<Entity*, Entity*>>* current;
    };

    static bool CollectCharacterOverlap(b3ShapeId shapeId, void* context)
    {
        auto* overlap = static_cast<CharacterOverlapContext*>(context);
        Entity* other = ResolveEntity(shapeId);
        if (other && other != overlap->character)
            overlap->current->insert(std::make_pair(std::min(overlap->character, other), std::max(overlap->character, other)));
        return true;
    }

    void Init()
    {
        Shutdown();
        b3WorldDef worldDef = b3DefaultWorldDef();
        worldDef.gravity = {0.0f, sv_gravity.GetFloat(), 0.0f};
        s_world = b3CreateWorld(&worldDef);
    }

    void Update(float deltaTime)
    {
        if (!b3World_IsValid(s_world))
            return;

        b3World_Step(s_world, deltaTime, 4);

        std::set<std::pair<Entity*, Entity*>> current = s_lastFramePairs;
        std::set<Entity*> characterEntities;
        for (const auto& touch : s_characterTouches)
            characterEntities.insert(touch.entity);
        for (auto it = current.begin(); it != current.end();)
            if (characterEntities.count(it->first) || characterEntities.count(it->second))
                it = current.erase(it);
            else
                ++it;

        auto addPair = [&](b3ShapeId a, b3ShapeId b)
        {
            Entity* entA = ResolveEntity(a);
            Entity* entB = ResolveEntity(b);
            if (entA && entB && entA != entB)
                current.insert(std::make_pair(std::min(entA, entB), std::max(entA, entB)));
        };
        auto removePair = [&](b3ShapeId a, b3ShapeId b)
        {
            Entity* entA = ResolveEntity(a);
            Entity* entB = ResolveEntity(b);
            if (entA && entB && entA != entB)
                current.erase(std::make_pair(std::min(entA, entB), std::max(entA, entB)));
        };

        for (const auto& touch : s_characterTouches)
        {
            if (!touch.entity || !touch.entity->IsEnabled() || !touch.position || !touch.capsule)
                continue;

            b3Vec3 points[2] = {touch.capsule->center1, touch.capsule->center2};
            b3ShapeProxy proxy = {points, 2, touch.capsule->radius};
            b3QueryFilter filter = b3DefaultQueryFilter();
            filter.categoryBits = COL_PLAYER;
            filter.maskBits = COL_WORLD;
            CharacterOverlapContext context{touch.entity, &current};
            b3World_OverlapShape(s_world, *touch.position, &proxy, filter, CollectCharacterOverlap, &context);
        }

        b3SensorEvents sensorEvents = b3World_GetSensorEvents(s_world);
        for (int i = 0; i < sensorEvents.beginCount; ++i)
            addPair(sensorEvents.beginEvents[i].sensorShapeId, sensorEvents.beginEvents[i].visitorShapeId);
        for (int i = 0; i < sensorEvents.endCount; ++i)
            removePair(sensorEvents.endEvents[i].sensorShapeId, sensorEvents.endEvents[i].visitorShapeId);

        b3ContactEvents contactEvents = b3World_GetContactEvents(s_world);
        for (int i = 0; i < contactEvents.beginCount; ++i)
            addPair(contactEvents.beginEvents[i].shapeIdA, contactEvents.beginEvents[i].shapeIdB);
        for (int i = 0; i < contactEvents.endCount; ++i)
            removePair(contactEvents.endEvents[i].shapeIdA, contactEvents.endEvents[i].shapeIdB);

        auto forEachEntity = [](const std::pair<Entity*, Entity*>& pair, auto fn)
        {
            Entity* a = pair.first;
            Entity* b = pair.second;
            if (a->IsEnabled() && b->IsEnabled())
                fn(a, b);
        };

        for (const auto& pair : current)
        {
            if (!s_lastFramePairs.count(pair))
            {
                forEachEntity(pair,
                              [](Entity* a, Entity* b)
                              {
                                  a->Touch(b);
                                  b->Touch(a);
                              });
            }
        }
        for (const auto& pair : s_lastFramePairs)
        {
            if (!current.count(pair))
            {
                forEachEntity(pair,
                              [](Entity* a, Entity* b)
                              {
                                  a->EndTouch(b);
                                  b->EndTouch(a);
                              });
            }
        }
        for (const auto& pair : current)
        {
            forEachEntity(pair,
                          [](Entity* a, Entity* b)
                          {
                              a->Stay(b);
                              b->Stay(a);
                          });
        }

        s_lastFramePairs = std::move(current);
    }

    void Shutdown()
    {
        if (b3World_IsValid(s_world))
        {
            for (b3BodyId body : s_bodies)
                if (b3Body_IsValid(body))
                    b3DestroyBody(body);
            if (b3Body_IsValid(s_worldBody))
                b3DestroyBody(s_worldBody);
            b3DestroyWorld(s_world);
        }
        s_world = {};
        s_worldBody = {};
        s_bodies.clear();
        for (const auto& holder : s_meshHolders)
            if (holder->mesh)
                b3DestroyMesh(holder->mesh);
        s_meshHolders.clear();
        s_lastFramePairs.clear();
        s_characterTouches.clear();
    }

    void AddWorldCollision(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices)
    {
        if (!b3World_IsValid(s_world) || indices.empty() || vertices.empty())
            return;
        if (b3Body_IsValid(s_worldBody))
        {
            b3DestroyBody(s_worldBody);
            s_worldBody = {};
        }
        b3MeshData* mesh = CreateMesh(vertices, indices);
        if (!mesh)
            return;
        b3BodyDef bodyDef = b3DefaultBodyDef();
        bodyDef.type = b3_staticBody;
        s_worldBody = b3CreateBody(s_world, &bodyDef);
        b3ShapeDef shapeDef = MakeShapeDef(COL_WORLD, COL_ALL, 0.5f, false, nullptr);
        shapeDef.baseMaterial.rollingResistance = 0.5f;
        b3CreateMeshShape(s_worldBody, &shapeDef, mesh, {1.0f, 1.0f, 1.0f});
    }

    b3MeshData* CreateStaticMeshShape(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices)
    {
        return CreateMesh(vertices, indices);
    }

    void AddStaticBody(b3MeshData* mesh, const glm::mat4& transform, const glm::vec3& scale)
    {
        if (!mesh || !b3World_IsValid(s_world))
            return;
        b3BodyDef bodyDef = b3DefaultBodyDef();
        bodyDef.type = b3_staticBody;
        SetBodyTransform(bodyDef, transform);
        b3BodyId body = b3CreateBody(s_world, &bodyDef);
        b3ShapeDef shapeDef = MakeShapeDef(COL_WORLD, COL_ALL, 0.5f, false, nullptr);
        b3CreateMeshShape(body, &shapeDef, mesh, ToB3Vec3(scale));
        s_bodies.push_back(body);
    }

    b3BodyId CreateRigidBody(float mass, const glm::mat4& transform, b3MeshData* mesh, void* userPtr, float scale)
    {
        if (!mesh || !b3World_IsValid(s_world))
            return {};
        b3BodyDef bodyDef = b3DefaultBodyDef();
        bodyDef.type = mass > 0.0f ? b3_dynamicBody : b3_staticBody;
        SetBodyTransform(bodyDef, transform);
        b3BodyId body = b3CreateBody(s_world, &bodyDef);
        b3ShapeDef shapeDef = MakeShapeDef(COL_WORLD, COL_ALL, 0.5f, false, userPtr);
        float volume = GetMeshVolume(mesh);
        float scaledVolume = volume * scale * scale * scale;
        if (mass > 0.0f && scaledVolume > 0.0f)
            shapeDef.density = mass / scaledVolume;
        if (mass > 0.0f)
        {
            MeshHolder* holder = FindMeshHolder(mesh);
            if (!holder)
            {
                b3DestroyBody(body);
                return {};
            }
            b3HullData* hull =
                b3CreateHull(holder->vertices.data(), static_cast<int>(holder->vertices.size()), static_cast<int>(holder->vertices.size()));
            if (!hull)
            {
                b3DestroyBody(body);
                return {};
            }
            b3Transform local = {{0.0f, 0.0f, 0.0f}, {{0.0f, 0.0f, 0.0f}, 1.0f}};
            b3CreateTransformedHullShape(body, &shapeDef, hull, local, {scale, scale, scale});
            b3DestroyHull(hull);
        }
        else
        {
            b3CreateMeshShape(body, &shapeDef, mesh, {scale, scale, scale});
        }
        b3Body_SetUserData(body, userPtr);
        b3Body_ApplyMassFromShapes(body);
        s_bodies.push_back(body);
        return body;
    }

    b3BodyId CreateGhostObject(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices, const glm::vec3& origin,
                               bool sensor)
    {
        if (!b3World_IsValid(s_world))
            return {};
        b3MeshData* mesh = CreateMesh(vertices, indices);
        if (!mesh)
            return {};
        b3BodyDef bodyDef = b3DefaultBodyDef();
        bodyDef.type = b3_staticBody;
        bodyDef.position = ToB3Vec3(origin);
        b3BodyId body = b3CreateBody(s_world, &bodyDef);
        b3ShapeDef shapeDef = MakeShapeDef(COL_WORLD, sensor ? COL_PLAYER : COL_ALL, 0.5f, sensor, nullptr);
        b3CreateMeshShape(body, &shapeDef, mesh, {1.0f, 1.0f, 1.0f});
        s_bodies.push_back(body);
        return body;
    }

    b3WorldId GetWorld()
    {
        return s_world;
    }

    void RegisterCharacterTouch(Entity* entity, const b3Pos* position, const b3Capsule* capsule)
    {
        UnregisterCharacterTouch(entity);
        if (!entity || !position || !capsule)
            return;
        s_characterTouches.push_back({entity, position, capsule});
    }

    void UnregisterCharacterTouch(Entity* entity)
    {
        s_characterTouches.erase(std::remove_if(s_characterTouches.begin(), s_characterTouches.end(),
                                                [entity](const CharacterTouch& touch) { return touch.entity == entity; }),
                                 s_characterTouches.end());
        for (auto it = s_lastFramePairs.begin(); it != s_lastFramePairs.end();)
            if (it->first == entity || it->second == entity)
                it = s_lastFramePairs.erase(it);
            else
                ++it;
    }
} // namespace Physics
