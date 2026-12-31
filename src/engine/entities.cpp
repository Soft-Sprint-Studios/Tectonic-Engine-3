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
#include "entities.h"
#include "console.h"
#include "timing.h"
#include "physics.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <sstream>
#include <vector>

std::vector<std::shared_ptr<Entity>> EntityManager::s_entities;
std::vector<EntityManager::DelayedInput> EntityManager::s_delayedInputs;

void Entity::Spawn(const EntityData& entData)
{
    m_keyvalues = entData.keyvalues;
    m_targetName = GetValue("targetname");
    m_parentName = GetValue("parentname");
    m_vecAngles = GetVector("angles", {0, 0, 0});
    m_spawnflags = GetInt("spawnflags", 0);

    // Start disabled flag
    if (HasSpawnFlag(1))
        m_enabled = false;

    m_outputs = entData.outputs;
}

void Entity::Think(float deltaTime)
{
}

// Handle the base entity enable/disable
void Entity::AcceptInput(const std::string& inputName, const std::string& parameter)
{
    if (inputName == "Enable")
    {
        SetEnabled(true);
    }
    else if (inputName == "Disable")
    {
        SetEnabled(false);
    }
    else if (inputName == "Toggle")
    {
        SetEnabled(!m_enabled);
    }
    else if (inputName == "SetParent")
    {
        auto parent = EntityManager::FindEntityByName(parameter);
        if (parent)
            SetParent(parent.get());
    }
    else if (inputName == "ClearParent")
    {
        SetParent(nullptr);
    }
}

void Entity::Touch(Entity* other)
{
}

void Entity::EndTouch(Entity* other)
{
}

void Entity::Stay(Entity* other)
{
}

void Entity::OnPress(Entity* activator)
{
}

void Entity::TakeDamage(float damage, Entity* attacker)
{
}

void Entity::OnSave()
{
    AddSaveField(DATA_FIELD(Entity, m_enabled, FieldType::Bool));
    AddSaveField(DATA_FIELD(Entity, m_parentName, FieldType::String));
    AddSaveField(DATA_FIELD(Entity, m_vecOrigin, FieldType::Vec3));
    AddSaveField(DATA_FIELD(Entity, m_vecAngles, FieldType::Vec3));
    AddSaveField(DATA_FIELD(Entity, m_bmodelIndex, FieldType::Int32));
}

int Entity::GetBModelIndex() const
{
    return m_bmodelIndex;
}

bool Entity::IsEnabled() const
{
    return m_enabled;
}

void Entity::SetEnabled(bool state)
{
    m_enabled = state;
    UpdatePhysicsState();
}

bool Entity::HasSpawnFlag(int bit) const
{
    return (m_spawnflags & bit) != 0;
}

void Entity::SetSpawnFlag(int bit, bool state)
{
    if (state)
        m_spawnflags |= bit;
    else
        m_spawnflags &= ~bit;

    m_keyvalues["spawnflags"] = std::to_string(m_spawnflags);
}

void Entity::FireOutput(const std::string& outputName)
{
    for (auto& [name, io] : m_outputs)
    {
        bool match = (name.length() == outputName.length()) &&
                     std::equal(name.begin(), name.end(), outputName.begin(),
                                [](unsigned char c1, unsigned char c2) { return std::tolower(c1) == std::tolower(c2); });

        if (match)
        {
            auto target = EntityManager::FindEntityByName(io.targetEntity);
            if (target)
            {
                if (io.delay <= 0.0f)
                {
                    target->AcceptInput(io.input, io.parameter);
                }
                else
                {
                    EntityManager::DelayedInput di;
                    di.target = target;
                    di.input = io.input;
                    di.parameter = io.parameter;
                    di.fireTime = (float)Time::TotalTime() + io.delay;
                    EntityManager::AddDelayedInput(di);
                }
            }
        }
    }
}

Entity* Entity::GetParent() const
{
    return m_parent;
}

void Entity::SetParent(Entity* parent)
{
    glm::vec3 worldPos = GetOrigin();
    glm::vec3 worldAng = GetAngles();

    m_parent = parent;

    if (m_parent)
    {
        m_vecOrigin = worldPos - m_parent->GetOrigin();
        m_vecAngles = worldAng - m_parent->GetAngles();
    }
    else
    {
        m_vecOrigin = worldPos;
        m_vecAngles = worldAng;
    }
}

