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
#include "bmap.h"
#include "filesystem.h"
#include "console.h"
#include "miniz.h"
#include <cstring>

namespace BMAP
{
    static bool DecompressLump(const std::vector<uint8_t>& fileBuf, const LumpEntry& entry, std::vector<uint8_t>& out)
    {
        out.clear();
        if (entry.compressedSize == 0 || entry.uncompressedSize == 0)
            return true;

        if (static_cast<size_t>(entry.offset) + entry.compressedSize > fileBuf.size())
            return false;

        out.resize(entry.uncompressedSize);

        if (entry.compressedSize == entry.uncompressedSize)
        {
            std::memcpy(out.data(), fileBuf.data() + entry.offset, entry.uncompressedSize);
            return true;
        }

        mz_ulong destLen = entry.uncompressedSize;
        int res = mz_uncompress(out.data(), &destLen, fileBuf.data() + entry.offset, entry.compressedSize);
        return res == MZ_OK && destLen == entry.uncompressedSize;
    }

    static bool ReadString(const std::vector<uint8_t>& table, uint32_t offset, uint32_t length, std::string& out)
    {
        if (static_cast<size_t>(offset) + length > table.size())
            return false;
        out.assign(reinterpret_cast<const char*>(table.data() + offset), length);
        return true;
    }

    class BinaryReader
    {
    public:
        explicit BinaryReader(const std::vector<uint8_t>& buf) : m_buf(buf)
        {
        }

        template <typename T> bool Read(T& out)
        {
            if (m_pos + sizeof(T) > m_buf.size())
                return false;
            std::memcpy(&out, m_buf.data() + m_pos, sizeof(T));
            m_pos += sizeof(T);
            return true;
        }

        bool ReadString(std::string& out)
        {
            uint32_t len = 0;
            if (!Read(len) || m_pos + len > m_buf.size())
                return false;
            out.assign(reinterpret_cast<const char*>(m_buf.data() + m_pos), len);
            m_pos += len;
            return true;
        }

    private:
        const std::vector<uint8_t>& m_buf;
        size_t m_pos = 0;
    };

