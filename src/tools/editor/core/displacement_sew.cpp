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
#include "displacement_sew.h"
#include <algorithm>
#include <set>
#include <utility>

namespace Editor
{
    namespace
    {
        struct EdgeVert
        {
            size_t gridIndex = 0;
            glm::vec3 base{0.0f};
        };

        EdgeVert EdgeVertex(const MapFormat::MapFace& f, int edge, int step, int sz)
        {
            const auto& v = f.vertices;
            float t = static_cast<float>(step) / static_cast<float>(sz - 1);
            switch (edge)
            {
            case 0:
                return {static_cast<size_t>(step), glm::mix(v[0], v[1], t)};
            case 1:
                return {static_cast<size_t>(step * sz + (sz - 1)), glm::mix(v[1], v[2], t)};
            case 2:
                return {static_cast<size_t>((sz - 1) * sz + (sz - 1 - step)), glm::mix(v[2], v[3], t)};
            default:
                return {static_cast<size_t>((sz - 1 - step) * sz), glm::mix(v[3], v[0], t)};
            }
        }
    } // namespace

    SewResult SewDisplacementFaces(std::vector<MapFormat::MapFace*> faces)
    {
        SewResult result;
        std::set<std::pair<MapFormat::MapFace*, int>> usedEdges;

        for (size_t i = 0; i < faces.size(); ++i)
        {
            for (size_t j = i + 1; j < faces.size(); ++j)
            {
                MapFormat::MapFace* a = faces[i];
                MapFormat::MapFace* b = faces[j];
                if (!a || !b || !a->hasDisplacement || !b->hasDisplacement)
                    continue;
                if (a->vertices.size() != 4 || b->vertices.size() != 4)
                    continue;
                if (a->displacement.power != b->displacement.power)
                    continue;

                int sz = (1 << std::clamp(a->displacement.power, 1, 5)) + 1;
                size_t total = static_cast<size_t>(sz) * static_cast<size_t>(sz);
                if (a->displacement.distances.size() < total || b->displacement.distances.size() < total)
                    continue;

                glm::vec3 na = glm::normalize(a->normal);
                glm::vec3 nb = glm::normalize(b->normal);

                for (int ea = 0; ea < 4; ++ea)
                {
                    if (usedEdges.count({a, ea}) > 0)
                        continue;
                    glm::vec3 a0 = a->vertices[ea];
                    glm::vec3 a1 = a->vertices[(ea + 1) % 4];

                    int bestEb = -1;
                    bool bestReversed = false;
                    float bestDist = 1e30f;
                    for (int eb = 0; eb < 4; ++eb)
                    {
                        if (usedEdges.count({b, eb}) > 0)
                            continue;
                        glm::vec3 b0 = b->vertices[eb];
                        glm::vec3 b1 = b->vertices[(eb + 1) % 4];
                        float directDist = std::max(glm::distance(a0, b0), glm::distance(a1, b1));
                        float revDist = std::max(glm::distance(a0, b1), glm::distance(a1, b0));
                        bool reversed = revDist < directDist;
                        float d = std::min(directDist, revDist);
                        if (d > 0.05f)
                            continue;
                        if (d < bestDist)
                        {
                            bestDist = d;
                            bestEb = eb;
                            bestReversed = reversed;
                        }
                    }
                    if (bestEb < 0)
                        continue;

                    int eb = bestEb;
                    bool reversed = bestReversed;
                    bool parallel = std::abs(glm::dot(na, nb)) > 0.999f;
                    for (int step = 0; step < sz; ++step)
                    {
                        int stepB = reversed ? (sz - 1 - step) : step;
                        EdgeVert va = EdgeVertex(*a, ea, step, sz);
                        EdgeVert vb = EdgeVertex(*b, eb, stepB, sz);

                        if (parallel)
                        {
                            glm::vec3 pa = va.base + na * a->displacement.distances[va.gridIndex];
                            glm::vec3 pb = vb.base + nb * b->displacement.distances[vb.gridIndex];
                            glm::vec3 target = (pa + pb) * 0.5f;
                            a->displacement.distances[va.gridIndex] = glm::dot(target - va.base, na);
                            b->displacement.distances[vb.gridIndex] = glm::dot(target - vb.base, nb);
                        }
                        else
                        {
                            a->displacement.distances[va.gridIndex] = 0.0f;
                            b->displacement.distances[vb.gridIndex] = 0.0f;
                        }
                    }

                    usedEdges.insert({a, ea});
                    usedEdges.insert({b, eb});
                    ++result.seams;
                }
            }
        }
        return result;
    }
} // namespace Editor
