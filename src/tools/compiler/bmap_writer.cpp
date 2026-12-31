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
#include "bmap_writer.h"
#include "miniz.h"
#include <cstring>
#include <fstream>
#include <iostream>

namespace Compiler
{
    namespace
    {
        class BinaryWriter
        {
        public:
            template <typename T> void Write(const T& v)
            {
                const auto* p = reinterpret_cast<const uint8_t*>(&v);
                m_buf.insert(m_buf.end(), p, p + sizeof(T));
            }

            void WriteBytes(const void* data, size_t size)
            {
                if (size == 0)
                    return;
                const auto* p = static_cast<const uint8_t*>(data);
                m_buf.insert(m_buf.end(), p, p + size);
            }

            void WriteString(const std::string& s)
            {
                uint32_t len = static_cast<uint32_t>(s.size());
                Write(len);
                WriteBytes(s.data(), len);
            }

            const std::vector<uint8_t>& Data() const
            {
                return m_buf;
            }

        private:
            std::vector<uint8_t> m_buf;
        };

        void AppendString(std::vector<uint8_t>& table, const std::string& s, uint32_t& outOffset, uint32_t& outLen)
        {
            outOffset = static_cast<uint32_t>(table.size());
            outLen = static_cast<uint32_t>(s.size());
            table.insert(table.end(), s.begin(), s.end());
        }

        std::vector<uint8_t> CompressLump(const std::vector<uint8_t>& raw, BMAP::LumpEntry& entry)
        {
            entry.uncompressedSize = static_cast<uint32_t>(raw.size());
            if (raw.empty())
            {
                entry.compressedSize = 0;
                return {};
            }

            mz_ulong bound = mz_compressBound(static_cast<mz_ulong>(raw.size()));
            std::vector<uint8_t> compressed(bound);
            mz_ulong outLen = bound;
            if (mz_compress2(compressed.data(), &outLen, raw.data(), static_cast<mz_ulong>(raw.size()), MZ_BEST_COMPRESSION) == MZ_OK &&
                outLen < raw.size())
            {
                compressed.resize(outLen);
                entry.compressedSize = static_cast<uint32_t>(outLen);
                return compressed;
            }

            entry.compressedSize = static_cast<uint32_t>(raw.size());
            return raw;
        }
    } // namespace

