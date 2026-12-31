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
#include "decals.h"
#include "physics.h"
#include <algorithm>

class InfoDecal : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        std::string textureName = GetValue("texture");
        if (textureName.empty())
            return;

        if (textureName.rfind("decals/", 0) == 0)
            textureName = textureName.substr(7);

        std::transform(textureName.begin(), textureName.end(), textureName.begin(), ::tolower);

        glm::vec3 origin = GetOrigin();
        float traceDist = 0.1f;

        glm::vec3 offsets[6] = {glm::vec3(0.0f, 0.0f, traceDist),  glm::vec3(0.0f, traceDist, 0.0f),  glm::vec3(traceDist, 0.0f, 0.0f),
                                glm::vec3(0.0f, 0.0f, -traceDist), glm::vec3(0.0f, -traceDist, 0.0f), glm::vec3(-traceDist, 0.0f, 0.0f)};

        b3WorldId world = Physics::GetWorld();
        if (!b3World_IsValid(world))
            return;
        b3QueryFilter filter = b3DefaultQueryFilter();
        filter.categoryBits = Physics::COL_PLAYER;
        filter.maskBits = Physics::COL_WORLD;
        auto castRay = [&](const glm::vec3& start, const glm::vec3& end)
        { return b3World_CastRayClosest(world, {start.x, start.y, start.z}, {end.x - start.x, end.y - start.y, end.z - start.z}, filter); };

        bool foundSurface = false;
        glm::vec3 hitPoint(0.0f);
        glm::vec3 hitNormal(0.0f);

        for (int i = 0; i < 3; ++i)
        {
            glm::vec3 start = origin + offsets[i];
            glm::vec3 end = origin + offsets[i + 3];

            b3RayResult rayCallback = castRay(start, end);
            if (rayCallback.hit)
            {
                hitPoint = {rayCallback.point.x, rayCallback.point.y, rayCallback.point.z};
                hitNormal = {rayCallback.normal.x, rayCallback.normal.y, rayCallback.normal.z};
                foundSurface = true;
                break;
            }
        }

        if (!foundSurface)
        {
            for (int i = 0; i < 3; ++i)
            {
                glm::vec3 start = origin + offsets[i + 3];
                glm::vec3 end = origin + offsets[i];

                b3RayResult rayCallback = castRay(start, end);
                if (rayCallback.hit)
                {
                    hitPoint = {rayCallback.point.x, rayCallback.point.y, rayCallback.point.z};
                    hitNormal = {rayCallback.normal.x, rayCallback.normal.y, rayCallback.normal.z};
                    foundSurface = true;
                    break;
                }
            }
        }

        if (foundSurface)
        {
            DecalDef dDef;
            dDef.position = hitPoint;
            dDef.normal = hitNormal;
            dDef.size = std::max(0.001f, GetFloat("scale", 1.0f));
            dDef.textureName = textureName;
            dDef.lifetime = -1.0f;
            Decals::CreateDecal(dDef);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }
};

LINK_ENTITY_TO_CLASS("info_decal", InfoDecal)