    MapData Load(const std::string& path)
    {
        MapData map;
        std::vector<uint8_t> buffer = Filesystem::ReadBinary(path);
        if (buffer.size() < sizeof(Header) + CHECKSUM_SIZE)
        {
            Console::Error("BMAP: File too small: " + path);
            return map;
        }

        const size_t dataSize = buffer.size() - CHECKSUM_SIZE;
        uint64_t storedChecksum = 0;
        std::memcpy(&storedChecksum, buffer.data() + dataSize, sizeof(storedChecksum));
        if (storedChecksum != ChecksumFNV1a(buffer.data(), dataSize))
        {
            Console::Error("BMAP: Checksum error in " + path + " (recompile the map)");
            return map;
        }

        Header header;
        std::memcpy(&header, buffer.data(), sizeof(Header));

        if (header.magic != MAGIC)
        {
            Console::Error("BMAP: Invalid magic in " + path);
            return map;
        }

        if (header.version != VERSION)
        {
            Console::Error("BMAP: Unsupported version in " + path);
            return map;
        }

        std::vector<uint8_t> strings;
        if (!DecompressLump(buffer, header.lumps[LUMP_STRINGS], strings))
        {
            Console::Error("BMAP: Failed to read strings lump");
            return map;
        }

        std::vector<uint8_t> lump;

        if (!DecompressLump(buffer, header.lumps[LUMP_VERTICES], lump) || (lump.size() % sizeof(Vertex)) != 0)
        {
            Console::Error("BMAP: Invalid vertices lump");
            return map;
        }
        map.vertices.resize(lump.size() / sizeof(Vertex));
        if (!lump.empty())
            std::memcpy(map.vertices.data(), lump.data(), lump.size());

        if (!DecompressLump(buffer, header.lumps[LUMP_INDICES], lump) || (lump.size() % sizeof(uint32_t)) != 0)
        {
            Console::Error("BMAP: Invalid indices lump");
            return map;
        }
        map.indices.resize(lump.size() / sizeof(uint32_t));
        if (!lump.empty())
            std::memcpy(map.indices.data(), lump.data(), lump.size());

        if (!DecompressLump(buffer, header.lumps[LUMP_DRAW_CALLS], lump) || (lump.size() % sizeof(DrawCallDisk)) != 0)
        {
            Console::Error("BMAP: Invalid draw calls lump");
            return map;
        }
        size_t dcCount = lump.size() / sizeof(DrawCallDisk);
        map.drawCalls.reserve(dcCount);
        for (size_t i = 0; i < dcCount; ++i)
        {
            DrawCallDisk disk;
            std::memcpy(&disk, lump.data() + i * sizeof(DrawCallDisk), sizeof(DrawCallDisk));

            if (static_cast<size_t>(disk.firstIndex) + disk.indexCount > map.indices.size())
            {
                Console::Error("BMAP: DrawCall index range out of bounds");
                return map;
            }

            DrawCall dc;
            if (!ReadString(strings, disk.materialOffset, disk.materialLength, dc.material))
            {
                Console::Error("BMAP: DrawCall material out of bounds");
                return map;
            }
            dc.firstIndex = disk.firstIndex;
            dc.indexCount = disk.indexCount;
            dc.flags = disk.flags;
            dc.mins = disk.mins;
            dc.maxs = disk.maxs;
            map.drawCalls.push_back(std::move(dc));
        }

        if (!DecompressLump(buffer, header.lumps[LUMP_BRUSH_MODELS], lump) || (lump.size() % sizeof(BrushModelDisk)) != 0)
        {
            Console::Error("BMAP: Invalid brush models lump");
            return map;
        }
        size_t bmCount = lump.size() / sizeof(BrushModelDisk);
        map.brushModels.reserve(bmCount);
        for (size_t i = 0; i < bmCount; ++i)
        {
            BrushModelDisk disk;
            std::memcpy(&disk, lump.data() + i * sizeof(BrushModelDisk), sizeof(BrushModelDisk));

            if (static_cast<size_t>(disk.firstDrawCall) + disk.drawCallCount > map.drawCalls.size())
            {
                Console::Error("BMAP: BrushModel draw call range out of bounds");
                return map;
            }

            BrushModel bm;
            bm.firstDrawCall = disk.firstDrawCall;
            bm.drawCallCount = disk.drawCallCount;
            bm.mins = disk.mins;
            bm.maxs = disk.maxs;
            map.brushModels.push_back(bm);
        }

        if (!DecompressLump(buffer, header.lumps[LUMP_ENTITIES], lump))
        {
            Console::Error("BMAP: Invalid entities lump");
            return map;
        }
        if (!lump.empty())
        {
            BinaryReader reader(lump);
            uint32_t entCount = 0;
            if (!reader.Read(entCount))
            {
                Console::Error("BMAP: Truncated entities header");
                return map;
            }

            map.entities.reserve(entCount);
            for (uint32_t i = 0; i < entCount; ++i)
            {
                EntityData ent;
                int32_t modelIndex = -1;
                uint32_t kvCount = 0;
                uint32_t outCount = 0;

                if (!reader.ReadString(ent.className) || !reader.Read(modelIndex) || !reader.Read(kvCount))
                {
                    Console::Error("BMAP: Corrupt entity entry");
                    return map;
                }
                ent.modelIndex = modelIndex;

                for (uint32_t k = 0; k < kvCount; ++k)
                {
                    std::string key, val;
                    if (!reader.ReadString(key) || !reader.ReadString(val))
                    {
                        Console::Error("BMAP: Corrupt entity keyvalue");
                        return map;
                    }
                    ent.keyvalues[std::move(key)] = std::move(val);
                }

                if (!reader.Read(outCount))
                {
                    Console::Error("BMAP: Corrupt entity output count");
                    return map;
                }

                ent.outputs.reserve(outCount);
                for (uint32_t o = 0; o < outCount; ++o)
                {
                    std::string outName;
                    EntityIO io;
                    if (!reader.ReadString(outName) || !reader.ReadString(io.targetEntity) || !reader.ReadString(io.input) ||
                        !reader.ReadString(io.parameter) || !reader.Read(io.delay) || !reader.Read(io.timesToFire))
                    {
                        Console::Error("BMAP: Corrupt entity output entry");
                        return map;
                    }
                    ent.outputs.push_back({std::move(outName), std::move(io)});
                }

                if (ent.className == "worldspawn")
                {
                    auto skyIt = ent.keyvalues.find("skyname");
                    if (skyIt != ent.keyvalues.end())
                        map.skyName = skyIt->second;
                }

                map.entities.push_back(std::move(ent));
            }
        }

        if (!DecompressLump(buffer, header.lumps[LUMP_STATIC_MODELS], lump) || (lump.size() % sizeof(StaticModelDisk)) != 0)
        {
            Console::Error("BMAP: Invalid static models lump");
            return map;
        }
        size_t smCount = lump.size() / sizeof(StaticModelDisk);
        map.staticModels.reserve(smCount);
        for (size_t i = 0; i < smCount; ++i)
        {
            StaticModelDisk disk;
            std::memcpy(&disk, lump.data() + i * sizeof(StaticModelDisk), sizeof(StaticModelDisk));

            StaticModel sm;
            if (!ReadString(strings, disk.modelPathOffset, disk.modelPathLength, sm.modelPath))
            {
                Console::Error("BMAP: StaticModel path out of bounds");
                return map;
            }
            sm.transform = disk.transform;
            sm.lmUVOffsetScale = disk.lmUVOffsetScale;
            sm.hasLightmap = disk.hasLightmap != 0;
            sm.mins = disk.mins;
            sm.maxs = disk.maxs;
            map.staticModels.push_back(std::move(sm));
        }

        if (!DecompressLump(buffer, header.lumps[LUMP_LIGHTMAP_COLOR], lump))
        {
            Console::Error("BMAP: Invalid lightmap color lump");
            return map;
        }
        if (lump.size() >= sizeof(LightmapHeader))
        {
            LightmapHeader lmHeader;
            std::memcpy(&lmHeader, lump.data(), sizeof(LightmapHeader));
            size_t expected = static_cast<size_t>(lmHeader.width) * lmHeader.height * 4 * sizeof(uint16_t);
            if (lump.size() - sizeof(LightmapHeader) != expected)
            {
                Console::Error("BMAP: Lightmap color size mismatch");
                return map;
            }
            map.lightmapWidth = lmHeader.width;
            map.lightmapHeight = lmHeader.height;
            map.lightmapColorRGBA16F.resize(expected / sizeof(uint16_t));
            if (expected > 0)
                std::memcpy(map.lightmapColorRGBA16F.data(), lump.data() + sizeof(LightmapHeader), expected);
        }

        if (!DecompressLump(buffer, header.lumps[LUMP_LIGHTMAP_DIR], lump))
        {
            Console::Error("BMAP: Invalid lightmap dir lump");
            return map;
        }
        if (lump.size() >= sizeof(LightmapHeader))
        {
            LightmapHeader lmHeader;
            std::memcpy(&lmHeader, lump.data(), sizeof(LightmapHeader));
            size_t expected = static_cast<size_t>(lmHeader.width) * lmHeader.height * 4;
            if (lump.size() - sizeof(LightmapHeader) != expected)
            {
                Console::Error("BMAP: Lightmap dir size mismatch");
                return map;
            }
            if (map.lightmapWidth == 0)
            {
                map.lightmapWidth = lmHeader.width;
                map.lightmapHeight = lmHeader.height;
            }
            map.lightmapDirRGBA8.resize(expected);
            if (expected > 0)
                std::memcpy(map.lightmapDirRGBA8.data(), lump.data() + sizeof(LightmapHeader), expected);
        }

        if (!DecompressLump(buffer, header.lumps[LUMP_DISPLACEMENTS], lump))
        {
            Console::Error("BMAP: Invalid displacements lump");
            return map;
        }
        if (!lump.empty())
        {
            BinaryReader dr(lump);
            uint32_t dispCount = 0;
            uint32_t dispVertCount = 0;
            if (!dr.Read(dispCount) || !dr.Read(dispVertCount))
            {
                Console::Error("BMAP: Truncated displacements header");
                return map;
            }
            map.dispInfos.reserve(dispCount);
            for (uint32_t i = 0; i < dispCount; ++i)
            {
                DispInfoDisk d;
                if (!dr.Read(d) || d.drawCallIndex >= map.drawCalls.size())
                {
                    Console::Error("BMAP: Corrupt displacement info");
                    return map;
                }
                DispInfo info;
                if (!ReadString(strings, d.material2Offset, d.material2Length, info.material2))
                {
                    Console::Error("BMAP: Displacement material2 out of bounds");
                    return map;
                }
                info.drawCallIndex = d.drawCallIndex;
                info.power = d.power;
                info.firstDispVert = d.firstDispVert;
                for (int c = 0; c < 4; ++c)
                    info.corners[c] = d.corners[c];
                map.dispInfos.push_back(std::move(info));
            }
            map.dispVerts.reserve(dispVertCount);
            for (uint32_t i = 0; i < dispVertCount; ++i)
            {
                DispVertDisk dv;
                if (!dr.Read(dv))
                {
                    Console::Error("BMAP: Corrupt displacement vertex");
                    return map;
                }
                map.dispVerts.push_back({dv.direction, dv.distance, dv.alpha});
            }
        }

        map.loaded = true;
        return map;
    }
} // namespace BMAP
