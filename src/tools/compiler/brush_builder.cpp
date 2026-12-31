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
#include "brush_builder.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <map>
#include <sstream>
#include <utility>
#include <glm/gtc/matrix_transform.hpp>

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

namespace Compiler
{
    glm::vec3 ForwardFromAngles(const glm::vec3& angles)
    {
        float p = glm::radians(angles.x);
        float y = glm::radians(angles.y);
        return glm::normalize(glm::vec3(std::cos(p) * std::cos(y), -std::sin(p), std::cos(p) * std::sin(y)));
    }

    namespace
    {
        std::string ToLower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        uint32_t ClassifyMaterialFlags(const std::string& matName, uint32_t explicitFlags)
        {
            if (explicitFlags != 0)
                return explicitFlags;
            std::string m = ToLower(matName);
            if (m == "tools/trigger")
                return BMAP::DC_SOLID;
            if (m.empty() || m == "null" || m == "nodraw" || m.find("tools/nodraw") != std::string::npos)
                return BMAP::DC_SOLID | BMAP::DC_CAST_SHADOW;
            if (m == "tools/clip")
                return BMAP::DC_SOLID;
            if (m.find("water") != std::string::npos)
                return BMAP::DC_VISIBLE | BMAP::DC_WATER;
            return BMAP::DC_VISIBLE | BMAP::DC_SOLID | BMAP::DC_CAST_SHADOW;
        }

        std::vector<glm::dvec3> ClipPolygon(const std::vector<glm::dvec3>& poly, const glm::dvec3& n, double d)
        {
            constexpr double EPS = 1e-5;
            std::vector<glm::dvec3> out;
            if (poly.empty())
                return out;

            size_t count = poly.size();
            for (size_t i = 0; i < count; ++i)
            {
                const glm::dvec3& a = poly[i];
                const glm::dvec3& b = poly[(i + 1) % count];
                double da = glm::dot(n, a) - d;
                double db = glm::dot(n, b) - d;
                bool aIn = da <= EPS;
                bool bIn = db <= EPS;

                if (aIn)
                    out.push_back(a);
                if (aIn != bIn)
                {
                    double t = da / (da - db);
                    out.push_back(a + (b - a) * t);
                }
            }
            return out;
        }

        std::vector<glm::vec3> BuildWindingFromPlanes(const MapFormat::MapSolid& solid, size_t faceIdx)
        {
            const auto& face = solid.faces[faceIdx];
            glm::dvec3 n = glm::normalize(glm::dvec3(face.normal));
            double d = static_cast<double>(face.distance);

            glm::dvec3 ref = (std::abs(n.y) < 0.9) ? glm::dvec3(0.0, 1.0, 0.0) : glm::dvec3(1.0, 0.0, 0.0);
            glm::dvec3 right = glm::normalize(glm::cross(ref, n));
            glm::dvec3 up = glm::normalize(glm::cross(n, right));
            glm::dvec3 center = n * d;

            constexpr double HUGE_EXT = 4096.0;
            std::vector<glm::dvec3> poly = {
                center - right * HUGE_EXT - up * HUGE_EXT,
                center + right * HUGE_EXT - up * HUGE_EXT,
                center + right * HUGE_EXT + up * HUGE_EXT,
                center - right * HUGE_EXT + up * HUGE_EXT,
            };

            for (size_t j = 0; j < solid.faces.size(); ++j)
            {
                if (j == faceIdx)
                    continue;
                const auto& other = solid.faces[j];
                poly = ClipPolygon(poly, glm::normalize(glm::dvec3(other.normal)), static_cast<double>(other.distance));
                if (poly.size() < 3)
                    return {};
            }

            std::vector<glm::vec3> out;
            out.reserve(poly.size());
            for (const auto& p : poly)
                out.push_back(glm::vec3(p));
            return out;
        }

        glm::vec2 ProjectUV(const glm::vec3& pos, const MapFormat::MapFace& face)
        {
            glm::vec3 n = glm::normalize(face.normal);
            glm::vec3 uAx = face.uAxis;
            glm::vec3 vAx = face.vAxis;

            if (std::abs(face.rotation) > 1e-4f)
            {
                glm::mat4 r = glm::rotate(glm::mat4(1.0f), glm::radians(face.rotation), n);
                uAx = glm::vec3(r * glm::vec4(uAx, 0.0f));
                vAx = glm::vec3(r * glm::vec4(vAx, 0.0f));
            }

            float sx = (std::abs(face.scale.x) > 1e-6f) ? face.scale.x : 1.0f;
            float sy = (std::abs(face.scale.y) > 1e-6f) ? face.scale.y : 1.0f;
            return glm::vec2(glm::dot(pos, uAx) / sx + face.shift.x, glm::dot(pos, vAx) / sy + face.shift.y);
        }

