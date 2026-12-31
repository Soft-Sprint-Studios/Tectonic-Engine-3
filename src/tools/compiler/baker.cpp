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
#include "baker.h"
#include "baker_vulkan.h"
#include <OpenImageDenoise/oidn.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <glm/gtc/packing.hpp>

namespace Compiler
{
    namespace
    {
        glm::vec3 ParseVec3(const std::unordered_map<std::string, std::string>& kv, const std::string& key, const glm::vec3& def)
        {
            auto it = kv.find(key);
            if (it == kv.end())
                return def;
            glm::vec3 v = def;
            std::stringstream ss(it->second);
            ss >> v.x >> v.y >> v.z;
            return v;
        }

        float ParseFloat(const std::unordered_map<std::string, std::string>& kv, const std::string& key, float def)
        {
            auto it = kv.find(key);
            if (it == kv.end() || it->second.empty())
                return def;
            return std::stof(it->second);
        }

        glm::vec3 ParseLightColor(const std::unordered_map<std::string, std::string>& kv)
        {
            auto it = kv.find("color");
            if (it == kv.end())
                return glm::vec3(1.0f);
            std::stringstream ss(it->second);
            float r = 255.0f, g = 255.0f, b = 255.0f, intensity = 200.0f;
            ss >> r >> g >> b >> intensity;
            return glm::vec3(r, g, b) * (1.0f / 255.0f) * (intensity / 255.0f) * 2.0f;
        }

        std::vector<BakeLight> GatherLights(const BMAP::MapData& map)
        {
            std::vector<BakeLight> lights;
            for (const auto& e : map.entities)
            {
                if (e.className == "light")
                {
                    BakeLight l;
                    l.type = 0;
                    l.position = ParseVec3(e.keyvalues, "origin", glm::vec3(0.0f));
                    l.color = ParseLightColor(e.keyvalues);
                    l.radius = ParseFloat(e.keyvalues, "radius", 15.0f);
                    lights.push_back(l);
                }
                else if (e.className == "light_spot")
                {
                    BakeLight l;
                    l.type = 1;
                    l.position = ParseVec3(e.keyvalues, "origin", glm::vec3(0.0f));
                    l.color = ParseLightColor(e.keyvalues);
                    l.radius = ParseFloat(e.keyvalues, "radius", 30.0f);
                    glm::vec3 ang = ParseVec3(e.keyvalues, "angles", glm::vec3(90.0f, 0.0f, 0.0f));
                    l.direction = ForwardFromAngles(ang);
                    l.innerCos = std::cos(glm::radians(ParseFloat(e.keyvalues, "cone_inner", 30.0f)));
                    l.outerCos = std::cos(glm::radians(ParseFloat(e.keyvalues, "cone_outer", 45.0f)));
                    lights.push_back(l);
                }
                else if (e.className == "light_environment")
                {
                    BakeLight l;
                    l.type = 2;
                    l.color = ParseLightColor(e.keyvalues);
                    glm::vec3 ang = ParseVec3(e.keyvalues, "angles", glm::vec3(45.0f, 45.0f, 0.0f));
                    l.direction = -ForwardFromAngles(ang);
                    lights.push_back(l);
                }
            }
            return lights;
        }

        struct RasterAlbedo
        {
            glm::vec2 uv0{0.0f}, uv1{0.0f}, uv2{0.0f};
            int texIndex = -1;
            glm::vec2 uvB0{0.0f}, uvB1{0.0f}, uvB2{0.0f};
            int texIndex2 = -1;
            float blend0 = 0.0f, blend1 = 0.0f, blend2 = 0.0f;
        };

