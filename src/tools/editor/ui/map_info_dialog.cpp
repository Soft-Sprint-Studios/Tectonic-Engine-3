/* SPDX-License-Identifier: 0BSD */
#include "map_info_dialog.h"
#include "document.h"
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <set>

namespace Editor
{
    MapInfoDialog::MapInfoDialog(Document* doc, QWidget* parent) : QDialog(parent)
    {
        setWindowTitle("Map Information");
        resize(380, 420);

        const auto& map = doc->GetMap();
        size_t totalFaces = 0;
        std::set<std::string> usedMaterials;

        for (const auto& s : map.worldSolids)
        {
            totalFaces += s.faces.size();
            for (const auto& f : s.faces)
                if (!f.material.empty())
                    usedMaterials.insert(f.material);
        }

        size_t pointEnts = 0, solidEnts = 0, lightEnts = 0;
        for (const auto& e : map.entities)
        {
            if (e.solids.empty())
            {
                ++pointEnts;
            }
            else
            {
                ++solidEnts;
                for (const auto& s : e.solids)
                {
                    totalFaces += s.faces.size();
                    for (const auto& f : s.faces)
                        if (!f.material.empty())
                            usedMaterials.insert(f.material);
                }
            }
            if (e.className.rfind("light", 0) == 0)
                ++lightEnts;
        }

        auto* root = new QVBoxLayout(this);
        auto* form = new QFormLayout();
        form->addRow("World Solids:", new QLabel(QString::number(map.worldSolids.size()), this));
        form->addRow("Total Faces:", new QLabel(QString::number(totalFaces), this));
        form->addRow("Point Entities:", new QLabel(QString::number(pointEnts), this));
        form->addRow("Brush Entities:", new QLabel(QString::number(solidEnts), this));
        form->addRow("Lights:", new QLabel(QString::number(lightEnts), this));
        form->addRow("Visgroups:", new QLabel(QString::number(map.visgroups.size()), this));
        form->addRow("Unique Materials:", new QLabel(QString::number(usedMaterials.size()), this));
        root->addLayout(form);

        root->addWidget(new QLabel("Materials Used:", this));
        auto* matList = new QListWidget(this);
        for (const auto& m : usedMaterials)
            matList->addItem(QString::fromStdString(m));
        root->addWidget(matList, 1);

        auto* closeBtn = new QPushButton("Close", this);
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
        root->addWidget(closeBtn, 0, Qt::AlignRight);
    }
} // namespace Editor
