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
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace fs = std::filesystem;

namespace
{
    struct ImageData
    {
        int width = 0;
        int height = 0;
        std::vector<uint8_t> rgba;
        std::vector<uint8_t> rawDDS;
        bool valid = false;
    };

    std::string SanitizeName(const char* raw, size_t fallbackIndex)
    {
        std::string s = (raw && raw[0] != '\0') ? raw : ("material_" + std::to_string(fallbackIndex));
        std::string out;
        out.reserve(s.size());
        for (unsigned char c : s)
        {
            char lo = static_cast<char>(std::tolower(c));
            if ((lo >= 'a' && lo <= 'z') || (lo >= '0' && lo <= '9') || lo == '_' || lo == '-')
                out.push_back(lo);
            else if (out.empty() || out.back() != '_')
                out.push_back('_');
        }
        while (!out.empty() && out.back() == '_')
            out.pop_back();
        if (out.empty())
            out = "material_" + std::to_string(fallbackIndex);
        return out;
    }

    bool ReadImageBytes(const cgltf_image* img, const fs::path& glbDir, std::vector<uint8_t>& outBytes)
    {
        outBytes.clear();
        if (!img)
            return false;
        if (img->buffer_view && img->buffer_view->buffer && img->buffer_view->buffer->data)
        {
            const uint8_t* ptr = static_cast<const uint8_t*>(img->buffer_view->buffer->data) + img->buffer_view->offset;
            outBytes.assign(ptr, ptr + img->buffer_view->size);
            return !outBytes.empty();
        }
        if (img->uri && std::strncmp(img->uri, "data:", 5) != 0)
        {
            fs::path p = glbDir / img->uri;
            std::ifstream f(p, std::ios::binary);
            if (!f.is_open())
                return false;
            outBytes.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
            return !outBytes.empty();
        }
        return false;
    }

