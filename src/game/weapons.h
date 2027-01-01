/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "entities.h"
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <memory>

enum class WeaponType
{
    Melee,
    Hitscan
};

struct WeaponDef
{
    std::string name;
    WeaponType type;
    float damage;
    float range;
    float fireRate;
    std::string fireSound;
    std::string impactParticle;
};

namespace Weapons
{
    void Init();
    void Fire(const glm::vec3& startPos, const glm::vec3& direction, class Entity* owner);

    void SelectWeapon(int index);
    const WeaponDef& GetCurrent();
} // namespace Weapons