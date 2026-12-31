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
#include "commands.h"
#include "displacement_sew.h"
#include <QMessageBox>
#include <QWidget>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <unordered_map>
#include <QStringList>

namespace Editor
{
    namespace
    {
        QString SanitizePrefabName(const QString& name)
        {
            QString safe;
            for (QChar c : name.trimmed())
                if (c.isLetterOrNumber() || c == '_' || c == '-')
                    safe += c;
                else
                    safe += '_';
            return safe.isEmpty() ? QString("prefab") : safe;
        }

        QString VecToString(const glm::vec3& v)
        {
            return QString("%1 %2 %3").arg(v.x, 0, 'g', 9).arg(v.y, 0, 'g', 9).arg(v.z, 0, 'g', 9);
        }

        bool ParseVec(const std::string& text, glm::vec3& out)
        {
            const QStringList parts = QString::fromStdString(text).split(' ', Qt::SkipEmptyParts);
            if (parts.size() != 3)
                return false;
            bool okX = false, okY = false, okZ = false;
            const float x = parts[0].toFloat(&okX);
            const float y = parts[1].toFloat(&okY);
            const float z = parts[2].toFloat(&okZ);
            if (!okX || !okY || !okZ)
                return false;
            out = glm::vec3(x, y, z);
            return true;
        }
    } // namespace

    QString Document::PrefabDirectory() const
    {
        const QString gameDir = m_materials.GetGameDirectory();
        if (!gameDir.isEmpty())
            return QDir(gameDir).filePath("maps/prefabs");
        if (!m_filePath.isEmpty())
            return QFileInfo(m_filePath).dir().filePath("prefabs");
        return QDir::current().filePath("maps/prefabs");
    }

    QStringList Document::GetPrefabNames() const
    {
        QStringList names;
        const QDir dir(PrefabDirectory());
        const auto files = dir.entryInfoList(QStringList() << "*.map", QDir::Files, QDir::Name);
        for (const auto& info : files)
            names.push_back(info.completeBaseName());
        return names;
    }

    bool Document::CreatePrefabFromSelection(const QString& name, QString& outError)
    {
        if (m_selectedSolids.empty() && m_selectedEntities.empty())
        {
            outError = "Select solids or entities first.";
            return false;
        }

        glm::vec3 bMin, bMax;
        if (!GetSelectionBounds(bMin, bMax))
        {
            outError = "Could not determine selection bounds.";
            return false;
        }

        std::set<uint32_t> entityIds = m_selectedEntities;
        for (const auto& e : m_map.entities)
        {
            for (const auto& s : e.solids)
                if (m_selectedSolids.count(s.id))
                    entityIds.insert(e.id);
        }

        MapFormat::MapFile prefab;
        prefab.version = 1;
        prefab.properties["prefab_center"] = VecToString((bMin + bMax) * 0.5f).toStdString();
        prefab.properties["prefab_min"] = VecToString(bMin).toStdString();
        prefab.properties["prefab_max"] = VecToString(bMax).toStdString();

        for (const auto& s : m_map.worldSolids)
        {
            if (!m_selectedSolids.count(s.id))
                continue;
            auto copy = s;
            copy.visgroupId = 0;
            prefab.worldSolids.push_back(std::move(copy));
        }
        for (const auto& e : m_map.entities)
        {
            if (!entityIds.count(e.id))
                continue;
            auto copy = e;
            copy.visgroupId = 0;
            for (auto& s : copy.solids)
                s.visgroupId = 0;
            prefab.entities.push_back(std::move(copy));
        }

        if (prefab.worldSolids.empty() && prefab.entities.empty())
        {
            outError = "The selection contains no prefab geometry.";
            return false;
        }

        QDir dir(PrefabDirectory());
        if (!dir.exists() && !dir.mkpath("."))
        {
            outError = "Could not create prefab directory: " + dir.absolutePath();
            return false;
        }

        const QString path = dir.filePath(SanitizePrefabName(name) + ".map");
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            outError = "Could not write prefab: " + path;
            return false;
        }
        const std::string data = MapFormat::Serialize(prefab);
        if (file.write(data.data(), static_cast<qint64>(data.size())) != static_cast<qint64>(data.size()))
        {
            outError = "Could not write prefab data: " + path;
            return false;
        }

