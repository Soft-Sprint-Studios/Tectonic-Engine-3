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
#include "player.h"
#include "weapons.h"
#include "console.h"
#include "cvar.h"
#include "concmd.h"
#include "dynamic_light.h"
#include "shake.h"
#include <glm/gtx/string_cast.hpp>
#include "maps.h"
#include <cfloat>
#include <cmath>

namespace
{
    constexpr float PLAYER_RADIUS = 0.4f;
    constexpr float PLAYER_STAND_HEIGHT = 1.75f;
    constexpr float PLAYER_CROUCH_HEIGHT = PLAYER_STAND_HEIGHT * 0.5f;
    constexpr float PLAYER_STEP_HEIGHT = 0.35f;
    constexpr float PLAYER_MAX_SLOPE_COS = 0.6427876097f;
    constexpr int MAX_MOVER_PLANES = 32;

    b3Vec3 ToB3Vec3(const glm::vec3& value)
    {
        return {value.x, value.y, value.z};
    }

    glm::vec3 ToGLMVec3(const b3Vec3& value)
    {
        return {value.x, value.y, value.z};
    }

    b3QueryFilter MakePlayerQueryFilter()
    {
        b3QueryFilter filter = b3DefaultQueryFilter();
        filter.categoryBits = Physics::COL_PLAYER;
        filter.maskBits = Physics::COL_WORLD;
        return filter;
    }

    bool MoverFilter(b3ShapeId shapeId, void*)
    {
        return !b3Shape_IsSensor(shapeId);
    }

    struct PlaneCallbackContext
    {
        b3CollisionPlane* planes;
        int capacity;
        int count;
    };

    bool CollectMoverPlanes(b3ShapeId shapeId, const b3PlaneResult* results, int planeCount, void* context)
    {
        if (b3Shape_IsSensor(shapeId))
            return true;

        auto* callback = static_cast<PlaneCallbackContext*>(context);
        for (int i = 0; i < planeCount && callback->count < callback->capacity; ++i)
            callback->planes[callback->count++] = {results[i].plane, FLT_MAX, 0.0f, true};
        return true;
    }

    Entity* EntityFromShape(b3ShapeId shapeId)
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
} // namespace

CVar cl_sensitivity("cl_sensitivity", "1.0", "Mouse sensitivity multiplier.", CVAR_SAVE);
CVar cl_walk_speed("cl_walk_speed", "3.64", "Player walking speed.", CVAR_SAVE);
CVar cl_crouch_speed("cl_crouch_speed", "1.82", "Player crouching speed.", CVAR_SAVE);
CVar cl_noclip_speed("cl_noclip_speed", "4.0", "Speed while in noclip mode.", CVAR_SAVE);
CVar cl_sprint_speed("cl_sprint_speed", "5.0", "Player sprinting speed.", CVAR_SAVE);
CVar cl_jump_force("cl_jump_force", "5.0", "Initial upward velocity of a jump.", CVAR_SAVE);
CVar cl_view_height("cl_view_height", "1.5", "Standing eye level height.", CVAR_SAVE);
CVar cl_crouch_height("cl_crouch_height", "0.7", "Crouching eye level height.", CVAR_SAVE);
CVar cl_view_interp("cl_view_interp", "12.0", "Speed of view height interpolation.", CVAR_SAVE);
CVar cl_thirdperson("cl_thirdperson", "0", "Enable third person camera view.", CVAR_SAVE);
CVar cl_thirdperson_dist("cl_thirdperson_dist", "3.0", "Third person camera distance.", CVAR_SAVE);

CON_COMMAND(noclip, "Toggles player noclip mode")
{
    auto ent = EntityManager::FindEntityByClass("info_player_start");
    if (ent)
    {
        auto player = std::dynamic_pointer_cast<Player>(ent);
        player->SetNoclip(!player->IsNoclip());
        Console::Log(player->IsNoclip() ? "Noclip ON" : "Noclip OFF");
    }
}

Player::~Player()
{
    Physics::UnregisterCharacterTouch(this);
    m_hasCharacter = false;
}

