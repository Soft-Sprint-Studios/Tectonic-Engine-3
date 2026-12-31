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
#include "weapons.h"
#include "timing.h"
#include "physics.h"
#include "sound.h"
#include "particles.h"

namespace
{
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

namespace Weapons
{
    static std::vector<WeaponDef> s_weaponLibrary;
    static int s_activeWeaponIdx = 0;
    static float s_nextAttackTime = 0.0f;
    static std::unique_ptr<Sound::AudioSource> s_weaponSnd;

    void Init()
    {
        s_weaponSnd = std::make_unique<Sound::AudioSource>();

        WeaponDef hands;
        hands.name = "Hands";
        hands.type = WeaponType::Melee;
        hands.damage = 5.0f;
        hands.range = 2.0f;
        hands.fireRate = 0.5f;
        hands.fireSound = "sounds/swing.mp3";
        hands.impactParticle = "";
        s_weaponLibrary.push_back(hands);
    }

    const WeaponDef& GetCurrent()
    {
        return s_weaponLibrary[s_activeWeaponIdx];
    }

    void SelectWeapon(int index)
    {
        if (index >= 0 && index < s_weaponLibrary.size())
            s_activeWeaponIdx = index;
    }

    void Fire(const glm::vec3& startPos, const glm::vec3& direction, Entity* owner)
    {
        if (Time::TotalTime() < s_nextAttackTime)
            return;

        const WeaponDef& current = GetCurrent();
        s_nextAttackTime = (float)Time::TotalTime() + current.fireRate;

        s_weaponSnd->SetPosition(startPos);
        s_weaponSnd->Play(current.fireSound);

        glm::vec3 target = startPos + (direction * current.range);
        b3WorldId world = Physics::GetWorld();
        if (!b3World_IsValid(world))
            return;

        b3QueryFilter filter = b3DefaultQueryFilter();
        filter.categoryBits = Physics::COL_PLAYER;
        filter.maskBits = Physics::COL_WORLD;
        b3RayResult rayCallback = b3World_CastRayClosest(world, {startPos.x, startPos.y, startPos.z},
                                                         {target.x - startPos.x, target.y - startPos.y, target.z - startPos.z}, filter);

        if (rayCallback.hit)
        {
            if (Entity* hitEnt = EntityFromShape(rayCallback.shapeId))
                hitEnt->TakeDamage(current.damage, owner);

            if (!current.impactParticle.empty())
                Particles::CreateSystem(current.impactParticle, {rayCallback.point.x, rayCallback.point.y, rayCallback.point.z});
        }
    }
} // namespace Weapons