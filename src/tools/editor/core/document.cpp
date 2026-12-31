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
#include "document.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>

namespace Editor
{
    namespace
    {
        const std::vector<float>& GridPresets()
        {
            static const std::vector<float> presets = {0.01f, 0.02f, 0.05f, 0.1f,  0.2f,   0.5f,   1.0f,   2.0f,
                                                       5.0f,  10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f};
            return presets;
        }

        float NearestGridPreset(float size)
        {
            const auto& presets = GridPresets();
            float nearest = presets.front();
            for (float preset : presets)
                if (std::abs(preset - size) < std::abs(nearest - size))
                    nearest = preset;
            return nearest;
        }
    } // namespace

    Document::Document(QObject* parent) : QObject(parent)
    {
        QString appDir = QCoreApplication::applicationDirPath();
        QStringList searchDirs = {
            QDir::current().filePath("Game_Template"),
            QDir::current().filePath("game_template"),
            QDir(appDir).filePath("../Game_Template"),
            QDir(appDir).filePath("../game_template"),
            QDir(appDir).filePath("Game_Template"),
            QDir(appDir).filePath("game_template"),
            appDir,
            QDir::currentPath(),
        };
        for (const auto& d : searchDirs)
        {
            if (QDir(d).exists("entities.def") || QDir(d).exists("sprinkle.def") || QDir(d).exists("textures"))
            {
                SetGameDirectory(QFileInfo(d).absoluteFilePath());
                break;
            }
        }
        NewMap();
    }

    void Document::SetGameDirectory(const QString& dir)
    {
        QString absDir = QDir(dir).absolutePath();
        m_materials.SetGameDirectory(absDir);
        m_entityDefs.LoadFromGameDir(absDir);
        m_models.SetGameDirectory(absDir);
        m_sprinkleDefs.LoadFromGameDir(absDir);
        if (m_activeMaterial.empty() || m_activeMaterial == "test/wall")
        {
            QStringList names = m_materials.GetMaterialNames();
            if (!names.isEmpty())
                m_activeMaterial = names.first().toStdString();
        }
        emit GameDirectoryChanged();
    }

    void Document::NewMap()
    {
        m_undoStack.clear();
        m_map = MapFormat::MapFile{};
        m_map.properties["skyname"] = "";
        m_filePath.clear();
        m_dirty = false;
        m_hasPendingBox = false;
        m_primitivePreviewSolids.clear();
        m_hasClipLine = false;
        m_selectedFace = FaceRef{};
        m_hiddenAutoVisgroups.clear();
        ClearSelection();
        RebuildGeometry();
        emit VisgroupsChanged();
        emit DocumentChanged();
    }