    bool WriteBMAP(const BMAP::MapData& map, const std::string& outputPath)
    {
        std::vector<uint8_t> strings;
        BinaryWriter dcBuf, bmBuf, entBuf, smBuf, vertBuf, idxBuf, lmColorBuf, lmDirBuf, dispBuf;

        for (const auto& v : map.vertices)
            vertBuf.Write(v);
        for (uint32_t i : map.indices)
            idxBuf.Write(i);

        for (const auto& dc : map.drawCalls)
        {
            BMAP::DrawCallDisk d{};
            AppendString(strings, dc.material, d.materialOffset, d.materialLength);
            d.firstIndex = dc.firstIndex;
            d.indexCount = dc.indexCount;
            d.flags = dc.flags;
            d.mins = dc.mins;
            d.maxs = dc.maxs;
            dcBuf.Write(d);
        }

        for (const auto& bm : map.brushModels)
        {
            BMAP::BrushModelDisk b{};
            b.firstDrawCall = bm.firstDrawCall;
            b.drawCallCount = bm.drawCallCount;
            b.mins = bm.mins;
            b.maxs = bm.maxs;
            bmBuf.Write(b);
        }

        entBuf.Write(static_cast<uint32_t>(map.entities.size()));
        for (const auto& e : map.entities)
        {
            entBuf.WriteString(e.className);
            entBuf.Write(static_cast<int32_t>(e.modelIndex));
            entBuf.Write(static_cast<uint32_t>(e.keyvalues.size()));
            for (const auto& [k, v] : e.keyvalues)
            {
                entBuf.WriteString(k);
                entBuf.WriteString(v);
            }
            entBuf.Write(static_cast<uint32_t>(e.outputs.size()));
            for (const auto& [name, io] : e.outputs)
            {
                entBuf.WriteString(name);
                entBuf.WriteString(io.targetEntity);
                entBuf.WriteString(io.input);
                entBuf.WriteString(io.parameter);
                entBuf.Write(io.delay);
                entBuf.Write(static_cast<int32_t>(io.timesToFire));
            }
        }

        for (const auto& sm : map.staticModels)
        {
            BMAP::StaticModelDisk s{};
            AppendString(strings, sm.modelPath, s.modelPathOffset, s.modelPathLength);
            s.transform = sm.transform;
            s.lmUVOffsetScale = sm.lmUVOffsetScale;
            s.hasLightmap = sm.hasLightmap ? 1u : 0u;
            s.mins = sm.mins;
            s.maxs = sm.maxs;
            smBuf.Write(s);
        }

        if (map.lightmapWidth > 0 && map.lightmapHeight > 0 && !map.lightmapColorRGBA16F.empty())
        {
            BMAP::LightmapHeader lh{map.lightmapWidth, map.lightmapHeight};
            lmColorBuf.Write(lh);
            lmColorBuf.WriteBytes(map.lightmapColorRGBA16F.data(), map.lightmapColorRGBA16F.size() * sizeof(uint16_t));
        }

        if (map.lightmapWidth > 0 && map.lightmapHeight > 0 && !map.lightmapDirRGBA8.empty())
        {
            BMAP::LightmapHeader lh{map.lightmapWidth, map.lightmapHeight};
            lmDirBuf.Write(lh);
            lmDirBuf.WriteBytes(map.lightmapDirRGBA8.data(), map.lightmapDirRGBA8.size());
        }

        if (!map.dispInfos.empty())
        {
            dispBuf.Write(static_cast<uint32_t>(map.dispInfos.size()));
            dispBuf.Write(static_cast<uint32_t>(map.dispVerts.size()));
            for (const auto& di : map.dispInfos)
            {
                BMAP::DispInfoDisk dd{};
                AppendString(strings, di.material2, dd.material2Offset, dd.material2Length);
                dd.drawCallIndex = di.drawCallIndex;
                dd.power = di.power;
                dd.firstDispVert = di.firstDispVert;
                for (int c = 0; c < 4; ++c)
                    dd.corners[c] = di.corners[c];
                dispBuf.Write(dd);
            }
            for (const auto& dv : map.dispVerts)
            {
                BMAP::DispVertDisk dvd{dv.direction, dv.distance, dv.alpha};
                dispBuf.Write(dvd);
            }
        }

        const std::vector<uint8_t>* rawLumps[BMAP::LUMP_COUNT] = {
            &strings,       &vertBuf.Data(), &idxBuf.Data(),     &dcBuf.Data(),    &bmBuf.Data(),
            &entBuf.Data(), &smBuf.Data(),   &lmColorBuf.Data(), &lmDirBuf.Data(), &dispBuf.Data(),
        };

        BMAP::Header header{};
        std::vector<uint8_t> compLumps[BMAP::LUMP_COUNT];
        uint32_t offset = sizeof(BMAP::Header);

        for (uint32_t i = 0; i < BMAP::LUMP_COUNT; ++i)
        {
            if (rawLumps[i] && !rawLumps[i]->empty())
            {
                compLumps[i] = CompressLump(*rawLumps[i], header.lumps[i]);
                header.lumps[i].offset = offset;
                offset += header.lumps[i].compressedSize;
            }
        }

        uint64_t checksum = BMAP::ChecksumFNV1a(reinterpret_cast<const uint8_t*>(&header), sizeof(header));
        for (uint32_t i = 0; i < BMAP::LUMP_COUNT; ++i)
            if (!compLumps[i].empty())
                checksum = BMAP::ChecksumFNV1a(compLumps[i].data(), compLumps[i].size(), checksum);

        std::ofstream out(outputPath, std::ios::binary);
        if (!out.is_open())
        {
            std::cerr << "Failed to open output file: " << outputPath << "\n";
            return false;
        }

        out.write(reinterpret_cast<const char*>(&header), sizeof(header));
        for (uint32_t i = 0; i < BMAP::LUMP_COUNT; ++i)
            if (!compLumps[i].empty())
                out.write(reinterpret_cast<const char*>(compLumps[i].data()), static_cast<std::streamsize>(compLumps[i].size()));

        out.write(reinterpret_cast<const char*>(&checksum), sizeof(checksum));

        std::cout << "Wrote " << outputPath << " (" << (offset + sizeof(checksum)) << " bytes)\n";
        return true;
    }
} // namespace Compiler
