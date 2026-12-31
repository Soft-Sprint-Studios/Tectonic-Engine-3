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
#include "camera.h"
#include "input.h"
#include "entities.h"
#include "dynamic_light.h"
#include "sound.h"

#include <box3d/box3d.h>

class Player : public Entity
{
public:
    ~Player();

    void Spawn(const EntityData& entData) override;
    void Think(float deltaTime) override;

    void LinkCamera(Camera* cam);
    void LinkInput(Input* input);

    void SetNoclip(bool state);
    void SetOrigin(const glm::vec3& origin) override;
    void SetGravity(float newGravityY);
    void SetFOV(float targetFov, float duration);
    void SetMoveMultiplier(float mul);
    void SetOnLadder(bool state);
    void ApplyPushVelocity(const glm::vec3& vel);
    void SetClimbSpeed(float speed);
    bool IsOnLadder() const;
    void RestoreDefaultGravity();
    glm::vec3 GetViewForward() const;

    void SetViewOverride(Entity* ent);
    Entity* GetViewOverride() const;

    void TakeDamage(float amount);
    float GetHealth() const;

    bool IsNoclip() const
    {
        return m_noclip;
    }

    bool IsPlayer() const override
    {
        return true;
    }

    bool IsRenderable() const override;

    void OnSave() override;

private:
    void UpdateCapsuleHeight();
    void UpdateGroundState();
    bool IsOnGroundAt(const glm::vec3& position) const;
    b3RayResult CastPlayerRay(const glm::vec3& start, const glm::vec3& end) const;
    b3Vec3 SweepCharacter(const b3Pos& origin, const b3Vec3& translation, b3CollisionPlane* planes, int& planeCount);
    bool TryStep(const glm::vec3& horizontalDelta, glm::vec3& steppedPosition);
    void MoveCharacter(const glm::vec3& delta, bool allowStep = true);

    Camera* m_camera = nullptr;
    Input* m_input = nullptr;
    Entity* m_viewOverride = nullptr;

    b3Pos m_characterPosition = b3Pos_zero;
    b3Vec3 m_characterVelocity = b3Vec3_zero;
    b3Capsule m_characterCapsule = {{0.0f, -0.475f, 0.0f}, {0.0f, 0.475f, 0.0f}, 0.4f};
    float m_characterGravity = -9.81f;
    bool m_hasCharacter = false;
    bool m_onGround = false;

    glm::vec3 m_pushVelocity{0.0f};
    glm::vec3 m_smoothedFlashlightDir{0.0f};
    float m_moveMultiplier = 1.0f;
    float m_climbSpeed = 3.0f;
    float m_viewHeight = 1.5f;
    float m_stepTimer = 0.0f;
    bool m_noclip = false;
    bool m_onLadder = false;
    bool m_isCrouching = false;

    float m_saveYaw = 0.0f;
    float m_savePitch = 0.0f;
    float m_spawnYaw = 0.0f;
    float m_spawnPitch = 0.0f;
    float m_currentFOV = 75.0f;
    float m_targetFOV = 75.0f;
    float m_fovSpeed = 0.0f;

    float m_health = 100.0f;
    std::shared_ptr<DynamicLight> m_flashlight;
    bool m_flashlightOn = false;

    Sound::AudioSource m_sndStep;
    Sound::AudioSource m_sndJump;
    Sound::AudioSource m_sndFlashlight;
};
