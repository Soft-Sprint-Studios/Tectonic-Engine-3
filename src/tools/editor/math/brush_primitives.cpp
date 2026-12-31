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
#include "brush_math.h"
#include "brush_math_internal.h"
#include <algorithm>
#include <cmath>

namespace Editor
{
    using namespace BrushMathDetail;

    namespace
    {
        MapFormat::MapSolid MakeQuadPrism(uint32_t id, const glm::vec3 b[4], const glm::vec3 t[4], const std::string& mat)
        {
            MapFormat::MapSolid s;
            s.id = id;
            s.faces.push_back(MakeFace({t[0], t[1], t[2], t[3]}, mat));
            s.faces.push_back(MakeFace({b[3], b[2], b[1], b[0]}, mat));
            for (int i = 0; i < 4; ++i)
            {
                int j = (i + 1) % 4;
                s.faces.push_back(MakeFace({b[i], b[j], t[j], t[i]}, mat));
            }
            return s;
        }
    } // namespace

    MapFormat::MapSolid MakeExtrudedPolygonSolid(uint32_t id, const std::vector<glm::vec3>& basePoly, const glm::vec3& extrudeNormal,
                                                 float height, const std::string& material)
    {
        MapFormat::MapSolid s;
        s.id = id;
        if (basePoly.size() < 3 || std::abs(height) < 0.01f)
            return s;

        glm::vec3 n = glm::normalize(extrudeNormal);
        glm::vec3 offset = n * height;
        std::vector<glm::vec3> poly = basePoly;
        if (height < 0.0f)
        {
            for (auto& p : poly)
                p += offset;
            offset = -offset;
        }

        glm::vec3 ref = (std::abs(n.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
        glm::vec3 u = glm::normalize(glm::cross(ref, n));
        glm::vec3 v = glm::cross(n, u);
        float area2 = 0.0f;
        for (size_t i = 0; i < poly.size(); ++i)
        {
            const glm::vec3& a = poly[i];
            const glm::vec3& b = poly[(i + 1) % poly.size()];
            float ax = glm::dot(a - poly[0], u), ay = glm::dot(a - poly[0], v);
            float bx = glm::dot(b - poly[0], u), by = glm::dot(b - poly[0], v);
            area2 += (ax * by - bx * ay);
        }
        if (area2 < 0.0f)
            std::reverse(poly.begin(), poly.end());

        std::vector<glm::vec3> top(poly.size());
        for (size_t i = 0; i < poly.size(); ++i)
            top[i] = poly[i] + offset;
        std::vector<glm::vec3> botRev(poly.rbegin(), poly.rend());

        s.faces.push_back(MakeFace(top, material));
        s.faces.push_back(MakeFace(botRev, material));
        for (size_t i = 0; i < poly.size(); ++i)
        {
            size_t j = (i + 1) % poly.size();
            s.faces.push_back(MakeFace({poly[i], poly[j], top[j], top[i]}, material));
        }
        return s;
    }

    MapFormat::MapSolid MakeBoxSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, const std::string& material)
    {
        glm::vec3 b[4] = {{mins.x, mins.y, maxs.z}, {maxs.x, mins.y, maxs.z}, {maxs.x, mins.y, mins.z}, {mins.x, mins.y, mins.z}};
        glm::vec3 t[4] = {{mins.x, maxs.y, maxs.z}, {maxs.x, maxs.y, maxs.z}, {maxs.x, maxs.y, mins.z}, {mins.x, maxs.y, mins.z}};
        return MakeQuadPrism(id, b, t, material);
    }

    MapFormat::MapSolid MakeCylinderSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, int sides, const std::string& material)
    {
        sides = std::clamp(sides, 3, 64);
        glm::vec3 c = (mins + maxs) * 0.5f;
        glm::vec3 r = (maxs - mins) * 0.5f;

        std::vector<glm::vec3> bot(sides), top(sides);
        for (int i = 0; i < sides; ++i)
        {
            float a = -2.0f * 3.14159265f * static_cast<float>(i) / static_cast<float>(sides);
            float x = c.x + std::cos(a) * r.x;
            float z = c.z + std::sin(a) * r.z;
            bot[i] = glm::vec3(x, mins.y, z);
            top[i] = glm::vec3(x, maxs.y, z);
        }

        MapFormat::MapSolid s;
        s.id = id;
        std::vector<glm::vec3> botRev(bot.rbegin(), bot.rend());
        s.faces.push_back(MakeFace(top, material));
        s.faces.push_back(MakeFace(botRev, material));
        for (int i = 0; i < sides; ++i)
        {
            int j = (i + 1) % sides;
            s.faces.push_back(MakeFace({bot[i], bot[j], top[j], top[i]}, material));
        }
        return s;
    }

