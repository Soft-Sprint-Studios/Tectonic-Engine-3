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
#include "map_format.h"
#include <vector>
#include <glm/glm.hpp>

namespace Editor
{
    struct RenderFace
    {
        std::vector<glm::vec3> vertices;
        std::vector<glm::vec2> uvs;
        std::vector<float> alphas;
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
        std::string material;
        std::string material2;
        size_t sourceFaceIndex = 0;
        float lightmapScale = 16.0f;
        bool isDisplacement = false;
    };

    struct RenderSolid
    {
        uint32_t id = 0;
        uint32_t entityId = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
        std::vector<RenderFace> faces;
    };

    struct ArchParams
    {
        float wallWidth = 0.4f;
        int sides = 8;
        float arcDegrees = 180.0f;
        float startAngle = 0.0f;
        float addHeight = 0.0f;
    };

    struct TorusParams
    {
        int ringSides = 12;
        int tubeSides = 6;
        float tubeRadius = 0.35f;
    };

    float SnapValue(float v, float gridStep);
    glm::vec3 SnapVec3(const glm::vec3& v, float gridStep);
    glm::vec2 ComputeFaceUV(const glm::vec3& pos, const MapFormat::MapFace& face);

    RenderSolid BuildRenderSolid(const MapFormat::MapSolid& solid, uint32_t entityId = 0);
    MapFormat::MapSolid MakeExtrudedPolygonSolid(uint32_t id, const std::vector<glm::vec3>& basePoly, const glm::vec3& extrudeNormal,
                                                 float height, const std::string& material);
    MapFormat::MapSolid MakeBoxSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, const std::string& material);
    MapFormat::MapSolid MakeCylinderSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, int sides,
                                          const std::string& material);
    std::vector<MapFormat::MapSolid> MakeHollowSolids(uint32_t& nextId, const MapFormat::MapSolid& solid, float wallThickness);
    MapFormat::MapSolid MakeWedgeSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, const std::string& material);
    MapFormat::MapSolid MakeSpikeSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, int sides, const std::string& material);
    MapFormat::MapSolid MakeSphereSolid(uint32_t id, const glm::vec3& mins, const glm::vec3& maxs, int sides, const std::string& material);
    std::vector<MapFormat::MapSolid> MakeArchSolids(uint32_t firstId, const glm::vec3& mins, const glm::vec3& maxs,
                                                    const ArchParams& params, const std::string& material);
    std::vector<MapFormat::MapSolid> MakeTorusSolids(uint32_t firstId, const glm::vec3& mins, const glm::vec3& maxs,
                                                     const TorusParams& params, const std::string& material);

    void TranslateSolid(MapFormat::MapSolid& solid, const glm::vec3& delta);
    void ResizeSolid(MapFormat::MapSolid& solid, const glm::vec3& oldMin, const glm::vec3& oldMax, const glm::vec3& newMin,
                     const glm::vec3& newMax);
    void RotateSolid(MapFormat::MapSolid& solid, const glm::vec3& center, int axis, float angleRad);
    void ScaleSolidFromCenter(MapFormat::MapSolid& solid, const glm::vec3& center, const glm::vec3& scale);
    void RecomputeSolidPlanes(MapFormat::MapSolid& solid);
    void ClipSolidByPlane(const MapFormat::MapSolid& solid, const glm::vec3& planeNormal, float planeDist, const std::string& capMaterial,
                          uint32_t frontId, uint32_t backId, MapFormat::MapSolid* outFront, MapFormat::MapSolid* outBack);

    bool CarveSolids(uint32_t& nextId, const MapFormat::MapSolid& target, const MapFormat::MapSolid& cutter,
                     std::vector<MapFormat::MapSolid>& outPieces);

    bool RayTriangle(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, float& outT);
    bool RayBox(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& bMin, const glm::vec3& bMax, float& outT);
} // namespace Editor