    ImageData DecodeImage(const cgltf_image* img, const fs::path& glbDir)
    {
        ImageData out;
        std::vector<uint8_t> bytes;
        if (!ReadImageBytes(img, glbDir, bytes))
            return out;

        if (bytes.size() >= 4 && std::memcmp(bytes.data(), "DDS ", 4) == 0)
        {
            out.rawDDS = std::move(bytes);
            out.valid = true;
            return out;
        }

        stbi_set_flip_vertically_on_load(0);
        int w = 0, h = 0, ch = 0;
        unsigned char* px = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &ch, 4);
        if (!px)
            return out;
        out.width = w;
        out.height = h;
        out.rgba.assign(px, px + static_cast<size_t>(w) * h * 4);
        out.valid = true;
        stbi_image_free(px);
        return out;
    }

    bool WriteRawFile(const fs::path& path, const std::vector<uint8_t>& bytes)
    {
        fs::create_directories(path.parent_path());
        std::ofstream f(path, std::ios::binary);
        if (!f.is_open())
            return false;
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        return f.good();
    }

    bool EmitTexture(const fs::path& outPath, const ImageData& img, Importer::MipMode mode)
    {
        if (!img.valid)
            return false;
        if (!img.rawDDS.empty())
            return WriteRawFile(outPath, img.rawDDS);
        return Importer::WriteDDS(outPath, img.width, img.height, img.rgba, mode);
    }

    void PrintUsage()
    {
        std::cout << "Tectonic Importer - Model and Texture Importer\n"
                  << "Usage:\n"
                  << "  TectonicImport textures <input.glb> <game_dir>\n"
                  << "      Extracts textures into <game_dir>/textures/<mat>_{diffuse,normal,mrao}.dds\n\n"
                  << "  TectonicImport model <input.glb> <game_dir>\n"
                  << "      Extracts textures into <game_dir>/textures/models/<model>/<mat>_{diffuse,normal,mrao}.dds\n"
                  << "      and copies the .glb to <game_dir>/models/<model>.glb\n";
    }
} // namespace

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        PrintUsage();
        return 1;
    }

    std::string mode = argv[1];
    std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (mode != "textures" && mode != "model")
    {
        PrintUsage();
        return 1;
    }

    fs::path inputPath = argv[2];
    fs::path gameDir = argv[3];

    if (!fs::exists(inputPath))
    {
        std::cerr << "Error: input file not found: " << inputPath << "\n";
        return 1;
    }

    cgltf_options opts{};
    cgltf_data* data = nullptr;
    if (cgltf_parse_file(&opts, inputPath.string().c_str(), &data) != cgltf_result_success)
    {
        std::cerr << "Error: failed to parse GLB: " << inputPath << "\n";
        return 1;
    }
    if (cgltf_load_buffers(&opts, data, inputPath.string().c_str()) != cgltf_result_success)
    {
        std::cerr << "Error: failed to load GLB buffers: " << inputPath << "\n";
        cgltf_free(data);
        return 1;
    }

    fs::path glbDir = inputPath.parent_path();
    std::string modelStem = SanitizeName(inputPath.stem().string().c_str(), 0);
    fs::path outTexDir = (mode == "model") ? (gameDir / "textures" / "models" / modelStem) : (gameDir / "textures");
    fs::create_directories(outTexDir);

    int exported = 0;
    for (cgltf_size mi = 0; mi < data->materials_count; ++mi)
    {
        const cgltf_material& mat = data->materials[mi];
        std::string matName = SanitizeName(mat.name, mi);

        // Diffuse
        ImageData diff;
        if (mat.has_pbr_metallic_roughness && mat.pbr_metallic_roughness.base_color_texture.texture)
        {
            diff = DecodeImage(mat.pbr_metallic_roughness.base_color_texture.texture->image, glbDir);
        }
        else if (mat.has_pbr_specular_glossiness && mat.pbr_specular_glossiness.diffuse_texture.texture)
        {
            diff = DecodeImage(mat.pbr_specular_glossiness.diffuse_texture.texture->image, glbDir);
        }
        else if (mat.has_pbr_metallic_roughness)
        {
            const float* f = mat.pbr_metallic_roughness.base_color_factor;
            diff.width = 1;
            diff.height = 1;
            diff.rgba = {
                static_cast<uint8_t>(std::clamp(f[0], 0.0f, 1.0f) * 255.0f), static_cast<uint8_t>(std::clamp(f[1], 0.0f, 1.0f) * 255.0f),
                static_cast<uint8_t>(std::clamp(f[2], 0.0f, 1.0f) * 255.0f), static_cast<uint8_t>(std::clamp(f[3], 0.0f, 1.0f) * 255.0f)};
            diff.valid = true;
        }

        if (diff.valid)
        {
            fs::path outPath = outTexDir / (matName + "_diffuse.dds");
            if (EmitTexture(outPath, diff, Importer::MipMode::SRGB))
            {
                std::cout << "  -> " << outPath.string() << "\n";
                ++exported;
            }
        }

        // Normal
        if (mat.normal_texture.texture)
        {
            ImageData norm = DecodeImage(mat.normal_texture.texture->image, glbDir);
            if (norm.valid)
            {
                fs::path outPath = outTexDir / (matName + "_normal.dds");
                if (EmitTexture(outPath, norm, Importer::MipMode::NormalMap))
                {
                    std::cout << "  -> " << outPath.string() << "\n";
                    ++exported;
                }
            }
        }

        // MRAO (R = Metallic, G = Roughness, B = AO)
        const cgltf_image* mrImg = (mat.has_pbr_metallic_roughness && mat.pbr_metallic_roughness.metallic_roughness_texture.texture)
                                       ? mat.pbr_metallic_roughness.metallic_roughness_texture.texture->image
                                       : nullptr;
        const cgltf_image* occImg = mat.occlusion_texture.texture ? mat.occlusion_texture.texture->image : nullptr;

        ImageData mrData = mrImg ? DecodeImage(mrImg, glbDir) : ImageData{};
        ImageData occData = (occImg && occImg != mrImg) ? DecodeImage(occImg, glbDir) : ImageData{};
        bool hasMR = mrData.valid && !mrData.rgba.empty();
        bool hasOcc = occData.valid && !occData.rgba.empty();
        bool occSameAsMR = (occImg && occImg == mrImg && hasMR);

        float metFactor = mat.has_pbr_metallic_roughness ? mat.pbr_metallic_roughness.metallic_factor : 0.0f;
        float roughFactor = mat.has_pbr_metallic_roughness ? mat.pbr_metallic_roughness.roughness_factor : 0.5f;

        ImageData mrao;
        if (hasMR || hasOcc)
        {
            int w = hasMR ? mrData.width : occData.width;
            int h = hasMR ? mrData.height : occData.height;
            mrao.width = w;
            mrao.height = h;
            mrao.rgba.resize(static_cast<size_t>(w) * h * 4);
            for (int y = 0; y < h; ++y)
            {
                for (int x = 0; x < w; ++x)
                {
                    size_t dst = (static_cast<size_t>(y) * w + x) * 4;
                    uint8_t met = static_cast<uint8_t>(std::clamp(metFactor, 0.0f, 1.0f) * 255.0f);
                    uint8_t rgh = static_cast<uint8_t>(std::clamp(roughFactor, 0.0f, 1.0f) * 255.0f);
                    uint8_t ao = 255;

                    if (hasMR)
                    {
                        int mx = (mrData.width == w) ? x : (x * mrData.width / w);
                        int my = (mrData.height == h) ? y : (y * mrData.height / h);
                        size_t mIdx = (static_cast<size_t>(my) * mrData.width + mx) * 4;
                        met = static_cast<uint8_t>(mrData.rgba[mIdx + 2] * metFactor);
                        rgh = static_cast<uint8_t>(mrData.rgba[mIdx + 1] * roughFactor);
                        if (occSameAsMR)
                            ao = mrData.rgba[mIdx + 0];
                    }
                    if (hasOcc)
                    {
                        int ox = (occData.width == w) ? x : (x * occData.width / w);
                        int oy = (occData.height == h) ? y : (y * occData.height / h);
                        size_t oIdx = (static_cast<size_t>(oy) * occData.width + ox) * 4;
                        ao = occData.rgba[oIdx + 0];
                    }

                    mrao.rgba[dst + 0] = met;
                    mrao.rgba[dst + 1] = rgh;
                    mrao.rgba[dst + 2] = ao;
                    mrao.rgba[dst + 3] = 255;
                }
            }
            mrao.valid = true;
        }
        else if (mat.has_pbr_metallic_roughness)
        {
            mrao.width = 1;
            mrao.height = 1;
            mrao.rgba = {static_cast<uint8_t>(std::clamp(metFactor, 0.0f, 1.0f) * 255.0f),
                         static_cast<uint8_t>(std::clamp(roughFactor, 0.0f, 1.0f) * 255.0f), 255, 255};
            mrao.valid = true;
        }

        if (mrao.valid)
        {
            fs::path outPath = outTexDir / (matName + "_mrao.dds");
            if (EmitTexture(outPath, mrao, Importer::MipMode::Linear))
            {
                std::cout << "  -> " << outPath.string() << "\n";
                ++exported;
            }
        }
    }

    cgltf_free(data);

    if (mode == "model")
    {
        fs::path destModel = gameDir / "models" / (modelStem + ".glb");
        fs::create_directories(destModel.parent_path());
        std::error_code ec;
        if (!fs::equivalent(inputPath, destModel, ec))
        {
            fs::copy_file(inputPath, destModel, fs::copy_options::overwrite_existing);
            std::cout << "  -> " << destModel.string() << "\n";
        }
    }

    std::cout << "Done. Exported " << exported << " BC7 DDS texture(s).\n";
    return 0;
}
