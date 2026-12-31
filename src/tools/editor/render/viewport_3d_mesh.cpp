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
#include "viewport_3d.h"
#include "document.h"
#include "entity_helpers.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <map>

namespace Editor
{
    namespace
    {
        void AppendWireBox(std::vector<Viewport3D::PreviewVertex>& out, const glm::vec3& c, float r, const glm::vec3& col)
        {
            glm::vec3 p[8] = {
                c + glm::vec3(-r, -r, -r), c + glm::vec3(r, -r, -r), c + glm::vec3(r, r, -r), c + glm::vec3(-r, r, -r),
                c + glm::vec3(-r, -r, r),  c + glm::vec3(r, -r, r),  c + glm::vec3(r, r, r),  c + glm::vec3(-r, r, r),
            };
            const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
            for (const auto& e : edges)
            {
                out.push_back({p[e[0]], glm::vec3(0.0f), glm::vec2(0.0f), col});
                out.push_back({p[e[1]], glm::vec3(0.0f), glm::vec2(0.0f), col});
            }
        }

        void AppendSpotCone(std::vector<Viewport3D::PreviewVertex>& lines, std::vector<Viewport3D::PreviewVertex>& overlays,
                            const glm::vec3& origin, const glm::vec3& dir, float innerDeg, float outerDeg, float distance,
                            const glm::vec3& color, bool selected)
        {
            glm::vec3 fwd = glm::normalize(dir);
            glm::vec3 ref = (std::abs(fwd.y) < 0.95f) ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
            glm::vec3 right = glm::normalize(glm::cross(ref, fwd));
            glm::vec3 up = glm::cross(fwd, right);

            float len = selected ? std::clamp(distance, 1.0f, 8.0f) : 1.25f;
            float innerLen = len * 0.5f;
            float outerR = len * std::tan(glm::radians(std::clamp(outerDeg, 1.0f, 85.0f)));
            float innerR = innerLen * std::tan(glm::radians(std::clamp(innerDeg, 0.5f, std::clamp(outerDeg, 1.0f, 85.0f))));

            glm::vec3 outerCenter = origin + fwd * len;
            glm::vec3 innerCenter = origin + fwd * innerLen;

            constexpr int SEGS = 20;
            glm::vec3 outerPts[SEGS], innerPts[SEGS];
            for (int i = 0; i < SEGS; ++i)
            {
                float a = 2.0f * 3.14159265f * static_cast<float>(i) / static_cast<float>(SEGS);
                glm::vec3 radial = right * std::cos(a) + up * std::sin(a);
                outerPts[i] = outerCenter + radial * outerR;
                innerPts[i] = innerCenter + radial * innerR;
            }

            glm::vec3 axisCol = selected ? glm::vec3(1.0f, 0.35f, 0.35f) : color;
            lines.push_back({origin, glm::vec3(0.0f), glm::vec2(0.0f), axisCol});
            lines.push_back({outerCenter, glm::vec3(0.0f), glm::vec2(0.0f), axisCol});

            glm::vec3 innerCol = glm::mix(color, glm::vec3(1.0f), 0.35f);
            for (int i = 0; i < SEGS; ++i)
            {
                int j = (i + 1) % SEGS;
                lines.push_back({outerPts[i], glm::vec3(0.0f), glm::vec2(0.0f), color});
                lines.push_back({outerPts[j], glm::vec3(0.0f), glm::vec2(0.0f), color});
                if (selected)
                {
                    lines.push_back({innerPts[i], glm::vec3(0.0f), glm::vec2(0.0f), innerCol});
                    lines.push_back({innerPts[j], glm::vec3(0.0f), glm::vec2(0.0f), innerCol});
                    if ((i % 2) == 0)
                    {
                        lines.push_back({origin, glm::vec3(0.0f), glm::vec2(0.0f), color});
                        lines.push_back({outerPts[i], glm::vec3(0.0f), glm::vec2(0.0f), color});
                    }
                    overlays.push_back({origin, fwd, glm::vec2(0.0f), color});
                    overlays.push_back({outerPts[i], fwd, glm::vec2(0.0f), color});
                    overlays.push_back({outerPts[j], fwd, glm::vec2(0.0f), color});
                    overlays.push_back({origin, fwd, glm::vec2(0.0f), innerCol});
                    overlays.push_back({innerPts[i], fwd, glm::vec2(0.0f), innerCol});
                    overlays.push_back({innerPts[j], fwd, glm::vec2(0.0f), innerCol});
                }
                else if ((i % 5) == 0)
                {
                    lines.push_back({origin, glm::vec3(0.0f), glm::vec2(0.0f), color});
                    lines.push_back({outerPts[i], glm::vec3(0.0f), glm::vec2(0.0f), color});
                }
            }
        }