    MapFormat::MapSolid MakeWedgeSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, const std::string& material)
    {
        MapFormat::MapSolid s;
        s.id = id;
        glm::vec3 b00{mins.x, mins.y, mins.z}, b10{maxs.x, mins.y, mins.z};
        glm::vec3 b11{maxs.x, mins.y, maxs.z}, b01{mins.x, mins.y, maxs.z};
        glm::vec3 t00{mins.x, maxs.y, mins.z}, t10{maxs.x, maxs.y, mins.z};

        s.faces.push_back(MakeFace({b00, b10, b11, b01}, material));
        s.faces.push_back(MakeFace({b10, b00, t00, t10}, material));
        s.faces.push_back(MakeFace({b00, b01, t00}, material));
        s.faces.push_back(MakeFace({b11, b10, t10}, material));
        s.faces.push_back(MakeFace({b01, b11, t10, t00}, material));
        return s;
    }

    MapFormat::MapSolid MakeSpikeSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, int sides, const std::string& material)
    {
        sides = std::clamp(sides, 3, 64);
        glm::vec3 c = (mins + maxs) * 0.5f;
        glm::vec3 r = (maxs - mins) * 0.5f;
        glm::vec3 apex(c.x, maxs.y, c.z);

        std::vector<glm::vec3> bot(sides);
        for (int i = 0; i < sides; ++i)
        {
            float a = -2.0f * 3.14159265f * static_cast<float>(i) / static_cast<float>(sides);
            bot[i] = glm::vec3(c.x + std::cos(a) * r.x, mins.y, c.z + std::sin(a) * r.z);
        }

        MapFormat::MapSolid s;
        s.id = id;
        std::vector<glm::vec3> botRev(bot.rbegin(), bot.rend());
        s.faces.push_back(MakeFace(botRev, material));
        for (int i = 0; i < sides; ++i)
        {
            int j = (i + 1) % sides;
            s.faces.push_back(MakeFace({bot[i], bot[j], apex}, material));
        }
        return s;
    }

    MapFormat::MapSolid MakeSphereSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, int sides, const std::string& material)
    {
        int lonSteps = std::clamp(sides, 6, 16);
        int latSteps = std::max(4, lonSteps / 2);
        glm::vec3 c = (mins + maxs) * 0.5f;
        glm::vec3 r = glm::max((maxs - mins) * 0.5f, glm::vec3(0.05f));

        MapFormat::MapSolid s;
        s.id = id;
        auto addPlane = [&](const glm::vec3& unitDir)
        {
            glm::vec3 p = c + unitDir * r;
            glm::vec3 n = glm::normalize(unitDir / r);
            MapFormat::MapFace f;
            f.normal = n;
            f.distance = glm::dot(n, p);
            f.material = material;
            DefaultUVAxes(n, f.uAxis, f.vAxis);
            f.scale = glm::vec2(2.0f, 2.0f);
            f.lightmapScale = 16.0f;
            s.faces.push_back(std::move(f));
        };

        addPlane({0, 1, 0});
        addPlane({0, -1, 0});
        for (int lat = 1; lat < latSteps; ++lat)
        {
            float phi = 3.14159265f * static_cast<float>(lat) / static_cast<float>(latSteps);
            float y = std::cos(phi);
            float ringR = std::sin(phi);
            for (int lon = 0; lon < lonSteps; ++lon)
            {
                float theta = 2.0f * 3.14159265f * static_cast<float>(lon) / static_cast<float>(lonSteps);
                addPlane(glm::vec3(ringR * std::cos(theta), y, ringR * std::sin(theta)));
            }
        }

        for (size_t i = 0; i < s.faces.size(); ++i)
            s.faces[i].vertices = BuildWindingFromPlanes(s, i);
        s.faces.erase(std::remove_if(s.faces.begin(), s.faces.end(), [](const MapFormat::MapFace& f) { return f.vertices.size() < 3; }),
                      s.faces.end());
        return s;
    }

    std::vector<MapFormat::MapSolid> MakeArchSolids(uint32_t firstId, const glm::vec3& mins, const glm::vec3& maxs,
                                                    const ArchParams& params, const std::string& material)
    {
        std::vector<MapFormat::MapSolid> out;
        int sides = std::clamp(params.sides, 3, 64);
        glm::vec3 c = (mins + maxs) * 0.5f;
        float rx = std::max(0.1f, (maxs.x - mins.x) * 0.5f);
        float rz = std::max(0.1f, (maxs.z - mins.z) * 0.5f);
        float irx = std::max(0.05f, rx - params.wallWidth);
        float irz = std::max(0.05f, rz - params.wallWidth);

        float arcRad = glm::radians(params.arcDegrees);
        float startRad = glm::radians(params.startAngle);
        float hStep = params.addHeight / static_cast<float>(sides);

        for (int i = 0; i < sides; ++i)
        {
            float a0 = startRad + arcRad * static_cast<float>(i) / static_cast<float>(sides);
            float a1 = startRad + arcRad * static_cast<float>(i + 1) / static_cast<float>(sides);
            if (params.arcDegrees < 0.0f)
                std::swap(a0, a1);

            float y0 = mins.y + hStep * static_cast<float>(i);
            float y1 = maxs.y + hStep * static_cast<float>(i);

            glm::vec3 b[4] = {
                {c.x + std::cos(a0) * irx, y0, c.z - std::sin(a0) * irz},
                {c.x + std::cos(a0) * rx, y0, c.z - std::sin(a0) * rz},
                {c.x + std::cos(a1) * rx, y0, c.z - std::sin(a1) * rz},
                {c.x + std::cos(a1) * irx, y0, c.z - std::sin(a1) * irz},
            };
            glm::vec3 t[4] = {
                {b[0].x, y1, b[0].z},
                {b[1].x, y1, b[1].z},
                {b[2].x, y1, b[2].z},
                {b[3].x, y1, b[3].z},
            };
            out.push_back(MakeQuadPrism(firstId++, b, t, material));
        }
        return out;
    }

    std::vector<MapFormat::MapSolid> MakeTorusSolids(uint32_t firstId, const glm::vec3& mins, const glm::vec3& maxs,
                                                     const TorusParams& params, const std::string& material)
    {
        std::vector<MapFormat::MapSolid> out;
        int ringSides = std::clamp(params.ringSides, 4, 32);
        int tubeSides = std::clamp(params.tubeSides, 3, 16);
        glm::vec3 c = (mins + maxs) * 0.5f;
        float majorR = std::max(params.tubeRadius + 0.1f, std::min(maxs.x - mins.x, maxs.z - mins.z) * 0.5f - params.tubeRadius);
        float minorR = std::max(0.05f, params.tubeRadius);

        std::vector<std::vector<glm::vec3>> rings(ringSides, std::vector<glm::vec3>(tubeSides));
        for (int i = 0; i < ringSides; ++i)
        {
            float theta = -2.0f * 3.14159265f * static_cast<float>(i) / static_cast<float>(ringSides);
            glm::vec3 rad(std::cos(theta), 0.0f, std::sin(theta));
            for (int j = 0; j < tubeSides; ++j)
            {
                float phi = 2.0f * 3.14159265f * static_cast<float>(j) / static_cast<float>(tubeSides);
                float rDist = majorR + std::cos(phi) * minorR;
                float yPos = c.y + std::sin(phi) * minorR;
                rings[i][j] = glm::vec3(c.x + rad.x * rDist, yPos, c.z + rad.z * rDist);
            }
        }

        for (int i = 0; i < ringSides; ++i)
        {
            int ni = (i + 1) % ringSides;
            MapFormat::MapSolid s;
            s.id = firstId++;

            std::vector<glm::vec3> capA(rings[i].begin(), rings[i].end());
            std::vector<glm::vec3> capB(rings[ni].rbegin(), rings[ni].rend());
            s.faces.push_back(MakeFace(capA, material));
            s.faces.push_back(MakeFace(capB, material));

            for (int j = 0; j < tubeSides; ++j)
            {
                int nj = (j + 1) % tubeSides;
                s.faces.push_back(MakeFace({rings[i][nj], rings[i][j], rings[ni][j], rings[ni][nj]}, material));
            }
            out.push_back(std::move(s));
        }
        return out;
    }
    std::vector<MapFormat::MapSolid> MakeHollowSolids(uint32_t& nextId, const MapFormat::MapSolid& solid, float wallThickness)
    {
        std::vector<MapFormat::MapSolid> result;
        const size_t count = solid.faces.size();
        if (count < 4 || std::abs(wallThickness) < 0.01f)
            return result;
        for (const auto& f : solid.faces)
            if (f.hasDisplacement || glm::length(f.normal) < 1e-6f)
                return result;

        RenderSolid boxRender = BuildRenderSolid(solid, 0);
        const glm::vec3 boxSize = boxRender.maxs - boxRender.mins;
        bool isBox = solid.faces.size() == 6 && boxRender.faces.size() == 6 && boxSize.x > 0.01f && boxSize.y > 0.01f && boxSize.z > 0.01f;
        if (isBox)
        {
            glm::vec3 corners[8];
            for (int i = 0; i < 8; ++i)
            {
                corners[i] = glm::vec3((i & 1) ? boxRender.maxs.x : boxRender.mins.x, (i & 2) ? boxRender.maxs.y : boxRender.mins.y,
                                       (i & 4) ? boxRender.maxs.z : boxRender.mins.z);
            }
            std::vector<glm::vec3> uniqueVerts;
            for (const auto& f : boxRender.faces)
            {
                for (const auto& v : f.vertices)
                {
                    bool found = false;
                    for (const auto& q : uniqueVerts)
                    {
                        if (glm::length(v - q) < 1e-4f)
                        {
                            found = true;
                            break;
                        }
                    }
                    if (!found)
                        uniqueVerts.push_back(v);
                }
            }
            if (uniqueVerts.size() == 8)
            {
                bool used[8] = {};
                for (const auto& v : uniqueVerts)
                {
                    bool matched = false;
                    for (int i = 0; i < 8; ++i)
                    {
                        if (glm::length(v - corners[i]) < 1e-4f)
                        {
                            used[i] = true;
                            matched = true;
                            break;
                        }
                    }
                    if (!matched)
                    {
                        isBox = false;
                        break;
                    }
                }
                for (bool b : used)
                    if (!b)
                        isBox = false;
            }
            else
            {
                isBox = false;
            }
        }

        if (isBox)
        {
            const float outerPad = std::max(0.0f, -wallThickness);
            const float innerPad = std::max(0.0f, wallThickness);
            const glm::vec3 outerMin = boxRender.mins - glm::vec3(outerPad);
            const glm::vec3 outerMax = boxRender.maxs + glm::vec3(outerPad);
            const glm::vec3 innerMin = boxRender.mins + glm::vec3(innerPad);
            const glm::vec3 innerMax = boxRender.maxs - glm::vec3(innerPad);
            if (innerMin.x >= innerMax.x - 0.001f || innerMin.y >= innerMax.y - 0.001f || innerMin.z >= innerMax.z - 0.001f)
                return result;

            auto sourceFor = [&](const glm::vec3& normal) -> const MapFormat::MapFace*
            {
                for (const auto& f : solid.faces)
                    if (glm::dot(glm::normalize(f.normal), normal) > 0.999f)
                        return &f;
                return &solid.faces[0];
            };
            auto addWall = [&](const glm::vec3& mn, const glm::vec3& mx, const glm::vec3& normal)
            {
                const auto* src = sourceFor(normal);
                auto wall = MakeBoxSolid(nextId++, mn, mx, src->material);
                wall.visgroupId = solid.visgroupId;
                wall.groupId = solid.groupId;
                for (auto& f : wall.faces)
                {
                    f.uAxis = src->uAxis;
                    f.vAxis = src->vAxis;
                    f.scale = src->scale;
                    f.shift = src->shift;
                    f.rotation = src->rotation;
                    f.lightmapScale = src->lightmapScale;
                    f.flags = src->flags;
                }
                result.push_back(std::move(wall));
            };

            addWall(outerMin, glm::vec3(outerMax.x, innerMin.y, outerMax.z), glm::vec3(0.0f, -1.0f, 0.0f));
            addWall(glm::vec3(outerMin.x, innerMax.y, outerMin.z), outerMax, glm::vec3(0.0f, 1.0f, 0.0f));
            addWall(glm::vec3(outerMin.x, innerMin.y, outerMin.z), glm::vec3(innerMin.x, innerMax.y, outerMax.z),
                    glm::vec3(-1.0f, 0.0f, 0.0f));
            addWall(glm::vec3(innerMax.x, innerMin.y, outerMin.z), glm::vec3(outerMax.x, innerMax.y, outerMax.z),
                    glm::vec3(1.0f, 0.0f, 0.0f));
            addWall(glm::vec3(innerMin.x, innerMin.y, outerMin.z), glm::vec3(innerMax.x, innerMax.y, innerMin.z),
                    glm::vec3(0.0f, 0.0f, -1.0f));
            addWall(glm::vec3(innerMin.x, innerMin.y, innerMax.z), glm::vec3(innerMax.x, innerMax.y, outerMax.z),
                    glm::vec3(0.0f, 0.0f, 1.0f));
            return result;
        }

        std::vector<glm::vec3> normals(count);
        std::vector<float> outerDist(count), innerDist(count);
        const float outward = std::max(0.0f, -wallThickness);
        const float inward = std::max(0.0f, wallThickness);
        for (size_t i = 0; i < count; ++i)
        {
            normals[i] = glm::normalize(solid.faces[i].normal);
            const float d = solid.faces[i].vertices.empty() ? solid.faces[i].distance : glm::dot(normals[i], solid.faces[i].vertices[0]);
            outerDist[i] = d + outward;
            innerDist[i] = d - inward;
        }

        auto planeFace = [](const glm::vec3& normal, float distance)
        {
            MapFormat::MapFace f;
            f.normal = normal;
            f.distance = distance;
            return f;
        };

        MapFormat::MapSolid inner;
        for (size_t i = 0; i < count; ++i)
            inner.faces.push_back(planeFace(normals[i], innerDist[i]));
        bool innerValid = false;
        for (size_t i = 0; i < count; ++i)
        {
            if (BuildWindingFromPlanes(inner, i).size() >= 3)
            {
                innerValid = true;
                break;
            }
        }
        if (!innerValid)
            return result;

        for (size_t i = 0; i < count; ++i)
        {
            MapFormat::MapSolid planes;
            std::vector<size_t> materialSource;
            for (size_t j = 0; j < count; ++j)
            {
                planes.faces.push_back(planeFace(normals[j], outerDist[j]));
                materialSource.push_back(j);
            }
            for (size_t j = 0; j < count; ++j)
            {
                if (j == i)
                    continue;
                const glm::vec3 delta = normals[j] - normals[i];
                const float len = glm::length(delta);
                if (len < 1e-5f)
                    continue;
                planes.faces.push_back(planeFace(delta / len, (outerDist[j] - outerDist[i]) / len));
                materialSource.push_back(i);
            }
            planes.faces.push_back(planeFace(-normals[i], -innerDist[i]));
            materialSource.push_back(i);

            MapFormat::MapSolid wall;
            wall.visgroupId = solid.visgroupId;
            wall.groupId = solid.groupId;
            for (size_t k = 0; k < planes.faces.size(); ++k)
            {
                std::vector<glm::vec3> poly = BuildWindingFromPlanes(planes, k);
                if (poly.size() < 3)
                    continue;
                glm::vec3 areaNormal(0.0f);
                for (size_t v = 0; v < poly.size(); ++v)
                    areaNormal += glm::cross(poly[v], poly[(v + 1) % poly.size()]);
                if (glm::length(areaNormal) < 1e-8f)
                    continue;
                const auto& src = solid.faces[materialSource[k]];
                MapFormat::MapFace face = MakeFace(std::move(poly), src.material);
                face.uAxis = src.uAxis;
                face.vAxis = src.vAxis;
                face.scale = src.scale;
                face.shift = src.shift;
                face.rotation = src.rotation;
                face.lightmapScale = src.lightmapScale;
                face.flags = src.flags;
                wall.faces.push_back(std::move(face));
            }
            if (wall.faces.size() >= 4)
            {
                wall.id = nextId++;
                result.push_back(std::move(wall));
            }
        }
        return result;
    }

} // namespace Editor
