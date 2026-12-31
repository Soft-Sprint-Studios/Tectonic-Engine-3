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
#include "map_properties_dialog.h"
#include "document.h"
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QVBoxLayout>
#include <set>

namespace Editor
{
    MapPropertiesDialog::MapPropertiesDialog(Document* doc, QWidget* parent) : QDialog(parent), m_doc(doc)
    {
        setWindowTitle("Map Properties");
        resize(360, 120);

        auto* root = new QVBoxLayout(this);

        auto* form = new QFormLayout();
        m_skyCombo = new QComboBox(this);
        m_skyCombo->setEditable(true);
        form->addRow("Skybox Name:", m_skyCombo);
        root->addLayout(form);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        root->addWidget(buttons);

        connect(buttons, &QDialogButtonBox::accepted, this, &MapPropertiesDialog::ApplyAndAccept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        PopulateSkyboxes();
        LoadProperties();
    }

    void MapPropertiesDialog::PopulateSkyboxes()
    {
        m_skyCombo->clear();
        m_skyCombo->addItem("");

        QString gameDir = m_doc->GetMaterials().GetGameDirectory();
        if (gameDir.isEmpty())
            return;

        QDir skyDir(QDir(gameDir).filePath("textures/skybox"));
        if (!skyDir.exists())
            return;

        const QStringList suffixes = {"_right.dds", "_left.dds", "_top.dds", "_bottom.dds", "_front.dds", "_back.dds"};

        std::set<QString> skyNames;
        const QStringList files = skyDir.entryList({"*.dds", "*.DDS"}, QDir::Files);
        for (const QString& fileName : files)
        {
            for (const QString& suffix : suffixes)
            {
                if (fileName.endsWith(suffix, Qt::CaseInsensitive))
                {
                    skyNames.insert(fileName.left(fileName.size() - suffix.size()));
                    break;
                }
            }
        }

        for (const QString& name : skyNames)
            m_skyCombo->addItem(name);
    }

    void MapPropertiesDialog::LoadProperties()
    {
        const auto& props = m_doc->GetMap().properties;
        auto skyIt = props.find("skyname");
        m_skyCombo->setCurrentText(skyIt != props.end() ? QString::fromStdString(skyIt->second) : QString());
    }

    void MapPropertiesDialog::ApplyAndAccept()
    {
        auto& mapProps = m_doc->GetMapMutable().properties;
        std::string sky = m_skyCombo->currentText().trimmed().toStdString();
        if (mapProps["skyname"] != sky)
        {
            mapProps["skyname"] = sky;
            m_doc->SetDirty(true);
            m_doc->NotifyGeometryUpdated();
        }
        accept();
    }
} // namespace Editor
