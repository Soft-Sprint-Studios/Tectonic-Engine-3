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
#include "entity_data.h"
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <glm/glm.hpp>

namespace BMAP
{
    constexpr uint32_t MAGIC = 0x50414D42u; // 'BMAP'
    constexpr uint32_t VERSION = 1;

    constexpr size_t CHECKSUM_SIZE = sizeof(uint64_t);

    inline uint64_t ChecksumFNV1a(const uint8_t* data, size_t size, uint64_t hash = 14695981039346656037ULL)
    {
        for (size_t i = 0; i < size; ++i)
        {
            hash ^= data[i];
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    enum LumpType : uint32_t
    {
        LUMP_STRINGS = 0,
        LUMP_VERTICES = 1,
        LUMP_INDICES = 2,
        LUMP_DRAW_CALLS = 3,
        LUMP_BRUSH_MODELS = 4,
        LUMP_ENTITIES = 5,
        LUMP_STATIC_MODELS = 6,
        LUMP_LIGHTMAP_COLOR = 7,
        LUMP_LIGHTMAP_DIR = 8,
        LUMP_DISPLACEMENTS = 9,
        LUMP_COUNT
    };

    enum DrawCallFlags : uint32_t
    {
        DC_NONE = 0,
        DC_VISIBLE = 1u << 0,
        DC_SOLID = 1u << 1,
        DC_WATER = 1u << 2,
        DC_DISPLACEMENT = 1u << 3,
        DC_CAST_SHADOW = 1u << 4,
    };

#pragma pack(push, 1)
    struct LumpEntry
    {
        uint32_t offset = 0;
        uint32_t compressedSize = 0;
        uint32_t uncompressedSize = 0;
    };

    struct Header
    {
        uint32_t magic = MAGIC;
        uint32_t version = VERSION;
        LumpEntry lumps[LUMP_COUNT];
    };

    struct Vertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f, 1.0f, 0.0f};
        glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};
        glm::vec2 uv{0.0f};
        glm::vec2 lmUV{0.0f};
        float blendAlpha = 0.0f;
    };

    struct DrawCallDisk
    {
        uint32_t materialOffset = 0;
        uint32_t materialLength = 0;
        uint32_t firstIndex = 0;
        uint32_t indexCount = 0;
        uint32_t flags = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    struct BrushModelDisk
    {
        uint32_t firstDrawCall = 0;
        uint32_t drawCallCount = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    struct StaticModelDisk
    {
        uint32_t modelPathOffset = 0;
        uint32_t modelPathLength = 0;
        glm::mat4 transform{1.0f};
        glm::vec4 lmUVOffsetScale{0.0f, 0.0f, 1.0f, 1.0f};
        uint32_t hasLightmap = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    struct DispInfoDisk
    {
        uint32_t material2Offset = 0;
        uint32_t material2Length = 0;
        uint32_t drawCallIndex = 0;
        int32_t power = 2;
        uint32_t firstDispVert = 0;
        glm::vec3 corners[4]{};
    };

    struct DispVertDisk
    {
        glm::vec3 direction{0.0f, 1.0f, 0.0f};
        float distance = 0.0f;
        float alpha = 0.0f;
    };

    struct LightmapHeader
    {
        uint32_t width = 0;
        uint32_t height = 0;
    };
#pragma pack(pop)

    struct DrawCall
    {
        std::string material;
        uint32_t firstIndex = 0;
        uint32_t indexCount = 0;
        uint32_t flags = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    struct BrushModel
    {
        uint32_t firstDrawCall = 0;
        uint32_t drawCallCount = 0;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    struct StaticModel
    {
        std::string modelPath;
        glm::mat4 transform{1.0f};
        glm::vec4 lmUVOffsetScale{0.0f, 0.0f, 1.0f, 1.0f};
        bool hasLightmap = false;
        glm::vec3 mins{0.0f};
        glm::vec3 maxs{0.0f};
    };

    struct DispInfo
    {
        std::string material2;
        uint32_t drawCallIndex = 0;
        int32_t power = 2;
        uint32_t firstDispVert = 0;
        glm::vec3 corners[4]{};
    };

    struct DispVert
    {
        glm::vec3 direction{0.0f, 1.0f, 0.0f};
        float distance = 0.0f;
        float alpha = 0.0f;
    };

    struct MapData
    {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        std::vector<DrawCall> drawCalls;
        std::vector<BrushModel> brushModels;
        std::vector<EntityData> entities;
        std::vector<StaticModel> staticModels;
        std::vector<DispInfo> dispInfos;
        std::vector<DispVert> dispVerts;

        uint32_t lightmapWidth = 0;
        uint32_t lightmapHeight = 0;
        std::vector<uint16_t> lightmapColorRGBA16F;
        std::vector<uint8_t> lightmapDirRGBA8;

        std::string skyName;
        bool loaded = false;
    };

    inline void TessellateDisplacement(const DispInfo& disp, const std::vector<DispVert>& allVerts, const Vertex baseCorners[4],
                                       std::vector<Vertex>& outVerts, std::vector<uint32_t>& outIndices)
    {
        int size = (1 << disp.power) + 1;
        size_t total = static_cast<size_t>(size) * static_cast<size_t>(size);
        if (disp.firstDispVert + total > allVerts.size())
            return;

        outVerts.resize(total);
        float invMax = 1.0f / static_cast<float>(size - 1);

        for (int y = 0; y < size; ++y)
        {
            float v = static_cast<float>(y) * invMax;
            for (int x = 0; x < size; ++x)
            {
                float u = static_cast<float>(x) * invMax;
                size_t gi = static_cast<size_t>(y) * size + x;
                const DispVert& dv = allVerts[disp.firstDispVert + gi];

                glm::vec3 pTop = glm::mix(disp.corners[0], disp.corners[1], u);
                glm::vec3 pBot = glm::mix(disp.corners[3], disp.corners[2], u);
                glm::vec3 p = glm::mix(pTop, pBot, v) + dv.direction * dv.distance;

                glm::vec2 uv =
                    glm::mix(glm::mix(baseCorners[0].uv, baseCorners[1].uv, u), glm::mix(baseCorners[3].uv, baseCorners[2].uv, u), v);
                glm::vec2 lmUV = glm::mix(glm::mix(baseCorners[0].lmUV, baseCorners[1].lmUV, u),
                                          glm::mix(baseCorners[3].lmUV, baseCorners[2].lmUV, u), v);

                Vertex vert;
                vert.position = p;
                vert.normal = baseCorners[0].normal;
                vert.tangent = baseCorners[0].tangent;
                vert.uv = uv;
                vert.lmUV = lmUV;
                vert.blendAlpha = std::clamp(dv.alpha, 0.0f, 1.0f);
                outVerts[gi] = vert;
            }
        }

        glm::vec3 refN = baseCorners[0].normal;
        for (int y = 0; y < size; ++y)
        {
            int y0 = std::max(0, y - 1);
            int y1 = std::min(size - 1, y + 1);
            for (int x = 0; x < size; ++x)
            {
                int x0 = std::max(0, x - 1);
                int x1 = std::min(size - 1, x + 1);
                glm::vec3 dx =
                    outVerts[static_cast<size_t>(y) * size + x1].position - outVerts[static_cast<size_t>(y) * size + x0].position;
                glm::vec3 dy =
                    outVerts[static_cast<size_t>(y1) * size + x].position - outVerts[static_cast<size_t>(y0) * size + x].position;
                glm::vec3 n = glm::cross(dx, dy);
                if (glm::length(n) > 1e-6f)
                {
                    n = glm::normalize(n);
                    if (glm::dot(n, refN) < 0.0f)
                        n = -n;
                    outVerts[static_cast<size_t>(y) * size + x].normal = n;
                }
            }
        }

        outIndices.clear();
        outIndices.reserve(static_cast<size_t>(size - 1) * (size - 1) * 6);
        for (int y = 0; y < size - 1; ++y)
        {
            for (int x = 0; x < size - 1; ++x)
            {
                uint32_t i0 = static_cast<uint32_t>(y * size + x);
                uint32_t i1 = static_cast<uint32_t>(y * size + (x + 1));
                uint32_t i2 = static_cast<uint32_t>((y + 1) * size + (x + 1));
                uint32_t i3 = static_cast<uint32_t>((y + 1) * size + x);

                glm::vec3 e1 = outVerts[i1].position - outVerts[i0].position;
                glm::vec3 e2 = outVerts[i2].position - outVerts[i0].position;
                if (glm::dot(glm::cross(e1, e2), refN) >= 0.0f)
                {
                    outIndices.push_back(i0);
                    outIndices.push_back(i1);
                    outIndices.push_back(i2);
                    outIndices.push_back(i0);
                    outIndices.push_back(i2);
                    outIndices.push_back(i3);
                }
                else
                {
                    outIndices.push_back(i0);
                    outIndices.push_back(i2);
                    outIndices.push_back(i1);
                    outIndices.push_back(i0);
                    outIndices.push_back(i3);
                    outIndices.push_back(i2);
                }
            }
        }
    }

    MapData Load(const std::string& path);
} // namespace BMAP