glm::vec3 Entity::GetOrigin() const
{
    if (m_parent)
        return m_parent->GetOrigin() + m_vecOrigin;
    return m_vecOrigin;
}

void Entity::SetOrigin(const glm::vec3& origin)
{
    if (m_parent)
        m_vecOrigin = origin - m_parent->GetOrigin();
    else
        m_vecOrigin = origin;

    UpdatePhysicsTransform();
}

glm::vec3 Entity::GetAngles() const
{
    if (m_parent)
        return m_parent->GetAngles() + m_vecAngles;
    return m_vecAngles;
}

void Entity::SetAngles(const glm::vec3& angles)
{
    if (m_parent)
        m_vecAngles = angles - m_parent->GetAngles();
    else
        m_vecAngles = angles;
}

std::string Entity::GetClassName() const
{
    return m_className;
}

std::string Entity::GetTargetName() const
{
    return m_targetName;
}

std::string Entity::GetValue(const std::string& key, const std::string& defaultVal) const
{
    auto it = m_keyvalues.find(key);
    return (it != m_keyvalues.end()) ? it->second : defaultVal;
}

int Entity::GetInt(const std::string& key, int defaultVal) const
{
    auto it = m_keyvalues.find(key);
    if (it == m_keyvalues.end())
        return defaultVal;
    return std::stoi(it->second);
}

float Entity::GetFloat(const std::string& key, float defaultVal) const
{
    auto it = m_keyvalues.find(key);
    if (it == m_keyvalues.end())
        return defaultVal;
    return std::stof(it->second);
}

glm::vec3 Entity::GetVector(const std::string& key, const glm::vec3& defaultVal) const
{
    auto it = m_keyvalues.find(key);
    if (it == m_keyvalues.end())
        return defaultVal;

    glm::vec3 result;
    std::stringstream ss(it->second);
    if (ss >> result.x >> result.y >> result.z)
        return result;
    return defaultVal;
}

glm::vec4 Entity::GetVector4(const std::string& key, const glm::vec4& defaultVal) const
{
    auto it = m_keyvalues.find(key);
    if (it == m_keyvalues.end())
        return defaultVal;

    glm::vec4 result;
    std::stringstream ss(it->second);
    if (ss >> result.x >> result.y >> result.z >> result.w)
        return result;
    return defaultVal;
}

void Entity::SetPhysObject(b3BodyId body)
{
    m_physObject = body;
    if (!b3Body_IsValid(body))
        return;

    b3Body_SetUserData(body, this);
    int shapeCount = b3Body_GetShapeCount(body);
    if (shapeCount <= 0)
        return;

    std::vector<b3ShapeId> shapes(shapeCount);
    int count = b3Body_GetShapes(body, shapes.data(), shapeCount);
    for (int i = 0; i < count; ++i)
        b3Shape_SetUserData(shapes[i], this);
}

b3ShapeId Entity::GetPhysShape() const
{
    if (!HasPhysObject() || b3Body_GetShapeCount(m_physObject) <= 0)
        return b3_nullShapeId;

    b3ShapeId shape = b3_nullShapeId;
    b3Body_GetShapes(m_physObject, &shape, 1);
    return shape;
}

bool Entity::GetPhysicsAABB(glm::vec3& mins, glm::vec3& maxs, bool localSpace) const
{
    if (!HasPhysObject())
        return false;

    if (!localSpace)
    {
        b3AABB bounds = b3Body_ComputeAABB(m_physObject);
        mins = {bounds.lowerBound.x, bounds.lowerBound.y, bounds.lowerBound.z};
        maxs = {bounds.upperBound.x, bounds.upperBound.y, bounds.upperBound.z};
        return true;
    }

    b3ShapeId shape = GetPhysShape();
    if (!b3Shape_IsValid(shape))
        return false;

    b3AABB bounds = {};
    if (b3Shape_GetType(shape) == b3_meshShape)
    {
        b3Mesh mesh = b3Shape_GetMesh(shape);
        if (!mesh.data)
            return false;
        bounds = mesh.data->bounds;
    }
    else if (b3Shape_GetType(shape) == b3_hullShape)
    {
        const b3HullData* hull = b3Shape_GetHull(shape);
        if (!hull)
            return false;
        bounds = hull->aabb;
    }
    else
    {
        return false;
    }

    mins = {bounds.lowerBound.x, bounds.lowerBound.y, bounds.lowerBound.z};
    maxs = {bounds.upperBound.x, bounds.upperBound.y, bounds.upperBound.z};
    return true;
}