    bool Document::LoadFromFile(const QString& path, QString& outError)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            outError = "Could not open file: " + path;
            return false;
        }

        QString content = QTextStream(&f).readAll();
        MapFormat::MapFile parsed;
        std::string err;
        if (!MapFormat::Parse(content.toStdString(), parsed, err))
        {
            outError = QString::fromStdString(err);
            return false;
        }

        QDir mapParent = QFileInfo(path).dir();
        if (mapParent.exists("entities.def") || mapParent.exists("textures"))
        {
            SetGameDirectory(mapParent.absolutePath());
        }
        else if (mapParent.cdUp())
        {
            if (mapParent.exists("entities.def") || mapParent.exists("textures"))
                SetGameDirectory(mapParent.absolutePath());
            else if (mapParent.exists("Game_Template/entities.def") || mapParent.exists("Game_Template/textures"))
                SetGameDirectory(mapParent.filePath("Game_Template"));
            else if (mapParent.exists("game_template/entities.def") || mapParent.exists("game_template/textures"))
                SetGameDirectory(mapParent.filePath("game_template"));
        }

        m_undoStack.clear();
        m_map = std::move(parsed);
        m_map.properties.erase("cordon_0");
        m_filePath = path;
        m_dirty = false;
        m_hasPendingBox = false;
        m_primitivePreviewSolids.clear();
        m_hasClipLine = false;
        m_selectedFace = FaceRef{};
        m_hiddenAutoVisgroups.clear();
        ClearSelection();
        RebuildGeometry();
        emit VisgroupsChanged();
        emit DocumentChanged();
        return true;
    }

    bool Document::SaveToFile(const QString& path, QString& outError)
    {
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        {
            outError = "Could not write file: " + path;
            return false;
        }

        std::string serialized = MapFormat::Serialize(m_map);
        QTextStream out(&f);
        out << QString::fromStdString(serialized);
        m_filePath = path;
        m_dirty = false;
        emit DocumentChanged();
        return true;
    }

    void Document::RebuildGeometry()
    {
        m_renderSolids.clear();
        for (const auto& s : m_map.worldSolids)
            m_renderSolids.push_back(BuildRenderSolid(s, 0));
        for (const auto& e : m_map.entities)
            for (const auto& s : e.solids)
                m_renderSolids.push_back(BuildRenderSolid(s, e.id));
    }

    void Document::NotifyGeometryUpdated()
    {
        RebuildGeometry();
        emit DocumentChanged();
    }

    void Document::NotifyThumbnailsReady()
    {
        emit ThumbnailsReady();
    }

    void Document::SetDirty(bool dirty)
    {
        m_dirty = dirty;
    }

    void Document::SetGridSize(float size)
    {
        const float snapped = NearestGridPreset(size);
        if (snapped != m_gridSize)
        {
            m_gridSize = snapped;
            emit GridChanged(m_gridSize);
        }
    }

    void Document::IncreaseGrid()
    {
        const auto& presets = GridPresets();
        const auto it = std::find(presets.begin(), presets.end(), m_gridSize);
        if (it != presets.end() && std::next(it) != presets.end())
            SetGridSize(*std::next(it));
    }

    void Document::DecreaseGrid()
    {
        const auto& presets = GridPresets();
        const auto it = std::find(presets.begin(), presets.end(), m_gridSize);
        if (it != presets.end() && it != presets.begin())
            SetGridSize(*std::prev(it));
    }

    void Document::SetActiveTool(EditorTool tool)
    {
        if (m_activeTool == tool)
            return;
        CancelSelectionDrag();
        m_activeTool = tool;
        if (tool != EditorTool::Block)
            ClearPendingBox();
        if (tool != EditorTool::Clip)
            ClearClipLine();
        if (tool != EditorTool::Polygon)
            ClearPolygonPoints();
        if (tool != EditorTool::FaceEdit)
        {
            m_selectedFace = FaceRef();
            m_selectedFaces.clear();
            emit FaceSelectionChanged();
        }
        emit ToolChanged(tool);
    }

    void Document::SetHandleMode2D(HandleMode2D mode)
    {
        if (m_handleMode2D == mode)
            return;
        m_handleMode2D = mode;
        if (mode == HandleMode2D::Rotate)
            SetGizmoMode(GizmoMode::Rotate);
        else if (mode == HandleMode2D::Shear)
            SetGizmoMode(GizmoMode::Scale);
        else
            SetGizmoMode(GizmoMode::Move);
        emit HandleMode2DChanged(mode);
    }

    void Document::CycleHandleMode2D()
    {
        SetHandleMode2D(static_cast<HandleMode2D>((static_cast<int>(m_handleMode2D) + 1) % 3));
    }

    void Document::SetGizmoMode(GizmoMode mode)
    {
        if (m_gizmoMode != mode)
        {
            m_gizmoMode = mode;
            emit GizmoModeChanged(mode);
        }
    }

    void Document::SetActivePrimitive(BrushPrimitive prim)
    {
        if (m_activePrimitive != prim)
        {
            m_activePrimitive = prim;
            ClearPrimitivePreview();
        }
    }
    void Document::SetPrimitiveSides(int sides)
    {
        m_primitiveSides = std::clamp(sides, 3, 64);
    }

    void Document::SetActiveMaterial(const std::string& mat)
    {
        if (!mat.empty() && m_activeMaterial != mat)
        {
            m_activeMaterial = mat;
            emit ActiveMaterialChanged(QString::fromStdString(mat));
        }
    }

    void Document::SetActiveEntityClass(const std::string& cls)
    {
        if (!cls.empty() && m_activeEntityClass != cls)
        {
            m_activeEntityClass = cls;
            emit ActiveEntityClassChanged(QString::fromStdString(cls));
        }
    }

    MapFormat::MapFile Document::MakeCompileMap()
    {
        MapFormat::MapFile out = m_map;
        std::vector<EditorCordon> cordons;
        for (const auto& c : GetCordons())
            if (c.active)
                cordons.push_back(c);
        auto intersects = [&](const glm::vec3& mn, const glm::vec3& mx)
        {
            for (const auto& c : cordons)
                if (mn.x <= c.maxs.x && mx.x >= c.mins.x && mn.y <= c.maxs.y && mx.y >= c.mins.y && mn.z <= c.maxs.z && mx.z >= c.mins.z)
                    return true;
            return false;
        };

        out.worldSolids.erase(std::remove_if(out.worldSolids.begin(), out.worldSolids.end(),
                                             [&](const MapFormat::MapSolid& s)
                                             {
                                                 const RenderSolid rs = BuildRenderSolid(s, 0);
                                                 return intersects(rs.mins, rs.maxs);
                                             }),
                              out.worldSolids.end());

        out.entities.erase(std::remove_if(out.entities.begin(), out.entities.end(),
                                          [&](const MapFormat::MapEntity& e)
                                          {
                                              if (!e.solids.empty())
                                              {
                                                  for (const auto& s : e.solids)
                                                  {
                                                      const RenderSolid rs = BuildRenderSolid(s, e.id);
                                                      if (intersects(rs.mins, rs.maxs))
                                                          return true;
                                                  }
                                                  return false;
                                              }
                                              glm::vec3 mn, mx;
                                              if (!GetEntityWorldBounds(e, mn, mx))
                                              {
                                                  mn = e.origin - glm::vec3(0.3f);
                                                  mx = e.origin + glm::vec3(0.3f);
                                              }
                                              return intersects(mn, mx);
                                          }),
                           out.entities.end());

        for (auto it = out.properties.begin(); it != out.properties.end();)
            if (it->first.rfind("cordon_", 0) == 0 || it->first.rfind("editor_", 0) == 0)
                it = out.properties.erase(it);
            else
                ++it;
        return out;
    }

    bool Document::GetEntityWorldBounds(const MapFormat::MapEntity& e, glm::vec3& outMin, glm::vec3& outMax)
    {
        if (e.className == "env_model" || e.className == "env_model_animated")
        {
            if (auto it = e.keyvalues.find("model"); it != e.keyvalues.end())
            {
                if (const auto* mesh = m_models.GetModel(it->second))
                {
                    float scale = 1.0f;
                    if (auto s1 = e.keyvalues.find("scale"); s1 != e.keyvalues.end() && !s1->second.empty())
                    {
                        try
                        {
                            scale = std::stof(s1->second);
                        }
                        catch (...)
                        {
                        }
                    }

                    glm::mat4 m = glm::translate(glm::mat4(1.0f), e.origin);
                    m = glm::rotate(m, glm::radians(e.angles.y), glm::vec3(0, 1, 0));
                    m = glm::rotate(m, glm::radians(e.angles.x), glm::vec3(1, 0, 0));
                    m = glm::rotate(m, glm::radians(e.angles.z), glm::vec3(0, 0, 1));
                    m = glm::scale(m, glm::vec3(scale));

                    outMin = glm::vec3(1e10f);
                    outMax = glm::vec3(-1e10f);
                    for (int i = 0; i < 8; ++i)
                    {
                        glm::vec3 c((i & 1) ? mesh->maxs.x : mesh->mins.x, (i & 2) ? mesh->maxs.y : mesh->mins.y,
                                    (i & 4) ? mesh->maxs.z : mesh->mins.z);
                        glm::vec3 wc = glm::vec3(m * glm::vec4(c, 1.0f));
                        outMin = glm::min(outMin, wc);
                        outMax = glm::max(outMax, wc);
                    }
                    return true;
                }
            }
        }
        float r = 0.3f;
        if (const auto* def = m_entityDefs.Find(e.className))
            r = std::max(0.25f, def->halfSize);
        outMin = e.origin - glm::vec3(r);
        outMax = e.origin + glm::vec3(r);
        return false;
    }

    uint32_t Document::AllocateNextId()
    {
        uint32_t maxId = 0;
        for (const auto& s : m_map.worldSolids)
            maxId = std::max(maxId, s.id);
        for (const auto& e : m_map.entities)
        {
            maxId = std::max(maxId, e.id);
            for (const auto& s : e.solids)
                maxId = std::max(maxId, s.id);
        }
        return maxId + 1;
    }

    uint32_t Document::AllocateNextGroupId() const
    {
        uint32_t maxId = 0;
        for (const auto& s : m_map.worldSolids)
            maxId = std::max(maxId, s.groupId);
        for (const auto& e : m_map.entities)
        {
            maxId = std::max(maxId, e.groupId);
            for (const auto& s : e.solids)
                maxId = std::max(maxId, s.groupId);
        }
        return maxId + 1;
    }
} // namespace Editor
