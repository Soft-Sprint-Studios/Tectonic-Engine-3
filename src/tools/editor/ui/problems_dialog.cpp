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
#include "problems_dialog.h"
#include "document.h"
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <map>
#include <set>

namespace Editor
{
    ProblemsDialog::ProblemsDialog(Document* doc, QWidget* parent) : QDialog(parent), m_doc(doc)
    {
        setWindowTitle("Check for Problems");
        resize(560, 380);

        auto* root = new QVBoxLayout(this);
        m_list = new QListWidget(this);
        root->addWidget(m_list, 1);

        auto* row = new QHBoxLayout();
        auto* recheckBtn = new QPushButton("Re-check", this);
        auto* closeBtn = new QPushButton("Close", this);
        row->addWidget(recheckBtn);
        row->addStretch(1);
        row->addWidget(closeBtn);
        root->addLayout(row);

        connect(recheckBtn, &QPushButton::clicked, this, &ProblemsDialog::RunCheck);
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
        connect(m_list, &QListWidget::itemSelectionChanged, this, &ProblemsDialog::OnItemSelected);

        RunCheck();
    }

    void ProblemsDialog::RunCheck()
    {
        m_list->clear();
        const auto& map = m_doc->GetMap();

        auto addIssue = [&](const QString& text, uint32_t solidId, uint32_t entId)
        {
            auto* item = new QListWidgetItem(text, m_list);
            item->setData(Qt::UserRole, solidId);
            item->setData(Qt::UserRole + 1, entId);
        };

        for (const auto& s : map.worldSolids)
        {
            if (s.faces.size() < 4)
                addIssue(QString("Solid #%1: Invalid brush (< 4 faces: %2)").arg(s.id).arg(s.faces.size()), s.id, 0);

            for (size_t fi = 0; fi < s.faces.size(); ++fi)
            {
                const auto& f = s.faces[fi];
                if (f.vertices.size() < 3)
                    addIssue(QString("Solid #%1 face %2: Degenerate face (< 3 vertices)").arg(s.id).arg(fi), s.id, 0);
                if (glm::length(f.normal) < 0.1f)
                    addIssue(QString("Solid #%1 face %2: Zero normal").arg(s.id).arg(fi), s.id, 0);
                if (f.material.empty())
                    addIssue(QString("Solid #%1 face %2: Empty material name").arg(s.id).arg(fi), s.id, 0);
            }
        }

        bool hasPlayerStart = false;
        std::map<std::string, int> targetNames;
        std::set<std::string> knownNames;
        for (const auto& e : map.entities)
        {
            if (e.className == "info_player_start")
                hasPlayerStart = true;
            auto it = e.keyvalues.find("targetname");
            if (it != e.keyvalues.end() && !it->second.empty())
            {
                knownNames.insert(it->second);
                targetNames[it->second]++;
            }
        }

        if (!hasPlayerStart)
            addIssue("Map: No info_player_start entity found", 0, 0);

        for (const auto& [tn, count] : targetNames)
            if (count > 1)
                addIssue(QString("Duplicate targetname '%1' used by %2 entities").arg(QString::fromStdString(tn)).arg(count), 0, 0);

        const std::vector<std::string> refKeys = {"target", "LightningEnd", "CableEnd", "camera", "parentname"};
        for (const auto& e : map.entities)
        {
            for (const auto& rk : refKeys)
            {
                auto it = e.keyvalues.find(rk);
                if (it != e.keyvalues.end() && !it->second.empty() && !knownNames.count(it->second))
                {
                    addIssue(QString("%1 #%2: Key '%3' references missing entity '%4'")
                                 .arg(QString::fromStdString(e.className))
                                 .arg(e.id)
                                 .arg(QString::fromStdString(rk), QString::fromStdString(it->second)),
                             0, e.id);
                }
            }
            for (const auto& [outName, io] : e.outputs)
            {
                if (!io.targetEntity.empty() && !knownNames.count(io.targetEntity))
                {
                    addIssue(QString("%1 #%2: Output '%3' targets missing entity '%4'")
                                 .arg(QString::fromStdString(e.className))
                                 .arg(e.id)
                                 .arg(QString::fromStdString(outName), QString::fromStdString(io.targetEntity)),
                             0, e.id);
                }
            }
            if (e.className == "env_model" || e.className == "env_model_animated")
            {
                auto it = e.keyvalues.find("model");
                if (it == e.keyvalues.end() || it->second.empty())
                    addIssue(QString("%1 #%2: Missing 'model' path").arg(QString::fromStdString(e.className)).arg(e.id), 0, e.id);
            }
        }

        if (m_list->count() == 0)
            addIssue("No problems were found.", 0, 0);
    }

    void ProblemsDialog::OnItemSelected()
    {
        auto* item = m_list->currentItem();
        if (!item)
            return;
        uint32_t sid = item->data(Qt::UserRole).toUInt();
        uint32_t eid = item->data(Qt::UserRole + 1).toUInt();
        if (sid != 0)
            m_doc->SelectSingleSolid(sid);
        else if (eid != 0)
            m_doc->SelectSingleEntity(eid);
    }
} // namespace Editor
