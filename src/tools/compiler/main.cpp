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
#include "map_format.h"
#include "brush_builder.h"
#include "lightmap_atlas.h"
#include "baker.h"
#include "bmap_writer.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::cout << "TectonicBuild - Tectonic Engine 3 Map Compiler (Vulkan RT)\n";
        std::cout << "Usage: TectonicBuild <input.map> <output.bmap> [options]\n";
        std::cout << "Options:\n";
        std::cout << "  --gi-samples <N>  Hemisphere bounce rays per texel per bounce (default: 64)\n";
        std::cout << "  --bounces <N>     Diffuse light bounces (default: 2)\n";
        std::cout << "  --assets <dir>    Asset root directory for .glb models\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = argv[2];
    std::string assetDir = std::filesystem::path(inputPath).parent_path().string();

    Compiler::AtlasOptions atlasOpts{};
    Compiler::BakeOptions bakeOpts{};
    Compiler::BakeTextureSet texSet;

    for (int i = 3; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--gi-samples" && i + 1 < argc)
            bakeOpts.giSamples = static_cast<uint32_t>(std::stoul(argv[++i]));
        else if (arg == "--bounces" && i + 1 < argc)
            bakeOpts.bounces = static_cast<uint32_t>(std::stoul(argv[++i]));
        else if (arg == "--assets" && i + 1 < argc)
            assetDir = argv[++i];
    }

    auto t0 = std::chrono::steady_clock::now();

    std::ifstream in(inputPath);
    if (!in.is_open())
    {
        std::cerr << "Failed to open map: " << inputPath << "\n";
        return 1;
    }
    std::stringstream ss;
    ss << in.rdbuf();

    MapFormat::MapFile mapFile;
    std::string parseErr;
    if (!MapFormat::Parse(ss.str(), mapFile, parseErr))
    {
        std::cerr << "Map parse error: " << parseErr << "\n";
        return 1;
    }

    texSet.Init(assetDir);
    Compiler::BuildResult build = Compiler::BuildGeometry(mapFile, assetDir, 46.0f, &texSet);
    std::cout << "Built geometry: " << build.map.vertices.size() << " verts, " << build.map.indices.size() / 3 << " tris, "
              << build.map.drawCalls.size() << " draw calls, " << build.map.staticModels.size() << " env_models\n";

    if (!Compiler::GenerateLightmapAtlas(build, atlasOpts))
    {
        std::cerr << "Lightmap atlas generation failed\n";
        return 1;
    }

    if (!Compiler::BakeLightmaps(build, bakeOpts, texSet))
    {
        std::cerr << "Lightmap baking failed\n";
        return 1;
    }

    if (!Compiler::WriteBMAP(build.map, outputPath))
        return 1;

    auto t1 = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "Compile finished in " << secs << "s\n";
    return 0;
}