        std::vector<glm::vec3> CleanPolygon(const std::vector<glm::vec3>& poly)
        {
            constexpr float DUPLICATE_EPS = 1e-4f;
            constexpr float COLLINEAR_EPS = 1e-5f;
            std::vector<glm::vec3> out;
            out.reserve(poly.size());
            for (const auto& p : poly)
            {
                if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                    return {};
                if (out.empty() || glm::length(p - out.back()) > DUPLICATE_EPS)
                    out.push_back(p);
            }
            if (out.size() > 1 && glm::length(out.front() - out.back()) <= DUPLICATE_EPS)
                out.pop_back();

            bool removed = true;
            while (removed && out.size() >= 3)
            {
                removed = false;
                for (size_t i = 0; i < out.size(); ++i)
                {
                    const glm::vec3& a = out[(i + out.size() - 1) % out.size()];
                    const glm::vec3& b = out[i];
                    const glm::vec3& c = out[(i + 1) % out.size()];
                    const glm::vec3 ab = b - a;
                    const glm::vec3 bc = c - b;
                    const float scale = glm::length(ab) * glm::length(bc);
                    if (glm::length(glm::cross(ab, bc)) <= COLLINEAR_EPS * scale + 1e-10f)
                    {
                        out.erase(out.begin() + i);
                        removed = true;
                        break;
                    }
                }
            }
            return out;
        }