void Entity::UpdatePhysicsState()
{
    if (!HasPhysObject())
        return;

    int shapeCount = b3Body_GetShapeCount(m_physObject);
    if (shapeCount <= 0)
        return;

    std::vector<b3ShapeId> shapes(shapeCount);
    int count = b3Body_GetShapes(m_physObject, shapes.data(), shapeCount);
    for (int i = 0; i < count; ++i)
    {
        b3ShapeId shape = shapes[i];
        if (!b3Shape_IsValid(shape) || b3Shape_IsSensor(shape))
            continue;

        b3Filter filter = b3Shape_GetFilter(shape);
        filter.maskBits = (m_enabled && IsCollidable()) ? Physics::COL_ALL : Physics::COL_NOTHING;
        b3Shape_SetFilter(shape, filter, true);
    }
}

void Entity::UpdatePhysicsTransform()
{
    if (!HasPhysObject())
        return;

    glm::vec3 worldPos = GetOrigin();
    glm::vec3 ang = GetAngles();
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), worldPos);
    transform = glm::rotate(transform, glm::radians(ang.y), {0, 1, 0});
    transform = glm::rotate(transform, glm::radians(ang.x), {1, 0, 0});
    transform = glm::rotate(transform, glm::radians(ang.z), {0, 0, 1});
    glm::quat rotation{glm::mat3(transform)};

    b3Body_SetTransform(m_physObject, {worldPos.x, worldPos.y, worldPos.z}, {{rotation.x, rotation.y, rotation.z}, rotation.w});
}

void EntityManager::UpdateAll(float deltaTime)
{
    float currentTime = Time::TotalTime();
    for (auto it = s_delayedInputs.begin(); it != s_delayedInputs.end();)
    {
        if (currentTime >= it->fireTime)
        {
            if (it->target)
                it->target->AcceptInput(it->input, it->parameter);
            it = s_delayedInputs.erase(it);
        }
        else
        {
            it++;
        }
    }

    for (auto& ent : s_entities)
    {
        if (ent->IsEnabled())
        {
            ent->Think(deltaTime);

            if (ent->GetParent() && ent->HasPhysObject())
                ent->UpdatePhysicsTransform();
        }
    }
}

void EntityManager::Shutdown()
{
    s_entities.clear();
    s_delayedInputs.clear();
}

std::shared_ptr<Entity> EntityManager::SpawnEntity(const std::string& className, const EntityData& entData)
{
    // Do we have worldspawn or lights? Ignore!
    if (className == "worldspawn" || className == "light" || className == "light_spot")
        return nullptr;

    auto& factory = GetFactory();
    auto it = factory.find(className);
    if (it == factory.end())
    {
        Console::Warn("Unknown entity class: " + className);
        return nullptr;
    }

    std::shared_ptr<Entity> ent = it->second();
    ent->m_className = className;
    if (entData.modelIndex >= 0)
        ent->m_bmodelIndex = entData.modelIndex;

    auto originIt = entData.keyvalues.find("origin");
    if (originIt != entData.keyvalues.end())
    {
        std::stringstream ss(originIt->second);
        glm::vec3 rawPos;
        if (ss >> rawPos.x >> rawPos.y >> rawPos.z)
            ent->m_vecOrigin = rawPos;
    }

    ent->Spawn(entData);
    s_entities.push_back(ent);

    return ent;
}

std::shared_ptr<Entity> EntityManager::FindEntityByClass(const std::string& className)
{
    for (auto& ent : s_entities)
        if (ent->GetClassName() == className)
            return ent;
    return nullptr;
}

std::shared_ptr<Entity> EntityManager::FindEntityByName(const std::string& name)
{
    for (auto& ent : s_entities)
        if (ent->m_targetName == name)
            return ent;
    return nullptr;
}

void EntityManager::RelinkAllParents(bool recalculateOffsets)
{
    for (auto& ent : s_entities)
    {
        if (!ent->m_parentName.empty())
        {
            auto parent = FindEntityByName(ent->m_parentName);
            if (parent)
            {
                if (recalculateOffsets)
                    ent->SetParent(parent.get());
                else
                    ent->m_parent = parent.get();
            }
        }
        else
        {
            ent->m_parent = nullptr;
        }
    }
}