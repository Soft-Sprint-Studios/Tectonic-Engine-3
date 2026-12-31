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
#include "npc_base.h"
#include "physics.h"
#include <cfloat>
#include <cmath>

namespace
{
    constexpr float NPC_RADIUS = 0.4f;
    constexpr float NPC_STEP_HEIGHT = 0.35f;
    constexpr float NPC_MAX_SLOPE_COS = 0.6427876097f;
    constexpr int NPC_MAX_MOVER_PLANES = 32;

    b3Vec3 ToB3Vec3(const glm::vec3& value)
    {
        return {value.x, value.y, value.z};
    }

    glm::vec3 ToGLMVec3(const b3Vec3& value)
    {
        return {value.x, value.y, value.z};
    }

    b3QueryFilter MakeNPCQueryFilter()
    {
        b3QueryFilter filter = b3DefaultQueryFilter();
        filter.categoryBits = Physics::COL_PLAYER;
        filter.maskBits = Physics::COL_WORLD;
        return filter;
    }

    bool NPCMoverFilter(b3ShapeId shapeId, void*)
    {
        return !b3Shape_IsSensor(shapeId);
    }

    struct PlaneCallbackContext
    {
        b3CollisionPlane* planes;
        int capacity;
        int count;
    };

    bool CollectNPCMoverPlanes(b3ShapeId shapeId, const b3PlaneResult* results, int planeCount, void* context)
    {
        if (b3Shape_IsSensor(shapeId))
            return true;

        auto* callback = static_cast<PlaneCallbackContext*>(context);
        for (int i = 0; i < planeCount && callback->count < callback->capacity; ++i)
            callback->planes[callback->count++] = {results[i].plane, FLT_MAX, 0.0f, true};
        return true;
    }
} // namespace

NPCBase::NPCBase() : m_state(NPCState::Idle)
{
}

NPCBase::~NPCBase()
{
    Physics::UnregisterCharacterTouch(this);
    m_hasCharacter = false;
}

void NPCBase::Spawn(const EntityData& entData)
{
    Entity::Spawn(entData);

    m_health = GetFloat("health", 100.0f);
    m_moveSpeed = GetFloat("speed", 4.5f);

    m_hasCharacter = true;
    m_characterPosition = ToB3Vec3(GetOrigin());
    m_characterVelocity = b3Vec3_zero;
    m_characterCapsule = {{0.0f, -0.475f, 0.0f}, {0.0f, 0.475f, 0.0f}, NPC_RADIUS};
    b3WorldId world = Physics::GetWorld();
    m_characterGravity = b3World_IsValid(world) ? b3World_GetGravity(world).y : -9.81f;
    Physics::RegisterCharacterTouch(this, &m_characterPosition, &m_characterCapsule);
    UpdateGroundState();
    UpdatePhysicsState();
}

void NPCBase::SetOrigin(const glm::vec3& origin)
{
    Entity::SetOrigin(origin);
    if (m_hasCharacter)
    {
        m_characterPosition = ToB3Vec3(GetOrigin());
        m_characterVelocity = b3Vec3_zero;
        UpdateGroundState();
    }
}

void NPCBase::Think(float deltaTime)
{
    if (m_state == NPCState::Dead || !IsEnabled())
        return;

    m_characterVelocity.y += m_characterGravity * deltaTime;
    UpdateMovement(deltaTime);
}

void NPCBase::MoveToPosition(const glm::vec3& targetPos)
{
    auto graph = Nodegraph::Get();
    m_currentPath = graph->FindPath(GetOrigin(), targetPos, m_hullType);

    if (m_currentPath.empty())
    {
        OnPathFailed();
        m_pathIndex = 0;
    }
    else
    {
        m_pathIndex = 0;
    }
}

void NPCBase::StopMoving()
{
    m_currentPath.clear();
    m_pathIndex = 0;
}

