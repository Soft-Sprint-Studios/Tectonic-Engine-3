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
#include "model_library.h"
#include <QDir>
#include <QFileInfo>
#include <algorithm>

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

namespace Editor
{
    void ModelLibrary::SetGameDirectory(const QString& dir)
    {
        m_gameDir = dir;
        m_cache.clear();
    }

    const EditorModelMesh* ModelLibrary::GetErrorModel()
    {
        auto it = m_cache.find("models/error.glb");
        if (it != m_cache.end())
            return it->second.valid ? &it->second : nullptr;
        GetModel("models/error.glb");
        it = m_cache.find("models/error.glb");
        return (it != m_cache.end() && it->second.valid) ? &it->second : nullptr;
    }

    const EditorModelMesh* ModelLibrary::GetModel(const std::string& relativePath)
    {
        if (relativePath.empty() || m_gameDir.isEmpty())
            return nullptr;
        auto it = m_cache.find(relativePath);
        if (it != m_cache.end())
            return it->second.valid ? &it->second : nullptr;

        EditorModelMesh& out = m_cache[relativePath];
        QString qFullPath = QDir(m_gameDir).filePath(QString::fromStdString(relativePath));
        std::string fullPath = qFullPath.toStdString();
        bool isFallback = (relativePath == "models/error.glb");
        if (!QFileInfo::exists(qFullPath))
            return isFallback ? nullptr : GetErrorModel();

        cgltf_options opts{};
        cgltf_data* data = nullptr;
        if (cgltf_parse_file(&opts, fullPath.c_str(), &data) != cgltf_result_success)
            return isFallback ? nullptr : GetErrorModel();
        if (cgltf_load_buffers(&opts, data, fullPath.c_str()) != cgltf_result_success)
        {
            cgltf_free(data);
            return isFallback ? nullptr : GetErrorModel();
        }

        out.modelStem = QFileInfo(qFullPath).completeBaseName().toLower().toStdString();
        out.mins = glm::vec3(1e10f);
        out.maxs = glm::vec3(-1e10f);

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

                ModelPrimitive mp;
                if (prim.material && prim.material->name)
                    mp.materialName = prim.material->name;
                mp.materialIndex = (prim.material && data->materials) ? static_cast<int>(prim.material - data->materials) : -1;

                uint32_t base = static_cast<uint32_t>(out.positions.size());
                for (cgltf_size vi = 0; vi < posAcc->count; ++vi)
                {
                    float p[3] = {};
                    cgltf_accessor_read_float(posAcc, vi, p, 3);
                    glm::vec3 gp(p[0], p[1], p[2]);
                    out.positions.push_back(gp);
                    out.mins = glm::min(out.mins, gp);
                    out.maxs = glm::max(out.maxs, gp);

                    glm::vec3 gn(0.0f, 1.0f, 0.0f);
                    if (normAcc)
                        cgltf_accessor_read_float(normAcc, vi, &gn.x, 3);
                    out.normals.push_back(gn);

                    glm::vec2 gu(0.0f);
                    if (uvAcc)
                        cgltf_accessor_read_float(uvAcc, vi, &gu.x, 2);
                    out.uvs.push_back(gu);
                }

                if (prim.indices)
                    for (cgltf_size ii = 0; ii < prim.indices->count; ++ii)
                        mp.indices.push_back(base + static_cast<uint32_t>(cgltf_accessor_read_index(prim.indices, ii)));
                else
                    for (cgltf_size vi = 0; vi < posAcc->count; ++vi)
                        mp.indices.push_back(base + static_cast<uint32_t>(vi));

                if (!mp.indices.empty())
                    out.primitives.push_back(std::move(mp));
            }
        }

        cgltf_free(data);
        out.valid = !out.primitives.empty();
        if (!out.valid && !isFallback)
            return GetErrorModel();
        return out.valid ? &out : nullptr;
    }
} // namespace Editor