        void AppendSolidBatch(const std::vector<MapFormat::MapSolid>& solids, const glm::vec3& originOffset, BuildResult& result,
                              uint32_t& outFirstDC, uint32_t& outDCCount, glm::vec3& outMins, glm::vec3& outMaxs, bool forceWater = false)
        {
            auto& map = result.map;

            struct TempFace
            {
                std::vector<BMAP::Vertex> verts;
                uint32_t flags = 0;
                uint32_t solid = 0;
                glm::vec3 faceNormal{0.0f};
            };
            using BatchKey = std::pair<std::string, int>;
            std::map<BatchKey, std::vector<TempFace>> batches;

            outMins = glm::vec3(1e10f);
            outMaxs = glm::vec3(-1e10f);

            for (const auto& solid : solids)
            {
                for (size_t fi = 0; fi < solid.faces.size(); ++fi)
                {
                    const auto& face = solid.faces[fi];
                    std::vector<glm::vec3> poly = face.vertices.size() >= 3 ? face.vertices : BuildWindingFromPlanes(solid, fi);
                    poly = CleanPolygon(poly);
                    if (poly.size() < 3 || face.hasDisplacement)
                        continue;

                    uint32_t flags;
                    if (forceWater)
                    {
                        if (glm::normalize(face.normal).y < 0.7f)
                            continue;
                        flags = BMAP::DC_VISIBLE | BMAP::DC_WATER;
                    }
                    else
                    {
                        flags = ClassifyMaterialFlags(face.material, face.flags);
                    }
                    if (flags == BMAP::DC_NONE)
                        continue;

                    glm::vec3 N = glm::normalize(face.normal);
                    glm::vec3 T = glm::length(face.uAxis) > 1e-4f ? glm::normalize(face.uAxis) : glm::vec3(1.0f, 0.0f, 0.0f);
                    T = glm::normalize(T - N * glm::dot(T, N));
                    glm::vec3 B = glm::length(face.vAxis) > 1e-4f ? glm::normalize(face.vAxis) : glm::cross(N, T);
                    float sign = glm::dot(glm::cross(N, T), B) < 0.0f ? -1.0f : 1.0f;

                    TempFace tf;
                    tf.flags = flags;
                    tf.solid = static_cast<uint32_t>(&solid - solids.data());
                    tf.faceNormal = N;
                    tf.verts.reserve(poly.size());
                    for (const auto& worldP : poly)
                    {
                        BMAP::Vertex v;
                        v.position = worldP - originOffset;
                        v.normal = N;
                        v.tangent = glm::vec4(T, sign);
                        v.uv = ProjectUV(worldP, face);
                        tf.verts.push_back(v);
                        outMins = glm::min(outMins, v.position);
                        outMaxs = glm::max(outMaxs, v.position);
                    }

                    int quantizedScale = std::max(1, static_cast<int>(std::round(std::max(1.0f, face.lightmapScale) * 10.0f)));
                    std::string batchMat = forceWater ? "tools/water" : face.material;
                    batches[{ToLower(batchMat), quantizedScale}].push_back(std::move(tf));
                }
            }

            if (result.smoothAngle > 0.0f)
            {
                struct Corner
                {
                    TempFace* face;
                    size_t vert;
                    float weight;
                };
                std::map<std::array<long long, 3>, std::vector<Corner>> welded;

                for (auto& [key, faces] : batches)
                {
                    for (auto& tf : faces)
                    {
                        if (!(tf.flags & BMAP::DC_VISIBLE) || (tf.flags & BMAP::DC_WATER))
                            continue;
                        size_t count = tf.verts.size();
                        for (size_t i = 0; i < count; ++i)
                        {
                            const glm::vec3& p = tf.verts[i].position;
                            glm::vec3 a = tf.verts[(i + count - 1) % count].position - p;
                            glm::vec3 b = tf.verts[(i + 1) % count].position - p;
                            float len = glm::length(a) * glm::length(b);
                            float weight = len > 1e-10f ? std::acos(glm::clamp(glm::dot(a, b) / len, -1.0f, 1.0f)) : 0.0f;
                            welded[{std::llround(p.x * 1000.0), std::llround(p.y * 1000.0), std::llround(p.z * 1000.0)}].push_back(
                                {&tf, i, weight});
                        }
                    }
                }

                const float sameCos = std::cos(glm::radians(result.smoothAngle));
                const float otherCos = std::cos(glm::radians(std::min(result.smoothAngle, 31.0f)));

                for (const auto& [pos, corners] : welded)
                {
                    for (const auto& c : corners)
                    {
                        glm::vec3 sum(0.0f);
                        for (const auto& o : corners)
                        {
                            float limit = o.face->solid == c.face->solid ? sameCos : otherCos;
                            if (glm::dot(c.face->faceNormal, o.face->faceNormal) >= limit)
                                sum += o.face->faceNormal * o.weight;
                        }
                        if (glm::length(sum) < 1e-6f)
                            continue;

                        BMAP::Vertex& v = c.face->verts[c.vert];
                        v.normal = glm::normalize(sum);
                        glm::vec3 t = glm::vec3(v.tangent);
                        v.tangent = glm::vec4(glm::normalize(t - v.normal * glm::dot(t, v.normal)), v.tangent.w);
                    }
                }
            }

            outFirstDC = static_cast<uint32_t>(map.drawCalls.size());
            outDCCount = 0;

            for (const auto& [key, faces] : batches)
            {
                BMAP::DrawCall dc;
                dc.material = key.first;
                dc.firstIndex = static_cast<uint32_t>(map.indices.size());
                dc.flags = faces.front().flags;
                dc.mins = glm::vec3(1e10f);
                dc.maxs = glm::vec3(-1e10f);

                for (const auto& tf : faces)
                {
                    uint32_t baseVert = static_cast<uint32_t>(map.vertices.size());
                    for (const auto& v : tf.verts)
                    {
                        map.vertices.push_back(v);
                        dc.mins = glm::min(dc.mins, v.position);
                        dc.maxs = glm::max(dc.maxs, v.position);
                    }
                    for (size_t i = 1; i + 1 < tf.verts.size(); ++i)
                    {
                        const glm::vec3& p0 = tf.verts[0].position;
                        const glm::vec3& p1 = tf.verts[i].position;
                        const glm::vec3& p2 = tf.verts[i + 1].position;
                        if (glm::length(glm::cross(p1 - p0, p2 - p0)) <= 1e-10f)
                            continue;
                        map.indices.push_back(baseVert);
                        map.indices.push_back(baseVert + static_cast<uint32_t>(i));
                        map.indices.push_back(baseVert + static_cast<uint32_t>(i + 1));
                    }
                }

                dc.indexCount = static_cast<uint32_t>(map.indices.size()) - dc.firstIndex;
                if (dc.indexCount > 0)
                {
                    map.drawCalls.push_back(std::move(dc));
                    result.drawCallLightmapScale.push_back(static_cast<float>(key.second) * 0.1f);
                    ++outDCCount;
                }
            }

            for (const auto& solid : solids)
            {
                for (size_t fi = 0; fi < solid.faces.size(); ++fi)
                {
                    const auto& face = solid.faces[fi];
                    if (!face.hasDisplacement)
                        continue;
                    std::vector<glm::vec3> poly = face.vertices.size() >= 3 ? face.vertices : BuildWindingFromPlanes(solid, fi);
                    if (poly.size() != 4)
                        continue;

                    glm::vec3 N = glm::normalize(face.normal);
                    glm::vec3 T = glm::length(face.uAxis) > 1e-4f ? glm::normalize(face.uAxis) : glm::vec3(1, 0, 0);
                    T = glm::normalize(T - N * glm::dot(T, N));
                    glm::vec3 B = glm::length(face.vAxis) > 1e-4f ? glm::normalize(face.vAxis) : glm::cross(N, T);
                    float sign = glm::dot(glm::cross(N, T), B) < 0.0f ? -1.0f : 1.0f;

                    BMAP::DrawCall dc;
                    dc.material = ToLower(face.material);
                    dc.firstIndex = static_cast<uint32_t>(map.indices.size());
                    dc.flags = BMAP::DC_VISIBLE | BMAP::DC_SOLID | BMAP::DC_DISPLACEMENT | BMAP::DC_CAST_SHADOW;
                    dc.mins = glm::vec3(1e10f);
                    dc.maxs = glm::vec3(-1e10f);

                    uint32_t baseVert = static_cast<uint32_t>(map.vertices.size());
                    BMAP::DispInfo info;
                    info.material2 = ToLower(face.displacement.material2);
                    info.drawCallIndex = static_cast<uint32_t>(map.drawCalls.size());
                    info.power = face.displacement.power;
                    info.firstDispVert = static_cast<uint32_t>(map.dispVerts.size());

                    for (int c = 0; c < 4; ++c)
                    {
                        info.corners[c] = poly[c] - originOffset;
                        BMAP::Vertex v;
                        v.position = info.corners[c];
                        v.normal = N;
                        v.tangent = glm::vec4(T, sign);
                        v.uv = ProjectUV(poly[c], face);
                        map.vertices.push_back(v);
                        dc.mins = glm::min(dc.mins, v.position);
                        dc.maxs = glm::max(dc.maxs, v.position);
                    }
                    map.indices.push_back(baseVert + 0);
                    map.indices.push_back(baseVert + 1);
                    map.indices.push_back(baseVert + 2);
                    map.indices.push_back(baseVert + 0);
                    map.indices.push_back(baseVert + 2);
                    map.indices.push_back(baseVert + 3);
                    dc.indexCount = 6;

                    int gSize = (1 << info.power) + 1;
                    size_t expected = static_cast<size_t>(gSize) * gSize;
                    for (size_t gi = 0; gi < expected; ++gi)
                    {
                        BMAP::DispVert dv;
                        dv.direction = N;
                        dv.distance = (gi < face.displacement.distances.size()) ? face.displacement.distances[gi] : 0.0f;
                        dv.alpha = (gi < face.displacement.alphas.size()) ? face.displacement.alphas[gi] : 0.0f;
                        map.dispVerts.push_back(dv);
                    }

                    map.dispInfos.push_back(std::move(info));
                    map.drawCalls.push_back(std::move(dc));
                    result.drawCallLightmapScale.push_back(std::max(1.0f, face.lightmapScale));
                    ++outDCCount;
                }
            }
        }