        glm::mat4 EntityModelMatrix(const MapFormat::MapEntity& e)
        {
            float scale = ParseEntityFloat(e, "scale", 1.0f);
            glm::mat4 m = glm::translate(glm::mat4(1.0f), e.origin);
            m = glm::rotate(m, glm::radians(e.angles.y), glm::vec3(0.0f, 1.0f, 0.0f));
            m = glm::rotate(m, glm::radians(e.angles.x), glm::vec3(1.0f, 0.0f, 0.0f));
            m = glm::rotate(m, glm::radians(e.angles.z), glm::vec3(0.0f, 0.0f, 1.0f));
            return glm::scale(m, glm::vec3(scale));
        }
    } // namespace

    void Viewport3D::AppendSolidBox(std::vector<PreviewVertex>& out, const glm::vec3& c, float r, const glm::vec3& col)
    {
        glm::vec3 mn = c - glm::vec3(r), mx = c + glm::vec3(r);
        auto quad = [&](glm::vec3 a, glm::vec3 b, glm::vec3 d, glm::vec3 e, glm::vec3 n)
        {
            out.push_back({a, n, {0, 0}, col});
            out.push_back({b, n, {0, 0}, col});
            out.push_back({d, n, {0, 0}, col});
            out.push_back({a, n, {0, 0}, col});
            out.push_back({d, n, {0, 0}, col});
            out.push_back({e, n, {0, 0}, col});
        };
        quad({mn.x, mx.y, mx.z}, {mx.x, mx.y, mx.z}, {mx.x, mx.y, mn.z}, {mn.x, mx.y, mn.z}, {0, 1, 0});
        quad({mn.x, mn.y, mn.z}, {mx.x, mn.y, mn.z}, {mx.x, mn.y, mx.z}, {mn.x, mn.y, mx.z}, {0, -1, 0});
        quad({mn.x, mn.y, mx.z}, {mx.x, mn.y, mx.z}, {mx.x, mx.y, mx.z}, {mn.x, mx.y, mx.z}, {0, 0, 1});
        quad({mx.x, mn.y, mn.z}, {mn.x, mn.y, mn.z}, {mn.x, mx.y, mn.z}, {mx.x, mx.y, mn.z}, {0, 0, -1});
        quad({mx.x, mn.y, mx.z}, {mx.x, mn.y, mn.z}, {mx.x, mx.y, mn.z}, {mx.x, mx.y, mx.z}, {1, 0, 0});
        quad({mn.x, mn.y, mn.z}, {mn.x, mn.y, mx.z}, {mn.x, mx.y, mx.z}, {mn.x, mx.y, mn.z}, {-1, 0, 0});
    }