        emit PrefabsChanged();
        return true;
    }

    bool Document::LoadPrefab(const QString& name, QString& outError)
    {
        const QString safeName = SanitizePrefabName(name);
        const QString path = QDir(PrefabDirectory()).filePath(safeName + ".map");
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            outError = "Could not open prefab: " + path;
            return false;
        }

        MapFormat::MapFile parsed;
        std::string parseError;
        if (!MapFormat::Parse(file.readAll().toStdString(), parsed, parseError))
        {
            outError = "Could not parse prefab: " + QString::fromStdString(parseError);
            return false;
        }

        m_prefabSolids = std::move(parsed.worldSolids);
        m_prefabEntities = std::move(parsed.entities);
        if (m_prefabSolids.empty() && m_prefabEntities.empty())
        {
            outError = "Prefab contains no geometry.";
            return false;
        }

        const bool haveBounds = ParseVec(parsed.properties["prefab_min"], m_prefabMin) &&
                                ParseVec(parsed.properties["prefab_max"], m_prefabMax) &&
                                ParseVec(parsed.properties["prefab_center"], m_prefabCenter);
        if (!haveBounds)
        {
            glm::vec3 mn(1e10f), mx(-1e10f);
            bool any = false;
            auto includeSolid = [&](const MapFormat::MapSolid& s, uint32_t entityId)
            {
                const RenderSolid rs = BuildRenderSolid(s, entityId);
                if (rs.faces.empty())
                    return;
                mn = glm::min(mn, rs.mins);
                mx = glm::max(mx, rs.maxs);
                any = true;
            };
            for (const auto& s : m_prefabSolids)
                includeSolid(s, 0);
            for (const auto& e : m_prefabEntities)
            {
                for (const auto& s : e.solids)
                    includeSolid(s, e.id);
                if (e.solids.empty())
                {
                    mn = glm::min(mn, e.origin - glm::vec3(0.3f));
                    mx = glm::max(mx, e.origin + glm::vec3(0.3f));
                    any = true;
                }
            }
            if (!any)
            {
                outError = "Could not determine prefab bounds.";
                return false;
            }
            m_prefabMin = mn;
            m_prefabMax = mx;
            m_prefabCenter = (mn + mx) * 0.5f;
        }

        m_activePrefab = safeName;
        glm::vec3 placementCenter(0.0f);
        if (m_hasPendingBox)
        {
            placementCenter = (m_pendingMin + m_pendingMax) * 0.5f;
        }
        else
        {
            glm::vec3 bMin, bMax;
            if (GetSelectionBounds(bMin, bMax))
                placementCenter = (bMin + bMax) * 0.5f;
        }
        const glm::vec3 offset = placementCenter - m_prefabCenter;
        SetActiveTool(EditorTool::Block);
        SetPendingBox(m_prefabMin + offset, m_prefabMax + offset);
        return true;
    }

    void Document::ClearActivePrefab()
    {
        m_prefabSolids.clear();
        m_prefabEntities.clear();
        m_prefabCenter = glm::vec3(0.0f);
        m_prefabMin = glm::vec3(0.0f);
        m_prefabMax = glm::vec3(0.0f);
        m_activePrefab.clear();
    }

    void Document::PlaceActivePrefab(const glm::vec3& newMin, const glm::vec3& newMax)
    {
        if (m_prefabSolids.empty() && m_prefabEntities.empty())
            return;

        const glm::vec3 bMin = glm::min(newMin, newMax);
        const glm::vec3 bMax = glm::max(newMin, newMax);
        const glm::vec3 oldMin = m_prefabMin;
        const glm::vec3 oldMax = m_prefabMax;
        auto mapPoint = [&](const glm::vec3& p)
        {
            glm::vec3 out = p;
            for (int axis = 0; axis < 3; ++axis)
            {
                const float oldSize = oldMax[axis] - oldMin[axis];
                if (std::abs(oldSize) > 1e-5f)
                {
                    const float t = (p[axis] - oldMin[axis]) / oldSize;
                    out[axis] = bMin[axis] + t * (bMax[axis] - bMin[axis]);
                }
                else
                {
                    out[axis] = p[axis] + (bMin[axis] - oldMin[axis]);
                }
            }
            return out;
        };

        uint32_t nextId = AllocateNextId();
        std::vector<MapFormat::MapSolid> newSolids;
        std::vector<MapFormat::MapEntity> newEnts;
        std::unordered_map<std::string, std::string> targetNames;

        for (auto s : m_prefabSolids)
        {
            s.id = nextId++;
            s.visgroupId = 0;
            ResizeSolid(s, oldMin, oldMax, bMin, bMax);
            newSolids.push_back(std::move(s));
        }
        for (auto e : m_prefabEntities)
        {
            e.id = nextId++;
            e.visgroupId = 0;
            auto targetIt = e.keyvalues.find("targetname");
            if (targetIt != e.keyvalues.end() && !targetIt->second.empty())
            {
                const std::string oldName = targetIt->second;
                const std::string newName = oldName + "_" + std::to_string(e.id);
                targetNames[oldName] = newName;
                targetIt->second = newName;
            }
            e.origin = mapPoint(e.origin);
            for (auto& s : e.solids)
            {
                s.id = nextId++;
                s.visgroupId = 0;
                ResizeSolid(s, oldMin, oldMax, bMin, bMax);
            }
            newEnts.push_back(std::move(e));
        }

        for (auto& e : newEnts)
        {
            for (auto& [key, value] : e.keyvalues)
            {
                if (key == "targetname" || (key != "target" && key != "parentname"))
                    continue;
                const auto it = targetNames.find(value);
                if (it != targetNames.end())
                    value = it->second;
            }
            for (auto& output : e.outputs)
            {
                const auto it = targetNames.find(output.second.targetEntity);
                if (it != targetNames.end())
                    output.second.targetEntity = it->second;
            }
        }

        m_undoStack.push(new AddObjectsCommand(this, "Place Prefab: " + m_activePrefab, std::move(newSolids), std::move(newEnts)));
    }
} // namespace Editor