void NPCBase::UpdateMovement(float dt)
{
    glm::vec3 delta(0.0f);
    delta.y = m_characterVelocity.y * dt;
    bool reachedDestination = false;

    if (!m_currentPath.empty() && m_pathIndex < static_cast<int>(m_currentPath.size()))
    {
        glm::vec3 currentPos = GetOrigin();
        glm::vec3 targetNode = m_currentPath[m_pathIndex];
        float distToNode = glm::distance(glm::vec2(currentPos.x, currentPos.z), glm::vec2(targetNode.x, targetNode.z));

        if (distToNode < 0.5f)
        {
            ++m_pathIndex;
            if (m_pathIndex >= static_cast<int>(m_currentPath.size()))
            {
                StopMoving();
                OnReachDestination();
                reachedDestination = true;
            }
            else
            {
                targetNode = m_currentPath[m_pathIndex];
            }
        }

        if (!reachedDestination)
        {
            glm::vec3 moveDir = targetNode - currentPos;
            moveDir.y = 0.0f;
            if (glm::length(moveDir) > 0.0001f)
            {
                moveDir = glm::normalize(moveDir);
                delta.x = moveDir.x * m_moveSpeed * dt;
                delta.z = moveDir.z * m_moveSpeed * dt;
            }
            FacePosition(targetNode, dt);
        }
    }

    MoveCharacter(delta);
    m_vecOrigin = ToGLMVec3(m_characterPosition);
}

void NPCBase::FacePosition(const glm::vec3& target, float dt)
{
    glm::vec3 dir = target - GetOrigin();
    if (glm::length(dir) < 0.0001f)
        return;
    dir = glm::normalize(dir);
    float targetYaw = glm::degrees(atan2(dir.x, -dir.z));

    glm::vec3 angles = GetAngles();
    float newYaw = glm::mix(angles.y, targetYaw, m_yawSpeed * dt);
    SetAngles(glm::vec3(angles.x, newYaw, angles.z));
}

bool NPCBase::IsOnGroundAt(const glm::vec3& position) const
{
    b3WorldId world = Physics::GetWorld();
    if (!m_hasCharacter || !b3World_IsValid(world))
        return false;

    glm::vec3 bottomCenter = position + ToGLMVec3(m_characterCapsule.center1);
    b3RayResult ground = b3World_CastRayClosest(world, ToB3Vec3(bottomCenter), {0.0f, -(NPC_RADIUS + 0.08f), 0.0f}, MakeNPCQueryFilter());
    return ground.hit && ground.normal.y >= NPC_MAX_SLOPE_COS;
}

void NPCBase::UpdateGroundState()
{
    m_onGround = IsOnGroundAt(ToGLMVec3(m_characterPosition));
    if (m_onGround && m_characterVelocity.y < 0.0f)
        m_characterVelocity.y = 0.0f;
}

b3Vec3 NPCBase::SweepCharacter(const b3Pos& origin, const b3Vec3& translation, b3CollisionPlane* planes, int& planeCount)
{
    planeCount = 0;
    b3WorldId world = Physics::GetWorld();
    if (!b3World_IsValid(world))
        return b3Vec3_zero;

    b3QueryFilter filter = MakeNPCQueryFilter();
    b3Pos current = origin;
    b3CollisionPlane iterationPlanes[NPC_MAX_MOVER_PLANES];

    for (int iteration = 0; iteration < 5; ++iteration)
    {
        int iterationPlaneCount = 0;
        PlaneCallbackContext callback{iterationPlanes, NPC_MAX_MOVER_PLANES, 0};
        b3World_CollideMover(world, current, &m_characterCapsule, filter, CollectNPCMoverPlanes, &callback);
        iterationPlaneCount = callback.count;

        b3Vec3 targetDelta = b3Sub(translation, b3SubPos(current, origin));
        b3PlaneSolverResult result = b3SolvePlanes(targetDelta, iterationPlanes, iterationPlaneCount);
        b3Vec3 delta = result.delta;
        float fraction = b3World_CastMover(world, current, &m_characterCapsule, delta, filter, NPCMoverFilter, nullptr);
        delta = b3MulSV(fraction, delta);
        current = b3OffsetPos(current, delta);

        for (int i = 0; i < iterationPlaneCount; ++i)
            planes[i] = iterationPlanes[i];
        planeCount = iterationPlaneCount;

        if (b3LengthSquared(delta) < 0.0001f)
            break;
    }

    return b3SubPos(current, origin);
}