    void Viewport3D::RebuildMeshes()
    {
        m_meshesDirty = false;
        std::map<std::string, std::vector<PreviewVertex>> groupedTris;
        std::map<std::string, std::vector<PreviewVertex>> groupedDispBlend;
        std::vector<PreviewVertex> entSolids;
        std::vector<PreviewVertex> lines;
        std::vector<PreviewVertex> overlays;

        const auto& selSolids = m_doc->GetSelectedSolids();
        const auto& selEnts = m_doc->GetSelectedEntities();
        const auto& faceRef = m_doc->GetSelectedFace();
        const auto& selFaces = m_doc->GetSelectedFaces();

        for (const auto& rs : m_doc->GetRenderSolids())
        {
            if (!m_doc->IsRenderSolidVisible(rs))
                continue;
            bool sel = selSolids.count(rs.id) > 0 || (rs.entityId != 0 && selEnts.count(rs.entityId) > 0);
            glm::vec3 edgeCol =
                sel ? glm::vec3(1.0f, 0.45f, 0.15f)
                    : (m_renderMode == RenderMode3D::Wireframe ? glm::vec3(0.45f, 0.75f, 1.0f) : glm::vec3(0.07f, 0.07f, 0.09f));

            for (const auto& face : rs.faces)
            {
                if (face.vertices.size() < 3)
                    continue;
                bool faceSel = faceRef.valid && faceRef.solidId == rs.id && faceRef.entityId == rs.entityId &&
                               faceRef.faceIndex == face.sourceFaceIndex;
                for (const auto& sf : selFaces)
                    if (sf.valid && sf.solidId == rs.id && sf.entityId == rs.entityId && sf.faceIndex == face.sourceFaceIndex)
                        faceSel = true;
                glm::vec3 tint = faceSel ? glm::vec3(1.0f, 0.65f, 0.2f) : (sel ? glm::vec3(1.0f, 0.55f, 0.35f) : glm::vec3(1.0f));
                auto& dst = groupedTris[face.material];

                glm::vec3 refAx = (std::abs(face.normal.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
                glm::vec3 gU = glm::normalize(glm::cross(refAx, face.normal));
                glm::vec3 gV = glm::cross(face.normal, gU);
                auto lmPt = [&](const glm::vec3& p) { return glm::vec2(glm::dot(p, gU), glm::dot(p, gV)) * face.lightmapScale * 0.25f; };

                for (size_t i = 1; i + 1 < face.vertices.size(); ++i)
                {
                    dst.push_back({face.vertices[0], face.normal, face.uvs[0], tint, 0.0f, lmPt(face.vertices[0]), face.lightmapScale});
                    dst.push_back({face.vertices[i], face.normal, face.uvs[i], tint, 0.0f, lmPt(face.vertices[i]), face.lightmapScale});
                    dst.push_back(
                        {face.vertices[i + 1], face.normal, face.uvs[i + 1], tint, 0.0f, lmPt(face.vertices[i + 1]), face.lightmapScale});
                }

                if (face.isDisplacement && !face.material2.empty() && face.alphas.size() == face.vertices.size())
                {
                    auto& bdst = groupedDispBlend[face.material2];
                    for (size_t i = 1; i + 1 < face.vertices.size(); ++i)
                    {
                        bdst.push_back(
                            {face.vertices[0], face.normal, face.uvs[0], tint, face.alphas[0], lmPt(face.vertices[0]), face.lightmapScale});
                        bdst.push_back(
                            {face.vertices[i], face.normal, face.uvs[i], tint, face.alphas[i], lmPt(face.vertices[i]), face.lightmapScale});
                        bdst.push_back({face.vertices[i + 1], face.normal, face.uvs[i + 1], tint, face.alphas[i + 1],
                                        lmPt(face.vertices[i + 1]), face.lightmapScale});
                    }
                }

                if (m_renderMode == RenderMode3D::Wireframe ||
                    (face.isDisplacement && m_doc->GetActiveTool() == EditorTool::FaceEdit && m_doc->IsDispSculptActive()))
                {
                    for (size_t i = 0; i < face.vertices.size(); ++i)
                    {
                        lines.push_back({face.vertices[i], glm::vec3(0.0f), glm::vec2(0.0f), edgeCol});
                        lines.push_back({face.vertices[(i + 1) % face.vertices.size()], glm::vec3(0.0f), glm::vec2(0.0f), edgeCol});
                    }
                }
            }
        }

        for (const auto& previewSolid : m_doc->GetPrimitivePreviewSolids())
        {
            const RenderSolid rs = BuildRenderSolid(previewSolid, 0);
            for (const auto& face : rs.faces)
            {
                if (face.vertices.size() < 3)
                    continue;
                auto& dst = groupedTris[face.material];
                const glm::vec3 tint(1.0f, 0.8f, 0.25f);
                glm::vec3 refAx = (std::abs(face.normal.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
                glm::vec3 gU = glm::normalize(glm::cross(refAx, face.normal));
                glm::vec3 gV = glm::cross(face.normal, gU);
                auto lmPt = [&](const glm::vec3& p) { return glm::vec2(glm::dot(p, gU), glm::dot(p, gV)) * face.lightmapScale * 0.25f; };

                for (size_t i = 1; i + 1 < face.vertices.size(); ++i)
                {
                    dst.push_back({face.vertices[0], face.normal, face.uvs[0], tint, 0.0f, lmPt(face.vertices[0]), face.lightmapScale});
                    dst.push_back({face.vertices[i], face.normal, face.uvs[i], tint, 0.0f, lmPt(face.vertices[i]), face.lightmapScale});
                    dst.push_back(
                        {face.vertices[i + 1], face.normal, face.uvs[i + 1], tint, 0.0f, lmPt(face.vertices[i + 1]), face.lightmapScale});
                }

                if (m_renderMode == RenderMode3D::Wireframe)
                {
                    for (size_t i = 0; i < face.vertices.size(); ++i)
                    {
                        lines.push_back({face.vertices[i], glm::vec3(0.0f), glm::vec2(0.0f), tint});
                        lines.push_back({face.vertices[(i + 1) % face.vertices.size()], glm::vec3(0.0f), glm::vec2(0.0f), tint});
                    }
                }
            }
        }

        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!e.solids.empty() || !m_doc->IsEntityVisible(e))
                continue;
            bool sel = selEnts.count(e.id) > 0;
            glm::vec3 col(0.3f, 0.85f, 0.45f);
            float halfSz = 0.3f;
            if (const auto* def = m_doc->GetEntityDefs().Find(e.className))
            {
                col = glm::vec3(def->color.redF(), def->color.greenF(), def->color.blueF());
                halfSz = std::max(0.25f, def->halfSize);
            }

            bool isLight = IsLightEntity(e, m_doc->GetEntityDefs());
            glm::vec3 lightCol = isLight ? ParseLightColor(e) : col;
            if (isLight)
                col = lightCol;

            if (e.className == "light_spot" || e.className == "light_dynamic_spot")
            {
                glm::vec3 dir = ForwardFromAngles(e.angles);
                float innerDeg = ParseEntityFloat(e, "cone_inner", 30.0f);
                float outerDeg = ParseEntityFloat(e, "cone_outer", 45.0f);
                float dist = ParseEntityFloat(e, "radius", 30.0f);
                AppendSpotCone(lines, overlays, e.origin, dir, innerDeg, outerDeg, dist, lightCol, sel);
            }
            else if (e.className == "light_environment" || e.className == "info_player_start" || e.className == "info_monitorcamera" ||
                     e.className == "point_viewcamera")
            {
                glm::vec3 dir = ForwardFromAngles(e.angles);
                glm::vec3 dc = sel ? glm::vec3(1.0f, 0.9f, 0.2f) : col;
                lines.push_back({e.origin, glm::vec3(0.0f), glm::vec2(0.0f), dc});
                lines.push_back({e.origin + dir * 1.1f, glm::vec3(0.0f), glm::vec2(0.0f), dc});
            }

            if (e.className == "info_decal")
            {
                std::string texName;
                if (auto it = e.keyvalues.find("texture"); it != e.keyvalues.end())
                    texName = it->second;
                glm::vec3 N(0.0f, 1.0f, 0.0f);
                float bestD = 1e10f;
                for (const auto& rs : m_doc->GetRenderSolids())
                {
                    for (const auto& f : rs.faces)
                    {
                        if (!f.vertices.empty())
                        {
                            glm::vec3 toOrigin = e.origin - f.vertices[0];
                            float d = std::abs(glm::dot(toOrigin, f.normal));
                            if (d < bestD)
                            {
                                bestD = d;
                                N = (glm::dot(f.normal, toOrigin) < 0.0f) ? -f.normal : f.normal;
                            }
                        }
                    }
                }
                glm::vec3 up = (std::abs(N.y) < 0.95f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
                float decalScale = std::max(0.001f, ParseEntityFloat(e, "scale", 1.0f));
                glm::vec3 T = glm::normalize(glm::cross(up, N)) * (decalScale * 0.5f);
                glm::vec3 B = glm::cross(N, T);
                glm::vec3 c = e.origin + N * 0.001f;
                glm::vec3 tint = sel ? glm::vec3(1.0f, 0.55f, 0.35f) : glm::vec3(1.0f);
                if (m_renderMode != RenderMode3D::LightmapGrid)
                {
                    auto& dst = groupedTris[texName];
                    dst.push_back({c - T - B, N, {0, 0}, tint});
                    dst.push_back({c + T - B, N, {1, 0}, tint});
                    dst.push_back({c + T + B, N, {1, 1}, tint});
                    dst.push_back({c - T - B, N, {0, 0}, tint});
                    dst.push_back({c + T + B, N, {1, 1}, tint});
                    dst.push_back({c - T + B, N, {0, 1}, tint});
                    dst.push_back({c + T + B, N, {1, 1}, tint});
                    dst.push_back({c + T - B, N, {1, 0}, tint});
                    dst.push_back({c - T - B, N, {0, 0}, tint});
                    dst.push_back({c + T + B, N, {1, 1}, tint});
                    dst.push_back({c - T + B, N, {0, 1}, tint});
                    dst.push_back({c - T - B, N, {0, 0}, tint});
                }
                AppendWireBox(lines, e.origin, 0.14f, sel ? glm::vec3(1.0f, 0.45f, 0.2f) : col);
                continue;
            }

            if (isLight)
            {
                if (sel)
                    AppendWireBox(lines, e.origin, halfSz, glm::vec3(1.0f, 0.45f, 0.2f));
                continue;
            }

            bool drewModel = false;
            if (e.className == "env_model" || e.className == "env_model_animated")
            {
                if (auto it = e.keyvalues.find("model"); it != e.keyvalues.end())
                {
                    if (const auto* mesh = m_doc->GetModels().GetModel(it->second))
                    {
                        glm::mat4 m = EntityModelMatrix(e);
                        glm::mat3 nm = glm::mat3(glm::transpose(glm::inverse(m)));
                        glm::vec3 mTint = sel ? glm::vec3(1.0f, 0.55f, 0.30f) : glm::vec3(1.0f);
                        float modelLMScale = (e.className == "env_model") ? ParseEntityFloat(e, "lightmap_scale", 16.0f) : 0.0f;

                        for (const auto& prim : mesh->primitives)
                        {
                            std::string lookupName =
                                prim.materialName.empty() ? "" : ("models/" + mesh->modelStem + "/" + prim.materialName);
                            std::string matKey = m_doc->GetMaterials().ResolveMaterialName(lookupName);

                            auto& dst = groupedTris[matKey];
                            for (size_t i = 0; i + 2 < prim.indices.size(); i += 3)
                            {
                                glm::vec3 wp[3];
                                for (int k = 0; k < 3; ++k)
                                {
                                    uint32_t idx = prim.indices[i + k];
                                    wp[k] = glm::vec3(m * glm::vec4(mesh->positions[idx], 1.0f));
                                    dst.push_back({wp[k], glm::normalize(nm * mesh->normals[idx]), mesh->uvs[idx], mTint, 0.0f,
                                                   mesh->uvs[idx] * std::max(1.0f, modelLMScale) * 2.0f, modelLMScale});
                                }
                                if (sel || m_renderMode == RenderMode3D::Wireframe)
                                {
                                    glm::vec3 wcol = sel ? glm::vec3(1.0f, 0.65f, 0.15f) : glm::vec3(0.45f, 0.75f, 1.0f);
                                    lines.push_back({wp[0], glm::vec3(0), {0, 0}, wcol});
                                    lines.push_back({wp[1], glm::vec3(0), {0, 0}, wcol});
                                    lines.push_back({wp[1], glm::vec3(0), {0, 0}, wcol});
                                    lines.push_back({wp[2], glm::vec3(0), {0, 0}, wcol});
                                    lines.push_back({wp[2], glm::vec3(0), {0, 0}, wcol});
                                    lines.push_back({wp[0], glm::vec3(0), {0, 0}, wcol});
                                }
                            }
                        }
                        drewModel = true;
                    }
                }
            }

            if (!drewModel)
            {
                AppendSolidBox(entSolids, e.origin, halfSz, sel ? glm::vec3(1.0f, 0.45f, 0.2f) : col);
                AppendWireBox(lines, e.origin, halfSz + (sel ? 0.02f : 0.0f), sel ? glm::vec3(1.0f, 0.9f, 0.2f) : glm::vec3(0.08f));
            }
        }

        auto findEntOrigin = [&](const std::string& name, glm::vec3& outOrigin) -> bool
        {
            if (name.empty())
                return false;
            for (const auto& other : m_doc->GetMap().entities)
            {
                auto it = other.keyvalues.find("targetname");
                if (it != other.keyvalues.end() && it->second == name)
                {
                    outOrigin = other.origin;
                    return true;
                }
            }
            return false;
        };
        for (const auto& e : m_doc->GetMap().entities)
        {
            if (!m_doc->IsEntityVisible(e))
                continue;
            auto drawLink = [&](const std::string& key, const glm::vec3& lcol)
            {
                auto it = e.keyvalues.find(key);
                glm::vec3 dst;
                if (it != e.keyvalues.end() && findEntOrigin(it->second, dst))
                {
                    lines.push_back({e.origin, glm::vec3(0.0f), glm::vec2(0.0f), lcol});
                    lines.push_back({dst, glm::vec3(0.0f), glm::vec2(0.0f), lcol});
                }
            };
            drawLink("LightningEnd", glm::vec3(0.85f, 0.35f, 1.0f));
            drawLink("CableEnd", glm::vec3(0.6f, 0.7f, 0.85f));
            drawLink("camera", glm::vec3(0.35f, 0.85f, 1.0f));
            drawLink("parentname", glm::vec3(0.4f, 0.9f, 0.5f));
        }

        if (m_doc->GetActiveTool() == EditorTool::VertexEdit)
        {
            for (const auto& rs : m_doc->GetRenderSolids())
            {
                if (!selSolids.count(rs.id) && !(rs.entityId != 0 && selEnts.count(rs.entityId) > 0))
                    continue;
                for (const auto& face : rs.faces)
                {
                    for (const auto& v : face.vertices)
                    {
                        bool activeV = (m_drag == Drag3D::DragVertex && glm::length(v - m_vtxOrigPos) < 1e-3f);
                        AppendSolidBox(entSolids, v, 0.055f, activeV ? glm::vec3(1.0f, 0.5f, 0.1f) : glm::vec3(1.0f));
                    }
                }
            }
        }

        if (((m_doc->GetActiveTool() == EditorTool::FaceEdit && m_doc->IsDispSculptActive()) ||
             m_doc->GetActiveTool() == EditorTool::Sprinkle) &&
            m_dispHasHover)
        {
            float r = (m_doc->GetActiveTool() == EditorTool::Sprinkle) ? m_doc->GetSprinkleRadius() : m_doc->GetDispBrushRadius();
            glm::vec3 rn = glm::normalize(m_dispHoverNormal);
            glm::vec3 rRef = (std::abs(rn.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
            glm::vec3 ru = glm::normalize(glm::cross(rRef, rn));
            glm::vec3 rv = glm::cross(rn, ru);
            glm::vec3 c = m_dispHoverPos + rn * 0.03f;
            for (int i = 0; i < 24; ++i)
            {
                float a0 = 2.0f * 3.14159265f * i / 24.0f;
                float a1 = 2.0f * 3.14159265f * (i + 1) / 24.0f;
                lines.push_back({c + (ru * std::cos(a0) + rv * std::sin(a0)) * r, glm::vec3(0), {0, 0}, glm::vec3(0.25f, 1.0f, 0.45f)});
                lines.push_back({c + (ru * std::cos(a1) + rv * std::sin(a1)) * r, glm::vec3(0), {0, 0}, glm::vec3(0.25f, 1.0f, 0.45f)});
            }
        }

        if (m_doc->HasPolygonPoints())
        {
            const auto& pts = m_doc->GetPolygonPoints();
            glm::vec3 pcol(0.45f, 0.95f, 0.65f);
            for (size_t i = 0; i < pts.size(); ++i)
            {
                AppendSolidBox(entSolids, pts[i], 0.06f, glm::vec3(1.0f));
                if (i + 1 < pts.size())
                {
                    lines.push_back({pts[i], glm::vec3(0), {0, 0}, pcol});
                    lines.push_back({pts[i + 1], glm::vec3(0), {0, 0}, pcol});
                }
            }
            if (pts.size() >= 3)
            {
                lines.push_back({pts.back(), glm::vec3(0), {0, 0}, glm::vec3(1.0f, 0.85f, 0.25f)});
                lines.push_back({pts.front(), glm::vec3(0), {0, 0}, glm::vec3(1.0f, 0.85f, 0.25f)});
            }
        }

        for (const auto& c : m_doc->GetCordons())
        {
            glm::vec3 mn = c.mins, mx = c.maxs;
            glm::vec3 p[8] = {{mn.x, mn.y, mn.z}, {mx.x, mn.y, mn.z}, {mx.x, mx.y, mn.z}, {mn.x, mx.y, mn.z},
                              {mn.x, mn.y, mx.z}, {mx.x, mn.y, mx.z}, {mx.x, mx.y, mx.z}, {mn.x, mx.y, mx.z}};
            const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
            const bool sel = c.id == m_doc->GetSelectedCordonId();
            glm::vec3 col = sel ? glm::vec3(1.0f, 0.55f, 0.1f) : (c.active ? glm::vec3(0.9f, 0.45f, 0.1f) : glm::vec3(0.35f));
            for (const auto& ed : edges)
            {
                lines.push_back({p[ed[0]], glm::vec3(0.0f), glm::vec2(0.0f), col});
                lines.push_back({p[ed[1]], glm::vec3(0.0f), glm::vec2(0.0f), col});
            }
        }

        if (m_doc->HasPendingBox())
        {
            glm::vec3 mn = m_doc->GetPendingBoxMin(), mx = m_doc->GetPendingBoxMax();
            glm::vec3 col(1.0f, 0.8f, 0.2f);
            BrushPrimitive prim = m_doc->GetActivePrimitive();
            int sides = m_doc->GetPrimitiveSides();

            if (prim == BrushPrimitive::Arch || prim == BrushPrimitive::Torus)
            {
                glm::vec3 p[8] = {{mn.x, mn.y, mn.z}, {mx.x, mn.y, mn.z}, {mx.x, mx.y, mn.z}, {mn.x, mx.y, mn.z},
                                  {mn.x, mn.y, mx.z}, {mx.x, mn.y, mx.z}, {mx.x, mx.y, mx.z}, {mn.x, mx.y, mx.z}};
                const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
                for (const auto& ed : edges)
                {
                    lines.push_back({p[ed[0]], glm::vec3(0.0f), glm::vec2(0.0f), col});
                    lines.push_back({p[ed[1]], glm::vec3(0.0f), glm::vec2(0.0f), col});
                }
            }
            else
            {
                MapFormat::MapSolid previewSolid;
                switch (prim)
                {
                case BrushPrimitive::Block:
                    previewSolid = MakeBoxSolid(0, mn, mx, "");
                    break;
                case BrushPrimitive::Cylinder:
                    previewSolid = MakeCylinderSolid(0, mn, mx, sides, "");
                    break;
                case BrushPrimitive::Wedge:
                    previewSolid = MakeWedgeSolid(0, mn, mx, "");
                    break;
                case BrushPrimitive::Spike:
                    previewSolid = MakeSpikeSolid(0, mn, mx, sides, "");
                    break;
                case BrushPrimitive::Sphere:
                    previewSolid = MakeSphereSolid(0, mn, mx, sides, "");
                    break;
                default:
                    break;
                }
                for (const auto& face : previewSolid.faces)
                {
                    const auto& verts = face.vertices;
                    for (size_t i = 0; i < verts.size(); ++i)
                    {
                        const glm::vec3& a = verts[i];
                        const glm::vec3& b = verts[(i + 1) % verts.size()];
                        lines.push_back({a, glm::vec3(0.0f), glm::vec2(0.0f), col});
                        lines.push_back({b, glm::vec3(0.0f), glm::vec2(0.0f), col});
                    }
                }
            }
        }

        if (m_doc->GetActiveTool() == EditorTool::Clip && m_doc->HasClipLine())
        {
            glm::vec3 p0 = m_doc->GetClipPoint0(), p1 = m_doc->GetClipPoint1(), n = m_doc->GetClipNormal();
            glm::vec3 c = (p0 + p1) * 0.5f;
            glm::vec3 ref = (std::abs(n.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
            glm::vec3 u = glm::normalize(glm::cross(ref, n)) * 6.0f;
            glm::vec3 v = glm::normalize(glm::cross(n, u)) * 6.0f;
            glm::vec3 col(1.0f, 0.25f, 0.2f);
            overlays.push_back({c - u - v, n, {0, 0}, col});
            overlays.push_back({c + u - v, n, {0, 0}, col});
            overlays.push_back({c + u + v, n, {0, 0}, col});
            overlays.push_back({c - u - v, n, {0, 0}, col});
            overlays.push_back({c + u + v, n, {0, 0}, col});
            overlays.push_back({c - u + v, n, {0, 0}, col});
            AppendWireBox(lines, p0, 0.08f, glm::vec3(1.0f));
            AppendWireBox(lines, p1, 0.08f, glm::vec3(1.0f));
            lines.push_back({p0, glm::vec3(0.0f), glm::vec2(0.0f), col});
            lines.push_back({p1, glm::vec3(0.0f), glm::vec2(0.0f), col});
        }

        std::vector<PreviewVertex> tris;
        m_triBatches.clear();
        for (const auto& [mat, verts] : groupedTris)
        {
            m_triBatches.push_back({mat, static_cast<GLint>(tris.size()), static_cast<GLsizei>(verts.size())});
            tris.insert(tris.end(), verts.begin(), verts.end());
        }
        glBindBuffer(GL_ARRAY_BUFFER, m_triVbo);
        glBufferData(GL_ARRAY_BUFFER, tris.size() * sizeof(PreviewVertex), tris.data(), GL_DYNAMIC_DRAW);

        std::vector<PreviewVertex> dispBlendTris;
        m_dispBlendBatches.clear();
        for (const auto& [mat, verts] : groupedDispBlend)
        {
            m_dispBlendBatches.push_back({mat, static_cast<GLint>(dispBlendTris.size()), static_cast<GLsizei>(verts.size())});
            dispBlendTris.insert(dispBlendTris.end(), verts.begin(), verts.end());
        }
        glBindBuffer(GL_ARRAY_BUFFER, m_dispBlendVbo);
        glBufferData(GL_ARRAY_BUFFER, dispBlendTris.size() * sizeof(PreviewVertex), dispBlendTris.data(), GL_DYNAMIC_DRAW);

        m_entSolidCount = static_cast<GLsizei>(entSolids.size());
        glBindBuffer(GL_ARRAY_BUFFER, m_entSolidVbo);
        glBufferData(GL_ARRAY_BUFFER, entSolids.size() * sizeof(PreviewVertex), entSolids.data(), GL_DYNAMIC_DRAW);

        m_lineCount = static_cast<GLsizei>(lines.size());
        glBindBuffer(GL_ARRAY_BUFFER, m_lineVbo);
        glBufferData(GL_ARRAY_BUFFER, lines.size() * sizeof(PreviewVertex), lines.data(), GL_DYNAMIC_DRAW);

        m_overlayCount = static_cast<GLsizei>(overlays.size());
        glBindBuffer(GL_ARRAY_BUFFER, m_overlayVbo);
        glBufferData(GL_ARRAY_BUFFER, overlays.size() * sizeof(PreviewVertex), overlays.data(), GL_DYNAMIC_DRAW);
    }
} // namespace Editor
