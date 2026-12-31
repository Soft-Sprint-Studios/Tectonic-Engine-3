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
#include "lightmap_atlas.h"
#include <xatlas.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace Compiler
{
    bool GenerateLightmapAtlas(BuildResult& build, const AtlasOptions& opts)
    {
        auto& map = build.map;
        if (map.drawCalls.empty() && build.staticModelGeoms.empty())
        {
            map.lightmapWidth = 1;
            map.lightmapHeight = 1;
            return true;
        }

        constexpr float REF_SCALE = 16.0f;
        xatlas::Atlas* atlas = xatlas::Create();

        std::vector<uint32_t> dcToMeshIndex(map.drawCalls.size(), UINT32_MAX);
        std::vector<std::vector<glm::vec3>> tempScaledPositions;
        tempScaledPositions.reserve(map.drawCalls.size());
        uint32_t nextMeshIndex = 0;

        std::vector<int> dcBrushModel(map.drawCalls.size(), -1);
        for (size_t bmi = 0; bmi < map.brushModels.size(); ++bmi)
        {
            const auto& bm = map.brushModels[bmi];
            for (uint32_t i = 0; i < bm.drawCallCount; ++i)
                dcBrushModel[bm.firstDrawCall + i] = static_cast<int>(bmi);
        }

        for (size_t di = 0; di < map.drawCalls.size(); ++di)
        {
            const auto& dc = map.drawCalls[di];
            if (!(dc.flags & BMAP::DC_VISIBLE) || dc.indexCount == 0)
                continue;

            glm::mat4 xform(1.0f);
            int bmi = dcBrushModel[di];
            if (bmi >= 0)
                xform = BrushModelWorldTransform(map, static_cast<uint32_t>(bmi));

            float lmScale = (di < build.drawCallLightmapScale.size()) ? build.drawCallLightmapScale[di] : REF_SCALE;
            float factor = std::max(0.0625f, lmScale / REF_SCALE);

            std::vector<glm::vec3> scaledPos;
            std::vector<glm::vec3> normals;
            std::vector<glm::vec2> uvs;
            std::vector<uint32_t> localIdx;
            scaledPos.reserve(dc.indexCount);
            normals.reserve(dc.indexCount);
            uvs.reserve(dc.indexCount);
            localIdx.reserve(dc.indexCount);

            for (uint32_t k = 0; k < dc.indexCount; ++k)
            {
                const auto& v = map.vertices[map.indices[dc.firstIndex + k]];
                glm::vec3 wp = glm::vec3(xform * glm::vec4(v.position, 1.0f));
                scaledPos.push_back(wp * factor);
                normals.push_back(glm::normalize(glm::mat3(xform) * v.normal));
                uvs.push_back(v.uv);
                localIdx.push_back(k);
            }

            xatlas::MeshDecl decl{};
            decl.vertexCount = static_cast<uint32_t>(scaledPos.size());
            decl.vertexPositionData = scaledPos.data();
            decl.vertexPositionStride = sizeof(glm::vec3);
            decl.vertexNormalData = normals.data();
            decl.vertexNormalStride = sizeof(glm::vec3);
            decl.vertexUvData = uvs.data();
            decl.vertexUvStride = sizeof(glm::vec2);
            decl.indexCount = static_cast<uint32_t>(localIdx.size());
            decl.indexData = localIdx.data();
            decl.indexFormat = xatlas::IndexFormat::UInt32;

            xatlas::AddMeshError err = xatlas::AddMesh(atlas, decl);
            if (err != xatlas::AddMeshError::Success)
            {
                std::cerr << "xatlas AddMesh warning on draw call " << di << ": " << xatlas::StringForEnum(err) << "\n";
                continue;
            }
            tempScaledPositions.push_back(std::move(scaledPos));
            dcToMeshIndex[di] = nextMeshIndex++;
        }

        uint32_t worldW = 0;
        uint32_t worldH = 0;
        if (nextMeshIndex > 0)
        {
            xatlas::ChartOptions chartOpts{};
            xatlas::PackOptions packOpts{};
            packOpts.padding = opts.padding;
            packOpts.texelsPerUnit = opts.texelsPerUnit;
            packOpts.resolution = 0;
            packOpts.bilinear = true;

            xatlas::Generate(atlas, chartOpts, packOpts);
            if (atlas->width > opts.maxResolution || atlas->height > opts.maxResolution)
            {
                packOpts.texelsPerUnit = 0.0f;
                packOpts.resolution = opts.maxResolution;
                xatlas::PackCharts(atlas, packOpts);
            }
            worldW = atlas->width;
            worldH = atlas->height;
        }

        struct StaticModelRect
        {
            size_t geomIdx = 0;
            glm::vec2 uvMin{0.0f};
            glm::vec2 uvMax{1.0f};
            uint32_t rx = 0;
            uint32_t ry = 0;
            uint32_t innerW = 0;
            uint32_t innerH = 0;
            bool valid = false;
        };

        std::vector<StaticModelRect> smRects;
        smRects.reserve(build.staticModelGeoms.size());
        uint32_t pad = std::max(1u, opts.padding);
        uint32_t shelfMaxW = std::max({worldW, 256u});

        uint32_t curX = 0;
        uint32_t curY = worldH;
        uint32_t rowH = 0;
        uint32_t maxUsedX = worldW;

        for (size_t si = 0; si < build.staticModelGeoms.size(); ++si)
        {
            const auto& geom = build.staticModelGeoms[si];
            auto& sm = map.staticModels[geom.staticModelIndex];
            if (!sm.hasLightmap || !geom.hasUVs || geom.indices.empty())
            {
                sm.hasLightmap = false;
                sm.lmUVOffsetScale = glm::vec4(0.0f);
                continue;
            }

            glm::vec2 uvMin(1e10f), uvMax(-1e10f);
            for (const auto& uv : geom.uvs)
            {
                uvMin = glm::min(uvMin, uv);
                uvMax = glm::max(uvMax, uv);
            }

            double worldArea = 0.0;
            for (size_t k = 0; k + 2 < geom.indices.size(); k += 3)
            {
                const glm::vec3& p0 = geom.positions[geom.indices[k + 0]];
                const glm::vec3& p1 = geom.positions[geom.indices[k + 1]];
                const glm::vec3& p2 = geom.positions[geom.indices[k + 2]];
                worldArea += 0.5 * static_cast<double>(glm::length(glm::cross(p1 - p0, p2 - p0)));
            }

            float lmScale = (geom.staticModelIndex < build.staticModelLightmapScale.size())
                                ? build.staticModelLightmapScale[geom.staticModelIndex]
                                : REF_SCALE;
            float texelsPerMeter = (lmScale / REF_SCALE) * opts.texelsPerUnit;
            float sideMeters = std::sqrt(std::max(static_cast<float>(worldArea), 0.04f));
            uint32_t sidePx = static_cast<uint32_t>(std::clamp(std::lround(sideMeters * texelsPerMeter), 16l, 256l));

            uint32_t cellW = sidePx + pad * 2;
            uint32_t cellH = sidePx + pad * 2;
            if (curX > 0 && curX + cellW > shelfMaxW)
            {
                curX = 0;
                curY += rowH;
                rowH = 0;
            }

            StaticModelRect rec;
            rec.geomIdx = si;
            rec.uvMin = uvMin;
            rec.uvMax = uvMax;
            rec.rx = curX;
            rec.ry = curY;
            rec.innerW = sidePx;
            rec.innerH = sidePx;
            rec.valid = true;
            smRects.push_back(rec);

            curX += cellW;
            rowH = std::max(rowH, cellH);
            maxUsedX = std::max(maxUsedX, curX);
        }

        uint32_t totalW = std::max(1u, maxUsedX);
        uint32_t totalH = std::max(1u, curY + rowH);

        map.lightmapWidth = totalW;
        map.lightmapHeight = totalH;
        float invW = 1.0f / static_cast<float>(totalW);
        float invH = 1.0f / static_cast<float>(totalH);

        std::vector<BMAP::Vertex> newVertices;
        std::vector<uint32_t> newIndices;
        newVertices.reserve(map.vertices.size());
        newIndices.reserve(map.indices.size());

        for (size_t di = 0; di < map.drawCalls.size(); ++di)
        {
            auto& dc = map.drawCalls[di];
            uint32_t mi = dcToMeshIndex[di];
            uint32_t newFirst = static_cast<uint32_t>(newIndices.size());

            if (mi == UINT32_MAX || mi >= atlas->meshCount)
            {
                uint32_t base = static_cast<uint32_t>(newVertices.size());
                for (uint32_t k = 0; k < dc.indexCount; ++k)
                {
                    newVertices.push_back(map.vertices[map.indices[dc.firstIndex + k]]);
                    newIndices.push_back(base + k);
                }
                dc.firstIndex = newFirst;
                continue;
            }

            const xatlas::Mesh& xm = atlas->meshes[mi];
            uint32_t base = static_cast<uint32_t>(newVertices.size());

            for (uint32_t vi = 0; vi < xm.vertexCount; ++vi)
            {
                const auto& xv = xm.vertexArray[vi];
                BMAP::Vertex v = map.vertices[map.indices[dc.firstIndex + xv.xref]];
                v.lmUV = glm::vec2(xv.uv[0] * invW, xv.uv[1] * invH);
                newVertices.push_back(v);
            }
            for (uint32_t ii = 0; ii < xm.indexCount; ++ii)
                newIndices.push_back(base + xm.indexArray[ii]);

            dc.firstIndex = newFirst;
            dc.indexCount = xm.indexCount;
        }

        for (const auto& rec : smRects)
        {
            if (!rec.valid)
                continue;
            auto& sm = map.staticModels[build.staticModelGeoms[rec.geomIdx].staticModelIndex];
            glm::vec2 uvSpan = glm::max(rec.uvMax - rec.uvMin, glm::vec2(1e-4f));
            float scaleX = (static_cast<float>(rec.innerW) * invW) / uvSpan.x;
            float scaleY = (static_cast<float>(rec.innerH) * invH) / uvSpan.y;
            float offX = (static_cast<float>(rec.rx + pad) * invW) - rec.uvMin.x * scaleX;
            float offY = (static_cast<float>(rec.ry + pad) * invH) - rec.uvMin.y * scaleY;
            sm.lmUVOffsetScale = glm::vec4(offX, offY, scaleX, scaleY);
            sm.hasLightmap = true;
        }

        map.vertices = std::move(newVertices);
        map.indices = std::move(newIndices);
        xatlas::Destroy(atlas);
        return true;
    }
} // namespace Compiler