        bool LoadStaticGLB(const std::string& fullPath, const glm::mat4& xform, StaticModelGeometry& outGeom, glm::vec3& outMins,
                           glm::vec3& outMaxs, BakeTextureSet* texSet)
        {
            cgltf_options opts{};
            cgltf_data* data = nullptr;
            if (cgltf_parse_file(&opts, fullPath.c_str(), &data) != cgltf_result_success)
                return false;
            if (cgltf_load_buffers(&opts, data, fullPath.c_str()) != cgltf_result_success)
            {
                cgltf_free(data);
                return false;
            }

            outMins = glm::vec3(1e10f);
            outMaxs = glm::vec3(-1e10f);
            bool allHaveUVs = true;
            bool allHaveNormals = true;
            glm::mat3 normalMat = glm::mat3(glm::transpose(glm::inverse(xform)));

            for (cgltf_size mi = 0; mi < data->meshes_count; ++mi)
            {
                const auto& mesh = data->meshes[mi];
                for (cgltf_size pi = 0; pi < mesh.primitives_count; ++pi)
                {
                    const auto& prim = mesh.primitives[pi];
                    const cgltf_accessor* posAcc = nullptr;
                    const cgltf_accessor* normAcc = nullptr;
                    const cgltf_accessor* uvAcc = nullptr;

                    for (cgltf_size ai = 0; ai < prim.attributes_count; ++ai)
                    {
                        if (prim.attributes[ai].type == cgltf_attribute_type_position)
                            posAcc = prim.attributes[ai].data;
                        if (prim.attributes[ai].type == cgltf_attribute_type_normal)
                            normAcc = prim.attributes[ai].data;
                        if (prim.attributes[ai].type == cgltf_attribute_type_texcoord && prim.attributes[ai].index == 0)
                            uvAcc = prim.attributes[ai].data;
                    }
                    if (!posAcc)
                        continue;
                    if (!uvAcc)
                        allHaveUVs = false;
                    if (!normAcc)
                        allHaveNormals = false;

                    int texIndex = -1;
                    if (texSet && prim.material && prim.material->name)
                    {
                        std::string modelStem = ToLower(std::filesystem::path(fullPath).stem().string());
                        std::string matName = ToLower(prim.material->name);
                        texIndex = texSet->LoadMaterial("models/" + modelStem + "/" + matName);
                    }
                    size_t indexStart = outGeom.indices.size();

                    uint32_t base = static_cast<uint32_t>(outGeom.positions.size());
                    for (cgltf_size vi = 0; vi < posAcc->count; ++vi)
                    {
                        float p[3] = {};
                        cgltf_accessor_read_float(posAcc, vi, p, 3);
                        glm::vec3 wp = glm::vec3(xform * glm::vec4(p[0], p[1], p[2], 1.0f));
                        outGeom.positions.push_back(wp);
                        outMins = glm::min(outMins, wp);
                        outMaxs = glm::max(outMaxs, wp);

                        glm::vec3 wn(0.0f, 1.0f, 0.0f);
                        if (normAcc)
                        {
                            float n[3] = {};
                            cgltf_accessor_read_float(normAcc, vi, n, 3);
                            glm::vec3 tn = normalMat * glm::vec3(n[0], n[1], n[2]);
                            float len = glm::length(tn);
                            if (len > 1e-6f)
                                wn = tn / len;
                        }
                        outGeom.normals.push_back(wn);

                        glm::vec2 uv(0.0f);
                        if (uvAcc)
                            cgltf_accessor_read_float(uvAcc, vi, &uv.x, 2);
                        outGeom.uvs.push_back(uv);
                    }

                    if (prim.indices)
                        for (cgltf_size ii = 0; ii < prim.indices->count; ++ii)
                            outGeom.indices.push_back(base + static_cast<uint32_t>(cgltf_accessor_read_index(prim.indices, ii)));
                    else
                        for (cgltf_size vi = 0; vi < posAcc->count; ++vi)
                            outGeom.indices.push_back(base + static_cast<uint32_t>(vi));

                    size_t triCount = (outGeom.indices.size() - indexStart) / 3;
                    for (size_t t = 0; t < triCount; ++t)
                        outGeom.triTexIndex.push_back(texIndex);
                }
            }

            outGeom.hasUVs = allHaveUVs && !outGeom.uvs.empty();
            outGeom.hasNormals = allHaveNormals && outGeom.normals.size() == outGeom.positions.size();
            cgltf_free(data);
            return !outGeom.indices.empty();
        }
    } // namespace