        void RasterizeTriangle(std::vector<BakeTexelInput>& texels, uint32_t w, uint32_t h, const glm::vec3& p0, const glm::vec3& p1,
                               const glm::vec3& p2, const glm::vec3& n0, const glm::vec3& n1, const glm::vec3& n2, const glm::vec2& uv0,
                               const glm::vec2& uv1, const glm::vec2& uv2, bool liftToSmooth = false,
                               const RasterAlbedo& alb = RasterAlbedo{})
        {
            glm::vec2 a = uv0 * glm::vec2(w, h);
            glm::vec2 b = uv1 * glm::vec2(w, h);
            glm::vec2 c = uv2 * glm::vec2(w, h);

            int minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))) - 1);
            int maxX = std::min(static_cast<int>(w) - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))) + 1);
            int minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))) - 1);
            int maxY = std::min(static_cast<int>(h) - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))) + 1);

            float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (std::abs(area) < 1e-6f)
                return;
            float invArea = 1.0f / area;

            for (int y = minY; y <= maxY; ++y)
            {
                for (int x = minX; x <= maxX; ++x)
                {
                    glm::vec2 p(x + 0.5f, y + 0.5f);
                    float w0 = ((b.x - p.x) * (c.y - p.y) - (b.y - p.y) * (c.x - p.x)) * invArea;
                    float w1 = ((c.x - p.x) * (a.y - p.y) - (c.y - p.y) * (a.x - p.x)) * invArea;
                    float w2 = 1.0f - w0 - w1;

                    constexpr float EPS = -0.05f;
                    if (w0 >= EPS && w1 >= EPS && w2 >= EPS)
                    {
                        float sw0 = std::max(0.0f, w0);
                        float sw1 = std::max(0.0f, w1);
                        float sw2 = std::max(0.0f, w2);
                        float sum = sw0 + sw1 + sw2;
                        if (sum <= 0.0f)
                            continue;
                        sw0 /= sum;
                        sw1 /= sum;
                        sw2 /= sum;

                        size_t idx = static_cast<size_t>(y) * w + x;
                        glm::vec3 wp = p0 * sw0 + p1 * sw1 + p2 * sw2;
                        glm::vec3 wn = glm::normalize(n0 * sw0 + n1 * sw1 + n2 * sw2);

                        if (liftToSmooth)
                        {
                            auto lift = [&wp](const glm::vec3& p, const glm::vec3& n) { return n * -std::min(0.0f, glm::dot(wp - p, n)); };
                            wp += lift(p0, n0) * sw0 + lift(p1, n1) * sw1 + lift(p2, n2) * sw2;
                        }

                        texels[idx].posValid = glm::vec4(wp, 1.0f);
                        texels[idx].normalPad = glm::vec4(wn, 0.0f);
                        texels[idx].uvTex =
                            glm::vec4(alb.uv0 * sw0 + alb.uv1 * sw1 + alb.uv2 * sw2, static_cast<float>(alb.texIndex), 1.0f);
                        texels[idx].uvTex2 = glm::vec4(alb.uvB0 * sw0 + alb.uvB1 * sw1 + alb.uvB2 * sw2, static_cast<float>(alb.texIndex2),
                                                       alb.blend0 * sw0 + alb.blend1 * sw1 + alb.blend2 * sw2);
                    }
                }
            }
        }

        void DilateGutters(uint32_t w, uint32_t h, std::vector<uint8_t>& valid, std::vector<glm::vec4>& color, std::vector<glm::vec4>& dir,
                           int passes)
        {
            std::vector<uint8_t> nextValid = valid;
            std::vector<glm::vec4> nextColor = color;
            std::vector<glm::vec4> nextDir = dir;

            for (int pass = 0; pass < passes; ++pass)
            {
                nextValid = valid;
                nextColor = color;
                nextDir = dir;
                for (uint32_t y = 0; y < h; ++y)
                {
                    for (uint32_t x = 0; x < w; ++x)
                    {
                        size_t idx = static_cast<size_t>(y) * w + x;
                        if (valid[idx])
                            continue;

                        glm::vec4 cSum(0.0f), dSum(0.0f);
                        int count = 0;
                        for (int dy = -1; dy <= 1; ++dy)
                        {
                            for (int dx = -1; dx <= 1; ++dx)
                            {
                                int nx = static_cast<int>(x) + dx;
                                int ny = static_cast<int>(y) + dy;
                                if (nx < 0 || ny < 0 || nx >= static_cast<int>(w) || ny >= static_cast<int>(h))
                                    continue;
                                size_t nIdx = static_cast<size_t>(ny) * w + nx;
                                if (!valid[nIdx])
                                    continue;
                                cSum += color[nIdx];
                                dSum += dir[nIdx];
                                ++count;
                            }
                        }

                        if (count > 0)
                        {
                            float inv = 1.0f / static_cast<float>(count);
                            nextColor[idx] = cSum * inv;
                            nextDir[idx] = dSum * inv;
                            nextValid[idx] = 1;
                        }
                    }
                }
                valid.swap(nextValid);
                color.swap(nextColor);
                dir.swap(nextDir);
            }
        }

        void StitchSeams(const BMAP::MapData& map, const std::vector<bool>& isBrushDC, const std::vector<BakeTexelInput>& texels,
                         uint32_t w, uint32_t h, std::vector<glm::vec4>& color, std::vector<glm::vec4>& dir)
        {
            struct Edge
            {
                glm::vec3 p0, p1, n0, n1;
                glm::vec2 uv0, uv1;
                float minX, maxX;
            };
            std::vector<Edge> edges;
            const glm::vec2 size(static_cast<float>(w), static_cast<float>(h));

            for (size_t di = 0; di < map.drawCalls.size(); ++di)
            {
                const auto& dc = map.drawCalls[di];
                if (isBrushDC[di] || !(dc.flags & BMAP::DC_VISIBLE) || (dc.flags & (BMAP::DC_WATER | BMAP::DC_DISPLACEMENT)))
                    continue;
                for (uint32_t k = 0; k + 2 < dc.indexCount; k += 3)
                {
                    for (uint32_t e = 0; e < 3; ++e)
                    {
                        const auto& a = map.vertices[map.indices[dc.firstIndex + k + e]];
                        const auto& b = map.vertices[map.indices[dc.firstIndex + k + (e + 1) % 3]];
                        edges.push_back({a.position, b.position, a.normal, b.normal, a.lmUV, b.lmUV, std::min(a.position.x, b.position.x),
                                         std::max(a.position.x, b.position.x)});
                    }
                }
            }
            std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) { return a.minX < b.minX; });

            constexpr float TOL = 0.002f;
            std::vector<std::pair<glm::vec2, glm::vec2>> samples;
            for (size_t i = 0; i < edges.size(); ++i)
            {
                const Edge& a = edges[i];
                float len = glm::distance(a.p0, a.p1);
                if (len < TOL)
                    continue;
                glm::vec3 axis = (a.p1 - a.p0) / len;

                for (size_t j = i + 1; j < edges.size() && edges[j].minX <= a.maxX + TOL; ++j)
                {
                    const Edge& b = edges[j];
                    float t0 = glm::dot(b.p0 - a.p0, axis);
                    float t1 = glm::dot(b.p1 - a.p0, axis);
                    if (glm::distance(b.p0, a.p0 + axis * t0) > TOL || glm::distance(b.p1, a.p0 + axis * t1) > TOL)
                        continue;

                    if (std::abs(t1 - t0) < TOL)
                        continue;
                    float lo = std::max(0.0f, std::min(t0, t1));
                    float hi = std::min(len, std::max(t0, t1));
                    if (hi - lo < TOL)
                        continue;

                    auto sameNormal = [&](float t)
                    {
                        glm::vec3 na = glm::normalize(glm::mix(a.n0, a.n1, t / len));
                        glm::vec3 nb = glm::normalize(glm::mix(b.n0, b.n1, (t - t0) / (t1 - t0)));
                        return glm::dot(na, nb) > 0.999f;
                    };
                    if (!sameNormal(lo) || !sameNormal(hi))
                        continue;

                    glm::vec2 a0 = glm::mix(a.uv0, a.uv1, lo / len) * size;
                    glm::vec2 a1 = glm::mix(a.uv0, a.uv1, hi / len) * size;
                    glm::vec2 b0 = glm::mix(b.uv0, b.uv1, (lo - t0) / (t1 - t0)) * size;
                    glm::vec2 b1 = glm::mix(b.uv0, b.uv1, (hi - t0) / (t1 - t0)) * size;
                    if (glm::distance(a0, b0) < 0.01f && glm::distance(a1, b1) < 0.01f)
                        continue;

                    int count = static_cast<int>(std::ceil(std::max(glm::distance(a0, a1), glm::distance(b0, b1)) * 2.0f)) + 1;
                    for (int s = 0; s <= count; ++s)
                    {
                        float f = static_cast<float>(s) / static_cast<float>(count);
                        samples.push_back({glm::mix(a0, a1, f), glm::mix(b0, b1, f)});
                    }
                }
            }

            struct Tap
            {
                size_t idx[4];
                float weight[4];
                float norm;
            };
            auto makeTap = [w, h](const glm::vec2& texel)
            {
                glm::vec2 p = texel - 0.5f;
                glm::vec2 base = glm::floor(p);
                glm::vec2 f = p - base;
                Tap t{};
                for (int c = 0; c < 4; ++c)
                {
                    int x = std::clamp(static_cast<int>(base.x) + (c & 1), 0, static_cast<int>(w) - 1);
                    int y = std::clamp(static_cast<int>(base.y) + (c >> 1), 0, static_cast<int>(h) - 1);
                    t.idx[c] = static_cast<size_t>(y) * w + x;
                    t.weight[c] = ((c & 1) ? f.x : 1.0f - f.x) * ((c >> 1) ? f.y : 1.0f - f.y);
                    t.norm += t.weight[c] * t.weight[c];
                }
                return t;
            };

            std::vector<std::pair<Tap, Tap>> taps;
            taps.reserve(samples.size());
            for (const auto& s : samples)
                taps.push_back({makeTap(s.first), makeTap(s.second)});

            auto relax = [](std::vector<glm::vec4>& img, const Tap& a, const Tap& b)
            {
                glm::vec4 va(0.0f), vb(0.0f);
                for (int c = 0; c < 4; ++c)
                {
                    va += img[a.idx[c]] * a.weight[c];
                    vb += img[b.idx[c]] * b.weight[c];
                }
                glm::vec4 half = (vb - va) * 0.5f;
                for (int c = 0; c < 4; ++c)
                {
                    img[a.idx[c]] += half * (a.weight[c] / a.norm);
                    img[b.idx[c]] -= half * (b.weight[c] / b.norm);
                }
            };

            const std::vector<glm::vec4> oldColor = color;
            const std::vector<glm::vec4> oldDir = dir;

            for (int pass = 0; pass < 32; ++pass)
            {
                for (const auto& t : taps)
                {
                    relax(color, t.first, t.second);
                    relax(dir, t.first, t.second);
                }
            }

            constexpr int FEATHER = 8;
            std::vector<uint8_t> done(color.size(), 0);
            std::vector<glm::vec4> dColor(color.size(), glm::vec4(0.0f));
            std::vector<glm::vec4> dDir(color.size(), glm::vec4(0.0f));
            std::vector<size_t> frontier;
            for (const auto& t : taps)
            {
                for (const Tap* tap : {&t.first, &t.second})
                {
                    for (size_t i : tap->idx)
                    {
                        if (done[i])
                            continue;
                        done[i] = 1;
                        dColor[i] = color[i] - oldColor[i];
                        dDir[i] = dir[i] - oldDir[i];
                        frontier.push_back(i);
                    }
                }
            }

            for (int ring = 1; ring <= FEATHER && !frontier.empty(); ++ring)
            {
                std::vector<size_t> next;
                auto forNeighbors = [w, h](size_t i, auto&& fn)
                {
                    int x = static_cast<int>(i % w);
                    int y = static_cast<int>(i / w);
                    for (int ny = std::max(0, y - 1); ny <= std::min(static_cast<int>(h) - 1, y + 1); ++ny)
                        for (int nx = std::max(0, x - 1); nx <= std::min(static_cast<int>(w) - 1, x + 1); ++nx)
                            fn(static_cast<size_t>(ny) * w + nx);
                };

                for (size_t i : frontier)
                {
                    forNeighbors(i,
                                 [&](size_t n)
                                 {
                                     // Two gutter rings for bicubic filtering
                                     if (done[n] || (ring > 2 && texels[n].posValid.w < 0.5f))
                                         return;
                                     done[n] = 2;
                                     next.push_back(n);
                                 });
                }

                float fade = 1.0f - static_cast<float>(ring) / static_cast<float>(FEATHER + 1);
                for (size_t i : next)
                {
                    float count = 0.0f;
                    forNeighbors(i,
                                 [&](size_t n)
                                 {
                                     if (done[n] != 1)
                                         return;
                                     dColor[i] += dColor[n];
                                     dDir[i] += dDir[n];
                                     count += 1.0f;
                                 });
                    if (count <= 0.0f)
                        continue;
                    dColor[i] /= count;
                    dDir[i] /= count;
                    color[i] += dColor[i] * fade;
                    dir[i] += dDir[i] * fade;
                }
                for (size_t i : next)
                    done[i] = 1;
                frontier.swap(next);
            }

            for (auto& c : color)
                c = glm::max(c, glm::vec4(0.0f));
            std::cout << "Stitched " << taps.size() << " lightmap seam samples.\n";
        }

        bool DenoiseLightmapOIDN(uint32_t w, uint32_t h, std::vector<glm::vec4>& colorLinear, std::vector<glm::vec4>& dirAccum,
                                 const std::vector<glm::vec4>* albedo = nullptr)
        {
            if (w <= 1 && h <= 1)
                return true;

            OIDNDevice device = oidnNewDevice(OIDN_DEVICE_TYPE_DEFAULT);
            const char* errMsg = nullptr;
            if (!device || oidnGetDeviceError(device, &errMsg) != OIDN_ERROR_NONE)
            {
                if (device)
                    oidnReleaseDevice(device);
                device = oidnNewDevice(OIDN_DEVICE_TYPE_CPU);
            }
            if (!device)
            {
                std::cerr << "OIDN: Failed to create device.\n";
                return false;
            }
            oidnCommitDevice(device);
            if (oidnGetDeviceError(device, &errMsg) != OIDN_ERROR_NONE)
            {
                std::cerr << "OIDN device error: " << (errMsg ? errMsg : "unknown") << "\n";
                oidnReleaseDevice(device);
                return false;
            }

            const size_t count = static_cast<size_t>(w) * h;
            const size_t bufBytes = count * 3 * sizeof(float);
            std::vector<float> rgb(count * 3, 0.0f);
            OIDNBuffer buf2 = nullptr;
            OIDNBuffer buf = oidnNewBuffer(device, bufBytes);
            if (!buf)
            {
                std::cerr << "OIDN: Failed to allocate buffer.\n";
                oidnReleaseDevice(device);
                return false;
            }

            for (size_t i = 0; i < count; ++i)
            {
                rgb[i * 3 + 0] = std::max(0.0f, colorLinear[i].r);
                rgb[i * 3 + 1] = std::max(0.0f, colorLinear[i].g);
                rgb[i * 3 + 2] = std::max(0.0f, colorLinear[i].b);
            }
            oidnWriteBuffer(buf, 0, bufBytes, rgb.data());

            OIDNFilter colorFilter = oidnNewFilter(device, "RTLightmap");
            oidnSetFilterImage(colorFilter, "color", buf, OIDN_FORMAT_FLOAT3, w, h, 0, 0, 0);
            oidnSetFilterImage(colorFilter, "output", buf, OIDN_FORMAT_FLOAT3, w, h, 0, 0, 0);
            if (albedo && albedo->size() == count)
            {
                const size_t albBytes = count * 3 * sizeof(float);
                std::vector<float> albRgb(count * 3, 0.0f);
                for (size_t i = 0; i < count; ++i)
                {
                    albRgb[i * 3 + 0] = std::clamp((*albedo)[i].r, 0.0f, 1.0f);
                    albRgb[i * 3 + 1] = std::clamp((*albedo)[i].g, 0.0f, 1.0f);
                    albRgb[i * 3 + 2] = std::clamp((*albedo)[i].b, 0.0f, 1.0f);
                }
                buf2 = oidnNewBuffer(device, albBytes);
                if (buf2)
                {
                    oidnWriteBuffer(buf2, 0, albBytes, albRgb.data());
                    oidnSetFilterImage(colorFilter, "albedo", buf2, OIDN_FORMAT_FLOAT3, w, h, 0, 0, 0);
                }
            }
            oidnSetFilterBool(colorFilter, "directional", false);
            oidnCommitFilter(colorFilter);
            oidnExecuteFilter(colorFilter);
            if (oidnGetDeviceError(device, &errMsg) != OIDN_ERROR_NONE)
            {
                std::cerr << "OIDN color filter error: " << (errMsg ? errMsg : "unknown") << "\n";
                oidnReleaseFilter(colorFilter);
                if (buf2)
                {
                    oidnReleaseBuffer(buf2);
                    buf2 = nullptr;
                }
                oidnReleaseBuffer(buf);
                oidnReleaseDevice(device);
                return false;
            }
            oidnReadBuffer(buf, 0, bufBytes, rgb.data());
            oidnReleaseFilter(colorFilter);
            if (buf2)
            {
                oidnReleaseBuffer(buf2);
                buf2 = nullptr;
            }

            for (size_t i = 0; i < count; ++i)
            {
                colorLinear[i].r = std::max(0.0f, rgb[i * 3 + 0]);
                colorLinear[i].g = std::max(0.0f, rgb[i * 3 + 1]);
                colorLinear[i].b = std::max(0.0f, rgb[i * 3 + 2]);
            }

            for (size_t i = 0; i < count; ++i)
            {
                const glm::vec4& d = dirAccum[i];
                glm::vec3 dv = (d.w > 1e-5f) ? (glm::vec3(d) / d.w) : glm::vec3(0.0f);
                float len = glm::length(dv);
                if (len > 1.0f)
                    dv /= len;
                rgb[i * 3 + 0] = dv.x;
                rgb[i * 3 + 1] = dv.y;
                rgb[i * 3 + 2] = dv.z;
            }
            oidnWriteBuffer(buf, 0, bufBytes, rgb.data());

            OIDNFilter dirFilter = oidnNewFilter(device, "RTLightmap");
            oidnSetFilterImage(dirFilter, "color", buf, OIDN_FORMAT_FLOAT3, w, h, 0, 0, 0);
            oidnSetFilterImage(dirFilter, "output", buf, OIDN_FORMAT_FLOAT3, w, h, 0, 0, 0);
            oidnSetFilterBool(dirFilter, "directional", true);
            oidnCommitFilter(dirFilter);
            oidnExecuteFilter(dirFilter);
            if (oidnGetDeviceError(device, &errMsg) != OIDN_ERROR_NONE)
            {
                std::cerr << "OIDN directional filter error: " << (errMsg ? errMsg : "unknown") << "\n";
                oidnReleaseFilter(dirFilter);
                oidnReleaseBuffer(buf);
                oidnReleaseDevice(device);
                return false;
            }
            oidnReadBuffer(buf, 0, bufBytes, rgb.data());
            oidnReleaseFilter(dirFilter);

            for (size_t i = 0; i < count; ++i)
            {
                glm::vec3 dv(rgb[i * 3 + 0], rgb[i * 3 + 1], rgb[i * 3 + 2]);
                float len = glm::length(dv);
                if (len > 1.0f)
                    dv /= len;
                dirAccum[i] = glm::vec4(dv, 1.0f);
            }

            oidnReleaseBuffer(buf);
            oidnReleaseDevice(device);
            std::cout << "OIDN denoised " << w << "x" << h << " lightmap.\n";
            return true;
        }
    } // namespace

    bool BakeLightmaps(BuildResult& build, const BakeOptions& opts, BakeTextureSet& texSet)
    {
        auto& map = build.map;
        uint32_t w = map.lightmapWidth;
        uint32_t h = map.lightmapHeight;
        if (w == 0 || h == 0)
            return false;

        std::vector<BakeLight> lights = GatherLights(map);
        BakeOptions bakeOpts = opts;
        bakeOpts.csmSun = 0u;
        for (const auto& e : map.entities)
        {
            if (e.className != "light_environment")
                continue;
            auto it = e.keyvalues.find("hascsm");
            if (it == e.keyvalues.end() || (it->second != "0" && !it->second.empty()))
            {
                bakeOpts.csmSun = 1u;
                break;
            }
        }
        std::cout << "Baking " << w << "x" << h << " lightmap with " << lights.size() << " static light(s), " << bakeOpts.bounces
                  << " bounce(s), " << bakeOpts.giSamples << " GI samples/bounce"
                  << (bakeOpts.csmSun ? " (CSM sun, direct deferred to runtime)" : "") << "...\n";

        std::vector<glm::vec3> rayPositions;
        std::vector<uint32_t> rayIndices;
        std::vector<BakeTriData> triData;
        std::vector<BakeTexelInput> texels(static_cast<size_t>(w) * h);

        std::vector<int> dcBrushModel(map.drawCalls.size(), -1);
        for (size_t bmi = 0; bmi < map.brushModels.size(); ++bmi)
        {
            const auto& bm = map.brushModels[bmi];
            for (uint32_t i = 0; i < bm.drawCallCount; ++i)
                dcBrushModel[bm.firstDrawCall + i] = static_cast<int>(bmi);
        }

        std::vector<bool> isBrushDC(map.drawCalls.size(), false);
        for (size_t di = 0; di < map.drawCalls.size(); ++di)
            if (dcBrushModel[di] >= 0)
                isBrushDC[di] = true;

        for (size_t di = 0; di < map.drawCalls.size(); ++di)
        {
            const auto& dc = map.drawCalls[di];
            int bmi = dcBrushModel[di];
            bool isBrush = bmi >= 0;
            bool isWater = (dc.flags & BMAP::DC_WATER) != 0;
            bool visible = (dc.flags & BMAP::DC_VISIBLE) != 0;
            bool castsShadow = !isBrush && !isWater && (dc.flags & BMAP::DC_CAST_SHADOW) != 0;
            if (!castsShadow && !isWater && !(isBrush && visible))
                continue;
            const bool receivesLM = visible;
            glm::mat4 xform(1.0f);
            if (isBrush)
                xform = BrushModelWorldTransform(map, static_cast<uint32_t>(bmi));

            if (!isBrush && (dc.flags & BMAP::DC_DISPLACEMENT))
            {
                for (const auto& disp : map.dispInfos)
                {
                    if (disp.drawCallIndex != static_cast<uint32_t>(di))
                        continue;
                    BMAP::Vertex baseCorners[4];
                    for (int c = 0; c < 4; ++c)
                    {
                        float bestD = 1e10f;
                        for (uint32_t k = 0; k < dc.indexCount; ++k)
                        {
                            const auto& v = map.vertices[map.indices[dc.firstIndex + k]];
                            float d = glm::distance(v.position, disp.corners[c]);
                            if (d < bestD)
                            {
                                bestD = d;
                                baseCorners[c] = v;
                            }
                        }
                    }
                    std::vector<BMAP::Vertex> dVerts;
                    std::vector<uint32_t> dIdx;
                    BMAP::TessellateDisplacement(disp, map.dispVerts, baseCorners, dVerts, dIdx);
                    int baseTex = texSet.LoadMaterial(dc.material);
                    int dispTex = texSet.LoadMaterial(disp.material2);
                    for (size_t k = 0; k + 2 < dIdx.size(); k += 3)
                    {
                        const auto& v0 = dVerts[dIdx[k + 0]];
                        const auto& v1 = dVerts[dIdx[k + 1]];
                        const auto& v2 = dVerts[dIdx[k + 2]];
                        uint32_t base = static_cast<uint32_t>(rayPositions.size());
                        rayPositions.push_back(v0.position);
                        rayPositions.push_back(v1.position);
                        rayPositions.push_back(v2.position);
                        rayIndices.push_back(base + 0);
                        rayIndices.push_back(base + 1);
                        rayIndices.push_back(base + 2);
                        glm::vec3 fn = glm::cross(v1.position - v0.position, v2.position - v0.position);
                        float fl = glm::length(fn);
                        fn = (fl > 1e-7f) ? (fn / fl) : v0.normal;
                        BakeTriData td{};
                        td.normalHasLM = glm::vec4(fn, 1.0f);
                        td.albedo = glm::vec4(0.5f, 0.5f, 0.5f, (baseTex >= 0 || dispTex >= 0) ? 1.0f : 0.0f);
                        td.lmUV01 = glm::vec4(v0.lmUV, v1.lmUV);
                        td.lmUV2Pad = glm::vec4(v2.lmUV, 0.0f, 0.0f);
                        triData.push_back(td);
                        RasterAlbedo alb;
                        alb.uv0 = v0.uv;
                        alb.uv1 = v1.uv;
                        alb.uv2 = v2.uv;
                        alb.texIndex = baseTex;
                        alb.uvB0 = v0.uv;
                        alb.uvB1 = v1.uv;
                        alb.uvB2 = v2.uv;
                        alb.texIndex2 = dispTex;
                        alb.blend0 = v0.blendAlpha;
                        alb.blend1 = v1.blendAlpha;
                        alb.blend2 = v2.blendAlpha;
                        RasterizeTriangle(texels, w, h, v0.position, v1.position, v2.position, v0.normal, v1.normal, v2.normal, v0.lmUV,
                                          v1.lmUV, v2.lmUV, false, alb);
                    }
                }
                continue;
            }

            int faceTex = isWater ? -1 : texSet.LoadMaterial(dc.material);

            for (uint32_t k = 0; k + 2 < dc.indexCount; k += 3)
            {
                const auto& v0 = map.vertices[map.indices[dc.firstIndex + k + 0]];
                const auto& v1 = map.vertices[map.indices[dc.firstIndex + k + 1]];
                const auto& v2 = map.vertices[map.indices[dc.firstIndex + k + 2]];

                if (!isWater && !isBrush)
                {
                    uint32_t base = static_cast<uint32_t>(rayPositions.size());
                    rayPositions.push_back(v0.position);
                    rayPositions.push_back(v1.position);
                    rayPositions.push_back(v2.position);
                    rayIndices.push_back(base + 0);
                    rayIndices.push_back(base + 1);
                    rayIndices.push_back(base + 2);

                    glm::vec3 fn = glm::cross(v1.position - v0.position, v2.position - v0.position);
                    float fnLen = glm::length(fn);
                    fn = (fnLen > 1e-7f) ? (fn / fnLen) : v0.normal;

                    BakeTriData td{};
                    td.normalHasLM = glm::vec4(fn, receivesLM ? 1.0f : 0.0f);
                    td.albedo = glm::vec4(0.5f, 0.5f, 0.5f, faceTex >= 0 ? 1.0f : 0.0f);
                    td.lmUV01 = glm::vec4(v0.lmUV, v1.lmUV);
                    td.lmUV2Pad = glm::vec4(v2.lmUV, 0.0f, 0.0f);
                    triData.push_back(td);
                }

                if (receivesLM)
                {
                    glm::vec3 p0 = v0.position, p1 = v1.position, p2 = v2.position;
                    glm::vec3 n0 = v0.normal, n1 = v1.normal, n2 = v2.normal;
                    if (isBrush)
                    {
                        p0 = glm::vec3(xform * glm::vec4(p0, 1.0f));
                        p1 = glm::vec3(xform * glm::vec4(p1, 1.0f));
                        p2 = glm::vec3(xform * glm::vec4(p2, 1.0f));
                        n0 = glm::normalize(glm::mat3(xform) * n0);
                        n1 = glm::normalize(glm::mat3(xform) * n1);
                        n2 = glm::normalize(glm::mat3(xform) * n2);
                    }
                    RasterAlbedo alb;
                    alb.uv0 = v0.uv;
                    alb.uv1 = v1.uv;
                    alb.uv2 = v2.uv;
                    alb.texIndex = faceTex;
                    RasterizeTriangle(texels, w, h, p0, p1, p2, n0, n1, n2, v0.lmUV, v1.lmUV, v2.lmUV, true, alb);
                }
            }
        }

        for (const auto& geom : build.staticModelGeoms)
        {
            const auto& sm = map.staticModels[geom.staticModelIndex];
            bool lmValid = sm.hasLightmap && geom.hasUVs;
            glm::vec2 lmOff(sm.lmUVOffsetScale.x, sm.lmUVOffsetScale.y);
            glm::vec2 lmScale(sm.lmUVOffsetScale.z, sm.lmUVOffsetScale.w);

            for (size_t k = 0; k + 2 < geom.indices.size(); k += 3)
            {
                const glm::vec3& p0 = geom.positions[geom.indices[k + 0]];
                const glm::vec3& p1 = geom.positions[geom.indices[k + 1]];
                const glm::vec3& p2 = geom.positions[geom.indices[k + 2]];

                glm::vec3 fn = glm::cross(p1 - p0, p2 - p0);
                float fnLen = glm::length(fn);
                if (fnLen < 1e-7f)
                    continue;
                fn /= fnLen;

                int texIndex = (k / 3 < geom.triTexIndex.size()) ? geom.triTexIndex[k / 3] : -1;
                RasterAlbedo alb;
                alb.uv0 = geom.uvs[geom.indices[k + 0]];
                alb.uv1 = geom.uvs[geom.indices[k + 1]];
                alb.uv2 = geom.uvs[geom.indices[k + 2]];
                alb.texIndex = texIndex;

                glm::vec2 uv0(0.0f), uv1(0.0f), uv2(0.0f);
                if (lmValid)
                {
                    uv0 = geom.uvs[geom.indices[k + 0]] * lmScale + lmOff;
                    uv1 = geom.uvs[geom.indices[k + 1]] * lmScale + lmOff;
                    uv2 = geom.uvs[geom.indices[k + 2]] * lmScale + lmOff;
                    const glm::vec3& n0 = geom.hasNormals ? geom.normals[geom.indices[k + 0]] : fn;
                    const glm::vec3& n1 = geom.hasNormals ? geom.normals[geom.indices[k + 1]] : fn;
                    const glm::vec3& n2 = geom.hasNormals ? geom.normals[geom.indices[k + 2]] : fn;
                    RasterizeTriangle(texels, w, h, p0, p1, p2, n0, n1, n2, uv0, uv1, uv2, false, alb);
                }

                uint32_t base = static_cast<uint32_t>(rayPositions.size());
                rayPositions.push_back(p0);
                rayPositions.push_back(p1);
                rayPositions.push_back(p2);
                rayIndices.push_back(base + 0);
                rayIndices.push_back(base + 1);
                rayIndices.push_back(base + 2);

                BakeTriData td{};
                td.normalHasLM = glm::vec4(fn, lmValid ? 1.0f : 0.0f);
                td.albedo = glm::vec4(0.5f, 0.5f, 0.5f, texIndex >= 0 ? 1.0f : 0.0f);
                td.lmUV01 = glm::vec4(uv0, uv1);
                td.lmUV2Pad = glm::vec4(uv2, 0.0f, 0.0f);
                triData.push_back(td);
            }
        }

        std::vector<glm::vec4> colorLinear;
        std::vector<glm::vec4> dirAccum;
        std::vector<glm::vec4> albedoAtlas;

        if (!BakeWithVulkanRT(rayPositions, rayIndices, triData, w, h, texels, lights, bakeOpts, texSet, colorLinear, dirAccum,
                              albedoAtlas))
        {
            std::cerr << "Vulkan RT bake failed.\n";
            return false;
        }

        std::vector<uint8_t> valid(texels.size(), 0);
        for (size_t i = 0; i < texels.size(); ++i)
            valid[i] = texels[i].posValid.w > 0.5f ? 1 : 0;

        if (albedoAtlas.size() != texels.size())
            albedoAtlas.assign(texels.size(), glm::vec4(0.0f));
        {
            std::vector<glm::vec4> dummyDir(texels.size(), glm::vec4(0.0f));
            DilateGutters(w, h, valid, albedoAtlas, dummyDir, 4);
        }

        DilateGutters(w, h, valid, colorLinear, dirAccum, 8);

        if (!DenoiseLightmapOIDN(w, h, colorLinear, dirAccum, texSet.textures.size() > 1 ? &albedoAtlas : nullptr))
        {
            std::cerr << "OIDN denoise failed.\n";
            return false;
        }

        std::vector<uint8_t> postValid(texels.size(), 0);
        for (size_t i = 0; i < texels.size(); ++i)
            postValid[i] = texels[i].posValid.w > 0.5f ? 1 : 0;
        DilateGutters(w, h, postValid, colorLinear, dirAccum, 4);

        StitchSeams(map, isBrushDC, texels, w, h, colorLinear, dirAccum);

        map.lightmapColorRGBA16F.resize(texels.size() * 4);
        map.lightmapDirRGBA8.resize(texels.size() * 4);

        for (size_t i = 0; i < texels.size(); ++i)
        {
            const glm::vec4& c = colorLinear[i];
            map.lightmapColorRGBA16F[i * 4 + 0] = glm::packHalf1x16(c.r);
            map.lightmapColorRGBA16F[i * 4 + 1] = glm::packHalf1x16(c.g);
            map.lightmapColorRGBA16F[i * 4 + 2] = glm::packHalf1x16(c.b);
            map.lightmapColorRGBA16F[i * 4 + 3] = glm::packHalf1x16(std::clamp(c.a, 0.0f, 1.0f));

            const glm::vec4& d = dirAccum[i];
            float len = glm::length(glm::vec3(d));
            glm::vec3 nd = (len > 1e-5f) ? (glm::vec3(d) / len) : glm::vec3(0.0f);
            float weight = (d.w > 1e-5f) ? std::clamp(len / d.w, 0.0f, 1.0f) : 0.0f;

            map.lightmapDirRGBA8[i * 4 + 0] = static_cast<uint8_t>(std::clamp((nd.x * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
            map.lightmapDirRGBA8[i * 4 + 1] = static_cast<uint8_t>(std::clamp((nd.y * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
            map.lightmapDirRGBA8[i * 4 + 2] = static_cast<uint8_t>(std::clamp((nd.z * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
            map.lightmapDirRGBA8[i * 4 + 3] = static_cast<uint8_t>(weight * 255.0f);
        }

        return true;
    }
} // namespace Compiler
