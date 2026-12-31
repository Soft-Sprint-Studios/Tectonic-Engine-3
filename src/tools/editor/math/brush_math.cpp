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
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{
    namespace BrushMathDetail
    {
        std::vector<glm::dvec3> ClipPolygonHalfSpace(const std::vector<glm::dvec3>& poly, const glm::dvec3& n, double d)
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
                poly = ClipPolygonHalfSpace(poly, glm::normalize(glm::dvec3(other.normal)), static_cast<double>(other.distance));
                if (poly.size() < 3)
                    return {};
            }

            std::vector<glm::vec3> out;
            out.reserve(poly.size());
            for (const auto& p : poly)
                out.push_back(glm::vec3(p));
            return out;
        }

        void RecomputePlane(MapFormat::MapFace& f)
        {
            if (f.vertices.size() < 3)
                return;
            glm::vec3 n(0.0f);
            for (size_t i = 0; i < f.vertices.size(); ++i)
            {
                const glm::vec3& cur = f.vertices[i];
                const glm::vec3& nxt = f.vertices[(i + 1) % f.vertices.size()];
                n.x += (cur.y - nxt.y) * (cur.z + nxt.z);
                n.y += (cur.z - nxt.z) * (cur.x + nxt.x);
                n.z += (cur.x - nxt.x) * (cur.y + nxt.y);
            }
            if (glm::length(n) > 1e-6f)
            {
                f.normal = glm::normalize(n);
                f.distance = glm::dot(f.normal, f.vertices[0]);
            }
        }

        void DefaultUVAxes(const glm::vec3& n, glm::vec3& outU, glm::vec3& outV)
        {
            glm::vec3 an = glm::abs(n);
            if (an.y >= an.x && an.y >= an.z)
            {
                outU = {1, 0, 0};
                outV = {0, 0, 1};
            }
            else if (an.x >= an.y && an.x >= an.z)
            {
                outU = {0, 0, (n.x > 0) ? -1.0f : 1.0f};
                outV = {0, 1, 0};
            }
            else
            {
                outU = {(n.z > 0) ? 1.0f : -1.0f, 0, 0};
                outV = {0, 1, 0};
            }
        }

        MapFormat::MapFace MakeFace(std::vector<glm::vec3> verts, const std::string& mat)
        {
            MapFormat::MapFace f;
            f.material = mat;
            f.scale = glm::vec2(2.0f, 2.0f);
            f.lightmapScale = 16.0f;
            f.vertices = std::move(verts);
            RecomputePlane(f);
            DefaultUVAxes(f.normal, f.uAxis, f.vAxis);
            return f;
        }

        std::vector<glm::vec3> DedupeAndSortCCW(const std::vector<glm::dvec3>& pts, const glm::dvec3& n)
        {
            std::vector<glm::dvec3> uniq;
            for (const auto& p : pts)
            {
                bool found = false;
                for (const auto& q : uniq)
                {
                    if (glm::length(p - q) < 1e-4)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                    uniq.push_back(p);
            }
            if (uniq.size() < 3)
                return {};

            glm::dvec3 center(0.0);
            for (const auto& p : uniq)
                center += p;
            center /= static_cast<double>(uniq.size());

            glm::dvec3 ref = glm::normalize(uniq[0] - center);
            glm::dvec3 bitan = glm::normalize(glm::cross(n, ref));

            std::sort(uniq.begin(), uniq.end(),
                      [&](const glm::dvec3& a, const glm::dvec3& b)
                      {
                          glm::dvec3 da = a - center, db = b - center;
                          return std::atan2(glm::dot(da, bitan), glm::dot(da, ref)) < std::atan2(glm::dot(db, bitan), glm::dot(db, ref));
                      });

            std::vector<glm::vec3> out;
            out.reserve(uniq.size());
            for (const auto& p : uniq)
                out.push_back(glm::vec3(p));
            return out;
        }
    } // namespace BrushMathDetail

    using namespace BrushMathDetail;

    float SnapValue(float v, float gridStep)
    {
        if (gridStep <= 0.0f)
            return v;
        return std::round(v / gridStep) * gridStep;
    }

    glm::vec3 SnapVec3(const glm::vec3& v, float gridStep)
    {
        return glm::vec3(SnapValue(v.x, gridStep), SnapValue(v.y, gridStep), SnapValue(v.z, gridStep));
    }

    glm::vec2 ComputeFaceUV(const glm::vec3& pos, const MapFormat::MapFace& face)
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

    RenderSolid BuildRenderSolid(const MapFormat::MapSolid& solid, uint32_t entityId)
    {
        RenderSolid rs;
        rs.id = solid.id;
        rs.entityId = entityId;
        rs.mins = glm::vec3(1e10f);
        rs.maxs = glm::vec3(-1e10f);

        for (size_t i = 0; i < solid.faces.size(); ++i)
        {
            const auto& f = solid.faces[i];
            std::vector<glm::vec3> verts = (f.vertices.size() >= 3) ? f.vertices : BuildWindingFromPlanes(solid, i);
            if (verts.size() < 3)
                continue;

            if (f.hasDisplacement && verts.size() == 4)
            {
                int sz = (1 << std::clamp(f.displacement.power, 1, 5)) + 1;
                glm::vec3 n = glm::normalize(f.normal);
                std::vector<glm::vec3> grid(static_cast<size_t>(sz) * sz);
                for (int y = 0; y < sz; ++y)
                {
                    float v = static_cast<float>(y) / static_cast<float>(sz - 1);
                    for (int x = 0; x < sz; ++x)
                    {
                        float u = static_cast<float>(x) / static_cast<float>(sz - 1);
                        size_t gi = static_cast<size_t>(y) * sz + x;
                        float dist = (gi < f.displacement.distances.size()) ? f.displacement.distances[gi] : 0.0f;
                        glm::vec3 p = glm::mix(glm::mix(verts[0], verts[1], u), glm::mix(verts[3], verts[2], u), v) + n * dist;
                        grid[gi] = p;
                        rs.mins = glm::min(rs.mins, p);
                        rs.maxs = glm::max(rs.maxs, p);
                    }
                }
                for (int y = 0; y < sz - 1; ++y)
                {
                    for (int x = 0; x < sz - 1; ++x)
                    {
                        size_t i0 = static_cast<size_t>(y) * sz + x;
                        size_t i1 = i0 + 1;
                        size_t i2 = static_cast<size_t>(y + 1) * sz + x + 1;
                        size_t i3 = static_cast<size_t>(y + 1) * sz + x;
                        glm::vec3 p0 = grid[i0], p1 = grid[i1], p2 = grid[i2], p3 = grid[i3];
                        auto ga = [&](size_t idx) { return (idx < f.displacement.alphas.size()) ? f.displacement.alphas[idx] : 0.0f; };

                        RenderFace rf;
                        rf.material = f.material;
                        rf.material2 = f.displacement.material2;
                        rf.sourceFaceIndex = i;
                        rf.lightmapScale = f.lightmapScale;
                        rf.isDisplacement = true;
                        glm::vec3 qn = glm::cross(p1 - p0, p2 - p0);
                        rf.normal = (glm::length(qn) > 1e-6f) ? glm::normalize(qn) : n;
                        rf.vertices = {p0, p1, p2, p3};
                        rf.uvs = {ComputeFaceUV(p0, f), ComputeFaceUV(p1, f), ComputeFaceUV(p2, f), ComputeFaceUV(p3, f)};
                        rf.alphas = {ga(i0), ga(i1), ga(i2), ga(i3)};
                        rs.faces.push_back(std::move(rf));
                    }
                }
                continue;
            }

            RenderFace rf;
            rf.normal = glm::normalize(f.normal);
            rf.material = f.material;
            rf.sourceFaceIndex = i;
            rf.lightmapScale = f.lightmapScale;
            rf.vertices.reserve(verts.size());
            rf.uvs.reserve(verts.size());
            for (const auto& v : verts)
            {
                rf.vertices.push_back(v);
                rf.uvs.push_back(ComputeFaceUV(v, f));
                rs.mins = glm::min(rs.mins, v);
                rs.maxs = glm::max(rs.maxs, v);
            }
            rs.faces.push_back(std::move(rf));
        }

        if (rs.faces.empty())
        {
            rs.mins = glm::vec3(0.0f);
            rs.maxs = glm::vec3(0.0f);
        }
        return rs;
    }

    void TranslateSolid(MapFormat::MapSolid& solid, const glm::vec3& delta)
    {
        for (size_t i = 0; i < solid.faces.size(); ++i)
        {
            auto& f = solid.faces[i];
            if (f.vertices.size() < 3)
                f.vertices = BuildWindingFromPlanes(solid, i);
            for (auto& v : f.vertices)
                v += delta;
            f.distance += glm::dot(f.normal, delta);
        }
    }

    void ResizeSolid(MapFormat::MapSolid& solid, const glm::vec3& oldMin, const glm::vec3& oldMax, const glm::vec3& newMin,
                     const glm::vec3& newMax)
    {
        glm::vec3 oldSize = oldMax - oldMin;
        glm::vec3 newSize = newMax - newMin;

        for (size_t i = 0; i < solid.faces.size(); ++i)
        {
            auto& f = solid.faces[i];
            if (f.vertices.size() < 3)
                f.vertices = BuildWindingFromPlanes(solid, i);
            for (auto& v : f.vertices)
            {
                for (int axis = 0; axis < 3; ++axis)
                {
                    if (std::abs(oldSize[axis]) > 1e-5f)
                    {
                        float t = (v[axis] - oldMin[axis]) / oldSize[axis];
                        v[axis] = newMin[axis] + t * newSize[axis];
                    }
                    else
                    {
                        v[axis] += (newMin[axis] - oldMin[axis]);
                    }
                }
            }
            RecomputePlane(f);
        }
    }

    void RotateSolid(MapFormat::MapSolid& solid, const glm::vec3& center, int axis, float angleRad)
    {
        glm::vec3 ax(0.0f);
        ax[std::clamp(axis, 0, 2)] = 1.0f;
        glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angleRad, ax);
        for (size_t i = 0; i < solid.faces.size(); ++i)
        {
            auto& f = solid.faces[i];
            if (f.vertices.size() < 3)
                f.vertices = BuildWindingFromPlanes(solid, i);
            for (auto& v : f.vertices)
                v = center + glm::vec3(rot * glm::vec4(v - center, 0.0f));
            f.uAxis = glm::vec3(rot * glm::vec4(f.uAxis, 0.0f));
            f.vAxis = glm::vec3(rot * glm::vec4(f.vAxis, 0.0f));
            RecomputePlane(f);
        }
    }

    void ScaleSolidFromCenter(MapFormat::MapSolid& solid, const glm::vec3& center, const glm::vec3& scale)
    {
        for (size_t i = 0; i < solid.faces.size(); ++i)
        {
            auto& f = solid.faces[i];
            if (f.vertices.size() < 3)
                f.vertices = BuildWindingFromPlanes(solid, i);
            for (auto& v : f.vertices)
                v = center + (v - center) * scale;
            RecomputePlane(f);
        }
    }

    void RecomputeSolidPlanes(MapFormat::MapSolid& solid)
    {
        for (auto& f : solid.faces)
            RecomputePlane(f);
    }

    void ClipSolidByPlane(const MapFormat::MapSolid& solid, const glm::vec3& planeNormal, float planeDist, const std::string& capMaterial,
                          uint32_t frontId, uint32_t backId, MapFormat::MapSolid* outFront, MapFormat::MapSolid* outBack)
    {
        glm::dvec3 n = glm::normalize(glm::dvec3(planeNormal));
        double d = static_cast<double>(planeDist);

        auto copyTo = [&](MapFormat::MapSolid& dst, uint32_t id)
        {
            dst = solid;
            dst.id = id;
        };

        bool hasFront = false;
        bool hasBack = false;
        auto classify = [&](const glm::vec3& p)
        {
            const double side = glm::dot(n, glm::dvec3(p)) - d;
            if (side > 1e-4)
                hasFront = true;
            if (side < -1e-4)
                hasBack = true;
        };
        for (size_t fi = 0; fi < solid.faces.size(); ++fi)
        {
            const auto& f = solid.faces[fi];
            if (!f.vertices.empty())
            {
                for (const auto& v : f.vertices)
                    classify(v);
            }
            else
            {
                const auto poly = BuildWindingFromPlanes(solid, fi);
                for (const auto& v : poly)
                    classify(v);
            }
        }
        if (!hasFront || !hasBack)
        {
            if (hasFront && outFront)
                copyTo(*outFront, frontId);
            if (hasBack && outBack)
                copyTo(*outBack, backId);
            return;
        }

        MapFormat::MapSolid frontSolid, backSolid;
        frontSolid.id = frontId;
        frontSolid.visgroupId = solid.visgroupId;
        frontSolid.groupId = solid.groupId;
        backSolid.id = backId;
        backSolid.visgroupId = solid.visgroupId;
        backSolid.groupId = solid.groupId;

        std::vector<glm::dvec3> capPts;

        for (size_t fi = 0; fi < solid.faces.size(); ++fi)
        {
            const auto& f = solid.faces[fi];
            std::vector<glm::vec3> raw = (f.vertices.size() >= 3) ? f.vertices : BuildWindingFromPlanes(solid, fi);
            if (raw.size() < 3)
                continue;

            std::vector<glm::dvec3> poly;
            poly.reserve(raw.size());
            for (const auto& v : raw)
                poly.push_back(glm::dvec3(v));

            auto fPoly = ClipPolygonHalfSpace(poly, -n, -d);
            auto bPoly = ClipPolygonHalfSpace(poly, n, d);

            for (const auto& p : fPoly)
                if (std::abs(glm::dot(n, p) - d) < 1e-3)
                    capPts.push_back(p);

            if (fPoly.size() >= 3)
            {
                MapFormat::MapFace nf = f;
                nf.vertices.clear();
                for (const auto& p : fPoly)
                    nf.vertices.push_back(glm::vec3(p));
                RecomputePlane(nf);
                frontSolid.faces.push_back(std::move(nf));
            }
            if (bPoly.size() >= 3)
            {
                MapFormat::MapFace nb = f;
                nb.vertices.clear();
                for (const auto& p : bPoly)
                    nb.vertices.push_back(glm::vec3(p));
                RecomputePlane(nb);
                backSolid.faces.push_back(std::move(nb));
            }
        }

        if (capPts.size() >= 3)
        {
            auto frontCap = DedupeAndSortCCW(capPts, -n);
            if (frontCap.size() >= 3 && frontSolid.faces.size() >= 3)
                frontSolid.faces.push_back(MakeFace(std::move(frontCap), capMaterial));

            auto backCap = DedupeAndSortCCW(capPts, n);
            if (backCap.size() >= 3 && backSolid.faces.size() >= 3)
                backSolid.faces.push_back(MakeFace(std::move(backCap), capMaterial));
        }

        if (outFront && frontSolid.faces.size() >= 4)
            *outFront = std::move(frontSolid);
        if (outBack && backSolid.faces.size() >= 4)
            *outBack = std::move(backSolid);
    }

    bool CarveSolids(uint32_t& nextId, const MapFormat::MapSolid& target, const MapFormat::MapSolid& cutter,
                     std::vector<MapFormat::MapSolid>& outPieces)
    {
        outPieces.clear();
        if (target.faces.size() < 4 || cutter.faces.size() < 4)
            return false;
        for (const auto& f : target.faces)
            if (f.hasDisplacement)
                return false;
        for (const auto& f : cutter.faces)
            if (f.hasDisplacement || glm::length(f.normal) < 1e-6f)
                return false;

        auto collectVertices = [](const MapFormat::MapSolid& s, std::vector<glm::dvec3>& out)
        {
            out.clear();
            for (size_t i = 0; i < s.faces.size(); ++i)
            {
                const auto& f = s.faces[i];
                if (f.vertices.size() >= 3)
                {
                    for (const auto& v : f.vertices)
                        out.push_back(glm::dvec3(v));
                }
                else
                {
                    const auto poly = BrushMathDetail::BuildWindingFromPlanes(s, i);
                    for (const auto& v : poly)
                        out.push_back(glm::dvec3(v));
                }
            }
        };
        std::vector<glm::dvec3> targetVerts, cutterVerts;
        collectVertices(target, targetVerts);
        collectVertices(cutter, cutterVerts);
        if (targetVerts.empty() || cutterVerts.empty())
            return false;

        auto separatedBy = [](const std::vector<MapFormat::MapFace>& planes, const std::vector<glm::dvec3>& verts)
        {
            for (const auto& f : planes)
            {
                if (glm::length(f.normal) < 1e-6f)
                    continue;
                const glm::dvec3 n = glm::normalize(glm::dvec3(f.normal));
                const double d = static_cast<double>(f.distance);
                bool allFront = true;
                for (const auto& v : verts)
                {
                    if (glm::dot(n, v) - d <= 1e-4)
                    {
                        allFront = false;
                        break;
                    }
                }
                if (allFront)
                    return true;
            }
            return false;
        };
        if (separatedBy(cutter.faces, targetVerts) || separatedBy(target.faces, cutterVerts))
            return false;

        std::vector<MapFormat::MapSolid> remaining;
        remaining.push_back(target);
        bool anySplit = false;
        for (const auto& cf : cutter.faces)
        {
            std::vector<MapFormat::MapSolid> next;
            for (const auto& fragment : remaining)
            {
                MapFormat::MapSolid front, back;
                ClipSolidByPlane(fragment, cf.normal, cf.distance, cf.material, nextId++, nextId++, &front, &back);
                const bool hasFront = !front.faces.empty();
                const bool hasBack = !back.faces.empty();
                if (hasFront && hasBack)
                    anySplit = true;
                if (hasFront)
                    outPieces.push_back(std::move(front));
                if (hasBack)
                    next.push_back(std::move(back));
            }
            remaining = std::move(next);
            if (remaining.empty())
                break;
        }

        if (!anySplit && !outPieces.empty())
            return false;
        return true;
    }

    bool RayTriangle(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, float& outT)
    {
        constexpr float EPS = 1e-6f;
        glm::vec3 e1 = v1 - v0;
        glm::vec3 e2 = v2 - v0;
        glm::vec3 h = glm::cross(rd, e2);
        float a = glm::dot(e1, h);
        if (a < EPS)
            return false;
        float f = 1.0f / a;
        glm::vec3 s = ro - v0;
        float u = f * glm::dot(s, h);
        if (u < 0.0f || u > 1.0f)
            return false;
        glm::vec3 q = glm::cross(s, e1);
        float v = f * glm::dot(rd, q);
        if (v < 0.0f || u + v > 1.0f)
            return false;
        float t = f * glm::dot(e2, q);
        if (t > 0.001f)
        {
            outT = t;
            return true;
        }
        return false;
    }

    bool RayBox(const glm::vec3& ro, const glm::vec3& rd, const glm::vec3& bMin, const glm::vec3& bMax, float& outT)
    {
        float tMin = 0.0f, tMax = 1e10f;
        for (int i = 0; i < 3; ++i)
        {
            if (std::abs(rd[i]) < 1e-7f)
            {
                if (ro[i] < bMin[i] || ro[i] > bMax[i])
                    return false;
            }
            else
            {
                float inv = 1.0f / rd[i];
                float t1 = (bMin[i] - ro[i]) * inv;
                float t2 = (bMax[i] - ro[i]) * inv;
                if (t1 > t2)
                    std::swap(t1, t2);
                tMin = std::max(tMin, t1);
                tMax = std::min(tMax, t2);
                if (tMin > tMax)
                    return false;
            }
        }
        outT = tMin;
        return true;
    }

} // namespace Editor