    glm::mat4 BrushModelWorldTransform(const BMAP::MapData& map, uint32_t index)
    {
        glm::mat4 xform(1.0f);
        for (const auto& ed : map.entities)
        {
            if (ed.modelIndex != static_cast<int>(index))
                continue;
            glm::vec3 origin(0.0f), angles(0.0f);
            auto originIt = ed.keyvalues.find("origin");
            auto anglesIt = ed.keyvalues.find("angles");
            if (originIt != ed.keyvalues.end())
            {
                std::stringstream ss(originIt->second);
                ss >> origin.x >> origin.y >> origin.z;
            }
            if (anglesIt != ed.keyvalues.end())
            {
                std::stringstream ss(anglesIt->second);
                ss >> angles.x >> angles.y >> angles.z;
            }
            const float d2r = 0.01745329251994329576f;
            xform = glm::translate(glm::mat4(1.0f), origin);
            xform = glm::rotate(xform, angles.y * d2r, glm::vec3(0, 1, 0));
            xform = glm::rotate(xform, angles.x * d2r, glm::vec3(1, 0, 0));
            xform = glm::rotate(xform, angles.z * d2r, glm::vec3(0, 0, 1));
            break;
        }
        return xform;
    }

    BuildResult BuildGeometry(const MapFormat::MapFile& src, const std::string& assetBaseDir, float smoothAngle, BakeTextureSet* texSet)
    {
        BuildResult result;
        result.smoothAngle = smoothAngle;
        auto& map = result.map;

        EntityData worldspawn;
        worldspawn.className = "worldspawn";
        for (const auto& [k, v] : src.properties)
        {
            if (k.rfind("editor_", 0) == 0 || k.rfind("cordon_", 0) == 0)
                continue;
            worldspawn.keyvalues[k] = v;
        }
        auto skyIt = src.properties.find("skyname");
        if (skyIt != src.properties.end())
            map.skyName = skyIt->second;
        map.entities.push_back(std::move(worldspawn));

        uint32_t worldFirstDC = 0, worldDCCount = 0;
        glm::vec3 worldMins, worldMaxs;
        AppendSolidBatch(src.worldSolids, glm::vec3(0.0f), result, worldFirstDC, worldDCCount, worldMins, worldMaxs);

        for (const auto& me : src.entities)
        {
            if (me.className == "env_model")
            {
                auto modelIt = me.keyvalues.find("model");
                if (modelIt == me.keyvalues.end() || modelIt->second.empty())
                    continue;

                float scale = 1.0f;
                if (auto scIt = me.keyvalues.find("scale"); scIt != me.keyvalues.end() && !scIt->second.empty())
                    scale = std::stof(scIt->second);

                float lmScale = 16.0f;
                if (auto lmsIt = me.keyvalues.find("lightmap_scale"); lmsIt != me.keyvalues.end() && !lmsIt->second.empty())
                    lmScale = std::max(1.0f, std::stof(lmsIt->second));

                glm::mat4 m = glm::translate(glm::mat4(1.0f), me.origin);
                m = glm::rotate(m, glm::radians(me.angles.y), glm::vec3(0.0f, 1.0f, 0.0f));
                m = glm::rotate(m, glm::radians(me.angles.x), glm::vec3(1.0f, 0.0f, 0.0f));
                m = glm::rotate(m, glm::radians(me.angles.z), glm::vec3(0.0f, 0.0f, 1.0f));
                m = glm::scale(m, glm::vec3(scale));

                BMAP::StaticModel sm;
                sm.modelPath = modelIt->second;
                sm.transform = m;
                sm.hasLightmap = true;

                std::filesystem::path fullPath = std::filesystem::path(assetBaseDir) / sm.modelPath;
                StaticModelGeometry geom;
                geom.staticModelIndex = static_cast<uint32_t>(map.staticModels.size());
                if (std::filesystem::exists(fullPath) && LoadStaticGLB(fullPath.string(), m, geom, sm.mins, sm.maxs, texSet))
                {
                    result.staticModelGeoms.push_back(std::move(geom));
                }
                else
                {
                    sm.hasLightmap = false;
                    sm.mins = me.origin - glm::vec3(scale);
                    sm.maxs = me.origin + glm::vec3(scale);
                }

                map.staticModels.push_back(std::move(sm));
                result.staticModelLightmapScale.push_back(lmScale);
                continue;
            }

            EntityData ed;
            ed.className = me.className;
            ed.keyvalues = me.keyvalues;
            ed.outputs = me.outputs;

            std::ostringstream oss;
            oss << me.origin.x << " " << me.origin.y << " " << me.origin.z;
            ed.keyvalues["origin"] = oss.str();

            if (ed.keyvalues.find("angles") == ed.keyvalues.end() || glm::length(me.angles) > 1e-4f)
            {
                std::ostringstream aoss;
                aoss << me.angles.x << " " << me.angles.y << " " << me.angles.z;
                ed.keyvalues["angles"] = aoss.str();
            }

            if (!me.solids.empty())
            {
                bool funcWater = ToLower(me.className) == "func_water";
                BMAP::BrushModel bm;
                AppendSolidBatch(me.solids, me.origin, result, bm.firstDrawCall, bm.drawCallCount, bm.mins, bm.maxs, funcWater);
                if (bm.drawCallCount > 0)
                {
                    ed.modelIndex = static_cast<int>(map.brushModels.size());
                    map.brushModels.push_back(bm);
                }
            }

            map.entities.push_back(std::move(ed));
        }

        map.loaded = true;
        return result;
    }
} // namespace Compiler