bool NPCBase::TryStep(const glm::vec3& horizontalDelta, glm::vec3& steppedPosition)
{
    if (!m_onGround || glm::length(glm::vec2(horizontalDelta.x, horizontalDelta.z)) < 0.0001f)
        return false;

    b3CollisionPlane planes[NPC_MAX_MOVER_PLANES];
    int planeCount = 0;
    b3Pos start = m_characterPosition;
    b3Vec3 up = {0.0f, NPC_STEP_HEIGHT, 0.0f};

    b3Vec3 upDelta = SweepCharacter(start, up, planes, planeCount);
    if (upDelta.y < NPC_STEP_HEIGHT * 0.9f)
        return false;

    b3Pos raised = b3OffsetPos(start, upDelta);
    b3Vec3 acrossDelta = SweepCharacter(raised, ToB3Vec3(horizontalDelta), planes, planeCount);
    if (b3Length(acrossDelta) < glm::length(horizontalDelta) * 0.5f)
        return false;

    b3Pos across = b3OffsetPos(raised, acrossDelta);
    b3Vec3 downDelta = SweepCharacter(across, b3Neg(up), planes, planeCount);
    if (downDelta.y > -NPC_STEP_HEIGHT * 0.9f)
        return false;

    b3Pos landed = b3OffsetPos(across, downDelta);
    if (!IsOnGroundAt(ToGLMVec3(landed)))
        return false;

    steppedPosition = ToGLMVec3(landed);
    return true;
}

void NPCBase::MoveCharacter(const glm::vec3& delta, bool allowStep)
{
    if (!m_hasCharacter)
        return;

    b3Pos start = m_characterPosition;
    b3CollisionPlane planes[NPC_MAX_MOVER_PLANES];
    int planeCount = 0;
    b3Vec3 actual = SweepCharacter(start, ToB3Vec3(delta), planes, planeCount);

    float desiredHorizontal = glm::length(glm::vec2(delta.x, delta.z));
    float actualHorizontal = glm::sqrt(actual.x * actual.x + actual.z * actual.z);
    if (allowStep && m_onGround && actualHorizontal + 0.001f < desiredHorizontal)
    {
        glm::vec3 steppedPosition;
        if (TryStep(glm::vec3(delta.x, 0.0f, delta.z), steppedPosition))
        {
            actual = b3SubPos(ToB3Vec3(steppedPosition), start);
            planeCount = 0;
        }
    }

    m_characterPosition = b3OffsetPos(start, actual);
    if (planeCount > 0)
        m_characterVelocity = b3ClipVector(m_characterVelocity, planes, planeCount);
    UpdateGroundState();
}

bool NPCBase::CanSeeEntity(Entity* target)
{
    if (!target)
        return false;

    glm::vec3 eyePos = GetOrigin() + glm::vec3(0, 1.5f, 0);
    glm::vec3 targetPos = target->GetOrigin() + glm::vec3(0, 1.0f, 0);

    float dist = glm::distance(eyePos, targetPos);
    if (dist > m_viewDistance)
        return false;

    glm::vec3 toTarget = glm::normalize(targetPos - eyePos);
    glm::vec3 forward;
    float yawRad = glm::radians(GetAngles().y + 90.0f);
    forward.x = cos(yawRad);
    forward.y = 0;
    forward.z = -sin(yawRad);

    float dot = glm::dot(forward, toTarget);
    if (dot < cos(glm::radians(m_fov * 0.5f)))
        return false;

    b3WorldId world = Physics::GetWorld();
    if (!b3World_IsValid(world))
        return false;
    b3QueryFilter filter = MakeNPCQueryFilter();
    b3RayResult rayCallback = b3World_CastRayClosest(world, ToB3Vec3(eyePos), ToB3Vec3(targetPos - eyePos), filter);
    return !rayCallback.hit;
}

void NPCBase::TakeDamage(float damage, Entity* attacker)
{
    if (m_state == NPCState::Dead)
        return;

    m_health -= damage;
    if (m_health <= 0.0f)
    {
        m_health = 0.0f;
        m_state = NPCState::Dead;
        FireOutput("OnDeath");

        Physics::UnregisterCharacterTouch(this);
        SetEnabled(false);
    }
}

void NPCBase::AcceptInput(const std::string& input, const std::string& param)
{
    Entity::AcceptInput(input, param);

    if (input == "SetSpeed")
        m_moveSpeed = std::stof(param);
}

void NPCBase::OnSave()
{
    Entity::OnSave();
    AddSaveField(DATA_FIELD(NPCBase, m_health, FieldType::Float));
    AddSaveField(DATA_FIELD(NPCBase, m_state, FieldType::Int32));
}
