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
#include "dds_encoder.h"
#include <bc7enc.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>

namespace Importer
{
    namespace
    {
        void EnsureEncoderInit()
        {
            static bool s_initialized = false;
            if (!s_initialized)
            {
                bc7enc_compress_block_init();
                s_initialized = true;
            }
        }

        float SRGBToLinear(float c)
        {
            return (c <= 0.04045f) ? (c / 12.92f) : std::pow((c + 0.055f) / 1.055f, 2.4f);
        }

        float LinearToSRGB(float c)
        {
            c = std::clamp(c, 0.0f, 1.0f);
            return (c <= 0.0031308f) ? (c * 12.92f) : (1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f);
        }

        std::vector<uint8_t> DownsampleMip(const std::vector<uint8_t>& src, int sw, int sh, int dw, int dh, MipMode mode)
        {
            std::vector<uint8_t> dst(static_cast<size_t>(dw) * dh * 4);
            for (int y = 0; y < dh; ++y)
            {
                for (int x = 0; x < dw; ++x)
                {
                    float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
                    int count = 0;
                    for (int dy = 0; dy < 2; ++dy)
                    {
                        for (int dx = 0; dx < 2; ++dx)
                        {
                            int sx = std::min(x * 2 + dx, sw - 1);
                            int sy = std::min(y * 2 + dy, sh - 1);
                            size_t si = (static_cast<size_t>(sy) * sw + sx) * 4;
                            float pr = src[si + 0] / 255.0f;
                            float pg = src[si + 1] / 255.0f;
                            float pb = src[si + 2] / 255.0f;
                            float pa = src[si + 3] / 255.0f;

                            if (mode == MipMode::SRGB)
                            {
                                r += SRGBToLinear(pr);
                                g += SRGBToLinear(pg);
                                b += SRGBToLinear(pb);
                            }
                            else if (mode == MipMode::NormalMap)
                            {
                                r += pr * 2.0f - 1.0f;
                                g += pg * 2.0f - 1.0f;
                                b += pb * 2.0f - 1.0f;
                            }
                            else
                            {
                                r += pr;
                                g += pg;
                                b += pb;
                            }
                            a += pa;
                            ++count;
                        }
                    }

                    float inv = 1.0f / static_cast<float>(count);
                    r *= inv;
                    g *= inv;
                    b *= inv;
                    a *= inv;

                    if (mode == MipMode::SRGB)
                    {
                        r = LinearToSRGB(r);
                        g = LinearToSRGB(g);
                        b = LinearToSRGB(b);
                    }
                    else if (mode == MipMode::NormalMap)
                    {
                        float len = std::sqrt(r * r + g * g + b * b);
                        if (len > 1e-6f)
                        {
                            r /= len;
                            g /= len;
                            b /= len;
                        }
                        else
                        {
                            r = 0.0f;
                            g = 0.0f;
                            b = 1.0f;
                        }
                        r = r * 0.5f + 0.5f;
                        g = g * 0.5f + 0.5f;
                        b = b * 0.5f + 0.5f;
                    }

                    size_t di = (static_cast<size_t>(y) * dw + x) * 4;
                    dst[di + 0] = static_cast<uint8_t>(std::clamp(r * 255.0f + 0.5f, 0.0f, 255.0f));
                    dst[di + 1] = static_cast<uint8_t>(std::clamp(g * 255.0f + 0.5f, 0.0f, 255.0f));
                    dst[di + 2] = static_cast<uint8_t>(std::clamp(b * 255.0f + 0.5f, 0.0f, 255.0f));
                    dst[di + 3] = static_cast<uint8_t>(std::clamp(a * 255.0f + 0.5f, 0.0f, 255.0f));
                }
            }
            return dst;
        }

        std::vector<uint8_t> EncodeMipBC7(const std::vector<uint8_t>& rgba, int w, int h, MipMode mipMode)
        {
            EnsureEncoderInit();

            bc7enc_compress_block_params params;
            bc7enc_compress_block_params_init(&params);
            if (mipMode != MipMode::SRGB)
                bc7enc_compress_block_params_init_linear_weights(&params);
            params.m_uber_level = 1;

            int bx = (w + 3) / 4;
            int by = (h + 3) / 4;
            std::vector<uint8_t> out(static_cast<size_t>(bx) * by * 16);

            uint8_t block[64];
            size_t offset = 0;

            for (int y = 0; y < by; ++y)
            {
                for (int x = 0; x < bx; ++x)
                {
                    for (int py = 0; py < 4; ++py)
                    {
                        int sy = std::min(y * 4 + py, h - 1);
                        for (int px = 0; px < 4; ++px)
                        {
                            int sx = std::min(x * 4 + px, w - 1);
                            size_t si = (static_cast<size_t>(sy) * w + sx) * 4;
                            size_t di = (static_cast<size_t>(py) * 4 + px) * 4;
                            std::memcpy(block + di, rgba.data() + si, 4);
                        }
                    }

                    bc7enc_compress_block(out.data() + offset, block, &params);
                    offset += 16;
                }
            }
            return out;
        }
    } // namespace

    bool WriteDDS(const std::filesystem::path& path, int width, int height, const std::vector<uint8_t>& rgba, MipMode mipMode)
    {
        if (width <= 0 || height <= 0 || rgba.size() < static_cast<size_t>(width) * height * 4)
            return false;

        std::vector<std::vector<uint8_t>> mips;
        int cw = width;
        int ch = height;
        std::vector<uint8_t> cur = rgba;
        while (true)
        {
            mips.push_back(EncodeMipBC7(cur, cw, ch, mipMode));
            if (cw == 1 && ch == 1)
                break;
            int nw = std::max(1, cw / 2);
            int nh = std::max(1, ch / 2);
            cur = DownsampleMip(cur, cw, ch, nw, nh, mipMode);
            cw = nw;
            ch = nh;
        }

        uint32_t header[32] = {};
        header[0] = 0x20534444u; // "DDS "
        header[1] = 124u;        // dwSize
        header[2] = 0x1u | 0x2u | 0x4u | 0x1000u | 0x20000u | 0x80000u;
        header[3] = static_cast<uint32_t>(height);
        header[4] = static_cast<uint32_t>(width);
        header[5] = static_cast<uint32_t>(((width + 3) / 4) * ((height + 3) / 4)) * 16u;
        header[7] = static_cast<uint32_t>(mips.size());
        header[19] = 32u;                        // ddspf.dwSize
        header[20] = 0x4u;                       // DDPF_FOURCC
        header[21] = 0x30315844u;                // "DX10"
        header[27] = 0x1000u | 0x400000u | 0x8u; // TEXTURE | MIPMAP | COMPLEX

        uint32_t dx10[5] = {};
        dx10[0] = 98u; // DXGI_FORMAT_BC7_UNORM
        dx10[1] = 3u;  // D3D10_RESOURCE_DIMENSION_TEXTURE2D
        dx10[3] = 1u;  // arraySize

        std::filesystem::create_directories(path.parent_path());
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open())
            return false;

        file.write(reinterpret_cast<const char*>(header), sizeof(header));
        file.write(reinterpret_cast<const char*>(dx10), sizeof(dx10));
        for (const auto& m : mips)
            file.write(reinterpret_cast<const char*>(m.data()), static_cast<std::streamsize>(m.size()));
        return file.good();
    }
} // namespace Importer