void Player::LinkCamera(Camera* cam)
{
    m_camera = cam;
    if (m_camera)
    {
        m_camera->yaw = m_spawnYaw;
        m_camera->pitch = m_spawnPitch;
    }
}

void Player::LinkInput(Input* input)
{
    m_input = input;
}

void Player::Spawn(const EntityData& entData)
{
    Entity::Spawn(entData);

    m_hasCharacter = true;
    m_characterPosition = ToB3Vec3(GetOrigin());
    m_characterVelocity = b3Vec3_zero;
    m_isCrouching = false;
    UpdateCapsuleHeight();
    Physics::UnregisterCharacterTouch(this);
    if (!m_noclip)
        Physics::RegisterCharacterTouch(this, &m_characterPosition, &m_characterCapsule);
    m_currentFOV = CVar::GetFloat("cl_fov", 75.0f);
    m_targetFOV = m_currentFOV;

    m_spawnYaw = -m_vecAngles.y;
    m_spawnPitch = -m_vecAngles.x;

    RestoreDefaultGravity();
    UpdateGroundState();

    m_flashlight = DynamicLights::CreateSpotLight(GetOrigin(), glm::vec3(0, 0, 1), glm::vec3(1.0f, 1.0f, 0.9f), 4.0f, 15.0f, 30.0f);
    if (m_flashlight)
    {
        m_flashlight->SetActive(false);
        m_flashlight->GetDef().castsShadows = false;
    }

    Weapons::Init();
    Weapons::SelectWeapon(0);
}

void Player::UpdateCapsuleHeight()
{
    float height = m_isCrouching ? PLAYER_CROUCH_HEIGHT : PLAYER_STAND_HEIGHT;
    float halfSegment = glm::max(0.0f, height * 0.5f - PLAYER_RADIUS);
    m_characterCapsule.center1 = {0.0f, -halfSegment, 0.0f};
    m_characterCapsule.center2 = {0.0f, halfSegment, 0.0f};
    m_characterCapsule.radius = PLAYER_RADIUS;
}

b3RayResult Player::CastPlayerRay(const glm::vec3& start, const glm::vec3& end) const
{
    b3WorldId world = Physics::GetWorld();
    if (!m_hasCharacter || !b3World_IsValid(world))
        return {};
    return b3World_CastRayClosest(world, ToB3Vec3(start), ToB3Vec3(end - start), MakePlayerQueryFilter());
}

bool Player::IsOnGroundAt(const glm::vec3& position) const
{
    b3WorldId world = Physics::GetWorld();
    if (!m_hasCharacter || !b3World_IsValid(world))
        return false;

    glm::vec3 bottomCenter = position + ToGLMVec3(m_characterCapsule.center1);
    b3RayResult ground =
        b3World_CastRayClosest(world, ToB3Vec3(bottomCenter), {0.0f, -(PLAYER_RADIUS + 0.08f), 0.0f}, MakePlayerQueryFilter());
    return ground.hit && ground.normal.y >= PLAYER_MAX_SLOPE_COS;
}

void Player::UpdateGroundState()
{
    m_onGround = IsOnGroundAt(ToGLMVec3(m_characterPosition));
    if (m_onGround && m_characterVelocity.y < 0.0f)
        m_characterVelocity.y = 0.0f;
}

b3Vec3 Player::SweepCharacter(const b3Pos& origin, const b3Vec3& translation, b3CollisionPlane* planes, int& planeCount)
{
    planeCount = 0;
    b3WorldId world = Physics::GetWorld();
    if (!b3World_IsValid(world))
        return b3Vec3_zero;

    b3QueryFilter filter = MakePlayerQueryFilter();
    b3Pos current = origin;
    b3CollisionPlane iterationPlanes[MAX_MOVER_PLANES];

    for (int iteration = 0; iteration < 5; ++iteration)
    {
        int iterationPlaneCount = 0;
        PlaneCallbackContext callback{iterationPlanes, MAX_MOVER_PLANES, 0};
        b3World_CollideMover(world, current, &m_characterCapsule, filter, CollectMoverPlanes, &callback);
        iterationPlaneCount = callback.count;

        b3Vec3 targetDelta = b3Sub(translation, b3SubPos(current, origin));
        b3PlaneSolverResult result = b3SolvePlanes(targetDelta, iterationPlanes, iterationPlaneCount);
        b3Vec3 delta = result.delta;
        float fraction = b3World_CastMover(world, current, &m_characterCapsule, delta, filter, MoverFilter, nullptr);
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

bool Player::TryStep(const glm::vec3& horizontalDelta, glm::vec3& steppedPosition)
{
    if (!m_onGround || glm::length(glm::vec2(horizontalDelta.x, horizontalDelta.z)) < 0.0001f)
        return false;

    b3CollisionPlane planes[MAX_MOVER_PLANES];
    int planeCount = 0;
    b3Pos start = m_characterPosition;
    b3Vec3 up = {0.0f, PLAYER_STEP_HEIGHT, 0.0f};

    b3Vec3 upDelta = SweepCharacter(start, up, planes, planeCount);
    if (upDelta.y < PLAYER_STEP_HEIGHT * 0.9f)
        return false;

    b3Pos raised = b3OffsetPos(start, upDelta);
    b3Vec3 acrossDelta = SweepCharacter(raised, ToB3Vec3(horizontalDelta), planes, planeCount);
    if (b3Length(acrossDelta) < glm::length(horizontalDelta) * 0.5f)
        return false;

    b3Pos across = b3OffsetPos(raised, acrossDelta);
    b3Vec3 downDelta = SweepCharacter(across, b3Neg(up), planes, planeCount);
    if (downDelta.y > -PLAYER_STEP_HEIGHT * 0.9f)
        return false;

    b3Pos landed = b3OffsetPos(across, downDelta);
    if (!IsOnGroundAt(ToGLMVec3(landed)))
        return false;

    steppedPosition = ToGLMVec3(landed);
    return true;
}

void Player::MoveCharacter(const glm::vec3& delta, bool allowStep)
{
    if (!m_hasCharacter)
        return;

    b3Pos start = m_characterPosition;
    b3CollisionPlane planes[MAX_MOVER_PLANES];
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

void Player::Think(float deltaTime)
{
    if (!m_camera || !m_input || !m_hasCharacter)
        return;

    if (m_viewOverride)
    {
        m_camera->position = m_viewOverride->GetOrigin();
        glm::vec3 ang = m_viewOverride->GetAngles();
        m_camera->pitch = -ang.x;
        m_camera->yaw = -ang.y;
        return;
    }

    if (std::abs(m_currentFOV - m_targetFOV) > 0.01f)
    {
        float dir = (m_targetFOV > m_currentFOV) ? 1.0f : -1.0f;
        m_currentFOV += dir * m_fovSpeed * deltaTime;

        if ((dir > 0.0f && m_currentFOV > m_targetFOV) || (dir < 0.0f && m_currentFOV < m_targetFOV))
            m_currentFOV = m_targetFOV;
    }
    else if (m_targetFOV == m_currentFOV && m_fovSpeed == 0.0f)
    {
        m_currentFOV = CVar::GetFloat("cl_fov", 75.0f);
        m_targetFOV = m_currentFOV;
    }

    m_camera->SetFOV(m_currentFOV);

    if (m_saveYaw != 0.0f || m_savePitch != 0.0f)
    {
        m_camera->yaw = m_saveYaw;
        m_camera->pitch = m_savePitch;
        m_saveYaw = 0.0f;
        m_savePitch = 0.0f;
    }

    float mouseSensitivity = 0.15f * cl_sensitivity.GetFloat();
    m_camera->yaw += m_input->GetMouseDeltaX() * mouseSensitivity;
    m_camera->pitch -= m_input->GetMouseDeltaY() * mouseSensitivity;
    m_camera->pitch = glm::clamp(m_camera->pitch, -89.0f, 89.0f);

    if (m_input->GetKeyDown(SDL_SCANCODE_F) && m_flashlight)
    {
        m_flashlightOn = !m_flashlightOn;
        m_flashlight->SetActive(m_flashlightOn);
        m_sndFlashlight.SetPosition(m_camera->position);
        m_sndFlashlight.SetVolume(0.3f);
        m_sndFlashlight.Play("sounds/flashlight_toggle.mp3");
    }

    if (m_flashlightOn && m_flashlight)
    {
        m_flashlight->SetPosition(m_camera->position);
        float lerpSpeed = 15.0f;
        m_smoothedFlashlightDir = glm::mix(m_smoothedFlashlightDir, m_camera->GetForward(), deltaTime * lerpSpeed);
        m_flashlight->SetDirection(normalize(m_smoothedFlashlightDir));
    }

    if (m_input->GetKeyDown(SDL_SCANCODE_SPACE) && m_onGround && !m_noclip)
    {
        m_characterVelocity.y = cl_jump_force.GetFloat();
        m_onGround = false;
        m_sndJump.SetPosition(GetOrigin());
        m_sndJump.SetVolume(0.5f);
        m_sndJump.Play("sounds/jump.mp3");
    }

    if (m_input->GetKeyDown(SDL_SCANCODE_1))
        Weapons::SelectWeapon(0);

    if (!m_noclip && (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)))
        Weapons::Fire(m_camera->position, m_camera->GetForward(), this);

    bool wantCrouch = m_input->GetKey(SDL_SCANCODE_LCTRL);
    if (wantCrouch && !m_isCrouching)
    {
        m_isCrouching = true;
        UpdateCapsuleHeight();
    }
    else if (!wantCrouch && m_isCrouching)
    {
        glm::vec3 rayStart = m_camera->position;
        glm::vec3 rayEnd = rayStart + glm::vec3(0.0f, cl_view_height.GetFloat() - cl_crouch_height.GetFloat(), 0.0f);
        b3RayResult ceilingCheck = CastPlayerRay(rayStart, rayEnd);

        if (!ceilingCheck.hit)
        {
            m_isCrouching = false;
            UpdateCapsuleHeight();
            float heightDelta = (cl_view_height.GetFloat() - cl_crouch_height.GetFloat()) * 0.5f;
            m_characterPosition.y += heightDelta;
            m_characterVelocity = b3Vec3_zero;
            UpdateGroundState();
        }
    }

    if (m_input->GetKeyDown(SDL_SCANCODE_E))
    {
        glm::vec3 rayFrom = m_camera->position;
        glm::vec3 rayTo = rayFrom + m_camera->GetForward() * 2.0f;
        b3RayResult rayCallback = CastPlayerRay(rayFrom, rayTo);

        if (rayCallback.hit)
        {
            if (Entity* hitEnt = EntityFromShape(rayCallback.shapeId))
                hitEnt->OnPress(this);
        }
    }

    glm::vec3 forward = m_camera->GetForward();
    glm::vec3 flatForward = glm::normalize(glm::vec3(forward.x, 0.0f, forward.z));
    glm::vec3 right = glm::normalize(glm::cross(flatForward, glm::vec3(0, 1, 0)));

    glm::vec3 wishDir(0.0f);
    bool isSprinting = m_input->GetKey(SDL_SCANCODE_LSHIFT) && !m_isCrouching;
    float baseSpeed = isSprinting ? cl_sprint_speed.GetFloat() : cl_walk_speed.GetFloat();

    float fovMod = isSprinting ? 5.0f : 0.0f;
    float targetBaseFOV = CVar::GetFloat("cl_fov");

    if (m_targetFOV == targetBaseFOV || m_targetFOV == targetBaseFOV + 5.0f)
    {
        m_targetFOV = targetBaseFOV + fovMod;
        m_fovSpeed = 15.0f;
    }

    baseSpeed *= m_moveMultiplier;

    if (m_isCrouching && !m_noclip)
        baseSpeed = cl_crouch_speed.GetFloat();

    glm::vec3 moveForward = m_noclip ? forward : flatForward;

    if (m_input->GetKey(SDL_SCANCODE_W))
        wishDir += moveForward;
    if (m_input->GetKey(SDL_SCANCODE_S))
        wishDir -= moveForward;
    if (m_input->GetKey(SDL_SCANCODE_A))
        wishDir -= right;
    if (m_input->GetKey(SDL_SCANCODE_D))
        wishDir += right;

    if (glm::length(wishDir) > 0.1f)
        wishDir = glm::normalize(wishDir) * baseSpeed;

    if (m_noclip)
    {
        float noclipSpeed = cl_noclip_speed.GetFloat();
        if (isSprinting)
            noclipSpeed *= 2.0f;

        m_camera->position += wishDir * noclipSpeed * deltaTime;
        m_characterPosition = ToB3Vec3(m_camera->position - glm::vec3(0.0f, 1.5f, 0.0f));
        m_characterVelocity = b3Vec3_zero;
        m_onGround = false;
        glm::vec3 worldPos = ToGLMVec3(m_characterPosition);
        m_vecOrigin = m_parent ? worldPos - m_parent->GetOrigin() : worldPos;
    }
    else if (m_onLadder)
    {
        m_characterGravity = 0.0f;
        m_characterVelocity = b3Vec3_zero;

        bool isSprinting = m_input->GetKey(SDL_SCANCODE_LSHIFT);
        float climbSpeed = m_climbSpeed * (isSprinting ? 1.6f : 1.0f);
        glm::vec3 climbDir(0, 0, 0);

        if (m_input->GetKey(SDL_SCANCODE_W))
            climbDir.y += climbSpeed;
        if (m_input->GetKey(SDL_SCANCODE_S))
            climbDir.y -= climbSpeed;
        if (m_input->GetKey(SDL_SCANCODE_A))
            climbDir -= right * 1.5f;
        if (m_input->GetKey(SDL_SCANCODE_D))
            climbDir += right * 1.5f;

        MoveCharacter(climbDir * deltaTime, false);
        glm::vec3 worldPos = ToGLMVec3(m_characterPosition);
        m_camera->position = worldPos + glm::vec3(0.0f, m_viewHeight, 0.0f);
        m_vecOrigin = m_parent ? worldPos - m_parent->GetOrigin() : worldPos;
    }
    else
    {
        m_characterVelocity.y += m_characterGravity * deltaTime;

        glm::vec3 horizontalVelocity = wishDir + m_pushVelocity;
        horizontalVelocity.y = 0.0f;
        m_pushVelocity = glm::vec3(0.0f);

        glm::vec3 delta = horizontalVelocity * deltaTime;
        delta.y += m_characterVelocity.y * deltaTime;
        MoveCharacter(delta);

        float targetHeight = m_isCrouching ? cl_crouch_height.GetFloat() : cl_view_height.GetFloat();
        float interpFactor = 1.0f - exp(-cl_view_interp.GetFloat() * deltaTime);
        m_viewHeight = glm::mix(m_viewHeight, targetHeight, interpFactor);

        glm::vec3 worldPos = ToGLMVec3(m_characterPosition);
        glm::vec3 eyePos = worldPos + glm::vec3(0.0f, m_viewHeight, 0.0f);

        if (cl_thirdperson.GetInt() > 0)
        {
            glm::vec3 targetPos = eyePos - forward * cl_thirdperson_dist.GetFloat();
            b3RayResult rayCallback = CastPlayerRay(eyePos, targetPos);

            if (rayCallback.hit)
            {
                float hitDist = cl_thirdperson_dist.GetFloat() * rayCallback.fraction;
                float safeDist = glm::max(0.0f, hitDist - 0.35f);
                m_camera->position = eyePos - forward * safeDist;
            }
            else
            {
                m_camera->position = targetPos;
            }
        }
        else
        {
            m_camera->position = eyePos;
        }

        if (m_onGround && glm::length(wishDir) > 0.1f)
        {
            float stepInterval = m_isCrouching ? 0.6f : (isSprinting ? 0.3f : 0.45f);
            m_stepTimer += deltaTime;

            if (m_stepTimer >= stepInterval)
            {
                m_sndStep.SetPosition(GetOrigin());
                m_sndStep.SetVolume(m_isCrouching ? 0.2f : (isSprinting ? 0.6f : 0.4f));
                m_sndStep.Play("sounds/footstep.mp3");
                m_stepTimer = 0.0f;
            }
        }
        else
        {
            m_stepTimer = 0.0f;
        }

        m_camera->position += Shake::GetPositionOffset();
        glm::vec3 angShake = Shake::GetAngleOffset();
        m_camera->pitch += angShake.x;
        m_camera->yaw += angShake.y;

        m_vecOrigin = m_parent ? worldPos - m_parent->GetOrigin() : worldPos;
    }
}

void Player::SetNoclip(bool state)
{
    bool wasNoclip = m_noclip;
    m_noclip = state;
    if (m_hasCharacter)
    {
        if (state && !wasNoclip)
            Physics::UnregisterCharacterTouch(this);
        else if (!state && wasNoclip)
            Physics::RegisterCharacterTouch(this, &m_characterPosition, &m_characterCapsule);
        m_characterVelocity = b3Vec3_zero;
        m_onGround = false;
        if (!state && m_camera)
        {
            m_characterPosition = ToB3Vec3(m_camera->position - glm::vec3(0.0f, 1.5f, 0.0f));
            UpdateGroundState();
        }
    }
}

void Player::SetOrigin(const glm::vec3& origin)
{
    if (glm::distance(GetOrigin(), origin) > 0.1f)
    {
        Entity::SetOrigin(origin);

        if (m_hasCharacter)
        {
            m_characterPosition = ToB3Vec3(origin);
            m_characterVelocity = b3Vec3_zero;
            m_onGround = false;
            UpdateGroundState();
        }
    }
    else
    {
        Entity::SetOrigin(origin);
    }
}

void Player::SetGravity(float newGravityY)
{
    if (m_hasCharacter)
        m_characterGravity = newGravityY;
}

void Player::RestoreDefaultGravity()
{
    if (m_hasCharacter)
        m_characterGravity = CVar::GetFloat("sv_gravity", -9.81f);
}

glm::vec3 Player::GetViewForward() const
{
    return m_camera ? m_camera->GetForward() : glm::vec3(0.0f, 0.0f, 1.0f);
}

void Player::SetViewOverride(Entity* ent)
{
    m_viewOverride = ent;
}

Entity* Player::GetViewOverride() const
{
    return m_viewOverride;
}

void Player::TakeDamage(float amount)
{
    if (m_noclip || !IsEnabled())
        return;

    m_health -= amount;
    if (m_health <= 0.0f)
    {
        m_health = 0.0f;
        Console::Log("Player Died!.");
    }
}

float Player::GetHealth() const
{
    return m_health;
}

bool Player::IsRenderable() const
{
    return cl_thirdperson.GetInt() > 0;
}

void Player::SetFOV(float targetFov, float duration)
{
    m_targetFOV = targetFov;
    if (duration <= 0.0f)
    {
        m_currentFOV = targetFov;
        m_fovSpeed = 0.0f;
    }
    else
    {
        m_fovSpeed = std::abs(m_targetFOV - m_currentFOV) / duration;
    }
}

void Player::SetMoveMultiplier(float mul)
{
    m_moveMultiplier = mul;
}

void Player::SetOnLadder(bool state)
{
    m_onLadder = state;
}

void Player::ApplyPushVelocity(const glm::vec3& vel)
{
    m_pushVelocity += vel;
}

void Player::SetClimbSpeed(float speed)
{
    m_climbSpeed = speed;
}

bool Player::IsOnLadder() const
{
    return m_onLadder;
}

void Player::OnSave()
{
    Entity::OnSave();

    if (m_camera)
    {
        m_saveYaw = m_camera->yaw;
        m_savePitch = m_camera->pitch;
    }

    AddSaveField(DATA_FIELD(Player, m_flashlightOn, FieldType::Bool));
    AddSaveField(DATA_FIELD(Player, m_viewHeight, FieldType::Float));
    AddSaveField(DATA_FIELD(Player, m_isCrouching, FieldType::Bool));
    AddSaveField(DATA_FIELD(Player, m_noclip, FieldType::Bool));
    AddSaveField(DATA_FIELD(Player, m_saveYaw, FieldType::Float));
    AddSaveField(DATA_FIELD(Player, m_savePitch, FieldType::Float));
    AddSaveField(DATA_FIELD(Player, m_health, FieldType::Float));
}

LINK_ENTITY_TO_CLASS("info_player_start", Player)
