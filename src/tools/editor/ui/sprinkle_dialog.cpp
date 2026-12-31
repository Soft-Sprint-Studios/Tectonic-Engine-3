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
#include "sprinkle_dialog.h"
#include "document.h"
#include <QCloseEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace Editor
{
    SprinkleDialog::SprinkleDialog(Document* doc, QWidget* parent) : QDialog(parent, Qt::Tool), m_doc(doc)
    {
        setWindowTitle("Entity Sprinkle");
        resize(340, 290);

        auto* root = new QVBoxLayout(this);
        auto* form = new QFormLayout();

        m_typeCombo = new QComboBox(this);
        m_modeCombo = new QComboBox(this);
        m_modeCombo->addItems({"Additive", "Replace", "Subtractive"});

        auto* denW = new QWidget(this);
        auto* denL = new QHBoxLayout(denW);
        denL->setContentsMargins(0, 0, 0, 0);
        m_densitySlider = new QSlider(Qt::Horizontal, denW);
        m_densitySlider->setRange(1, 100);
        m_densitySlider->setValue(45);
        m_densityLabel = new QLabel("45%", denW);
        m_densityLabel->setFixedWidth(36);
        denL->addWidget(m_densitySlider, 1);
        denL->addWidget(m_densityLabel);

        auto* offW = new QWidget(this);
        auto* offL = new QHBoxLayout(offW);
        offL->setContentsMargins(0, 0, 0, 0);
        m_offX = new QDoubleSpinBox(offW);
        m_offX->setRange(-64.0, 64.0);
        m_offX->setDecimals(2);
        m_offY = new QDoubleSpinBox(offW);
        m_offY->setRange(-64.0, 64.0);
        m_offY->setDecimals(2);
        offL->addWidget(m_offX);
        offL->addWidget(m_offY);

        auto* gridW = new QWidget(this);
        auto* gridL = new QHBoxLayout(gridW);
        gridL->setContentsMargins(0, 0, 0, 0);
        m_gridX = new QDoubleSpinBox(gridW);
        m_gridX->setRange(0.25, 64.0);
        m_gridX->setValue(2.0);
        m_gridY = new QDoubleSpinBox(gridW);
        m_gridY->setRange(0.25, 64.0);
        m_gridY->setValue(2.0);
        auto* useGridBtn = new QPushButton("Use Grid", gridW);
        gridL->addWidget(m_gridX);
        gridL->addWidget(m_gridY);
        gridL->addWidget(useGridBtn);

        m_useDefGrid = new QCheckBox("Use Grid Size from Definition", this);
        m_useDefGrid->setChecked(true);
        m_randomYaw = new QCheckBox("Random Yaw", this);
        m_randomYaw->setChecked(true);

        m_radiusSpin = new QDoubleSpinBox(this);
        m_radiusSpin->setRange(0.25, 32.0);
        m_radiusSpin->setValue(2.0);
        m_radiusSpin->setSingleStep(0.25);

        form->addRow("Type:", m_typeCombo);
        form->addRow("Mode:", m_modeCombo);
        form->addRow("Density:", denW);
        form->addRow("Grid Offset:", offW);
        form->addRow("Grid Size:", gridW);
        form->addRow("", m_useDefGrid);
        form->addRow("", m_randomYaw);
        form->addRow("Brush Radius (m):", m_radiusSpin);
        root->addLayout(form);

        connect(m_typeCombo, &QComboBox::currentTextChanged, this,
                [this](const QString& t)
                {
                    if (m_updating || t.isEmpty())
                        return;
                    m_doc->SetSprinkleType(t.toStdString());
                    if (m_useDefGrid->isChecked())
                    {
                        if (const auto* p = m_doc->GetSprinkleDefs().Find(t.toStdString()))
                        {
                            m_gridX->setValue(p->gridSize);
                            m_gridY->setValue(p->gridSize);
                        }
                    }
                });
        connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), m_doc, &Document::SetSprinkleMode);
        connect(m_densitySlider, &QSlider::valueChanged, this,
                [this](int v)
                {
                    m_densityLabel->setText(QString("%1%").arg(v));
                    m_doc->SetSprinkleDensity(v);
                });
        connect(m_offX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this]() { m_doc->SetSprinkleGridOffset({static_cast<float>(m_offX->value()), static_cast<float>(m_offY->value())}); });
        connect(m_offY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this]() { m_doc->SetSprinkleGridOffset({static_cast<float>(m_offX->value()), static_cast<float>(m_offY->value())}); });
        connect(m_gridX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this]() { m_doc->SetSprinkleGridSize({static_cast<float>(m_gridX->value()), static_cast<float>(m_gridY->value())}); });
        connect(m_gridY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this]() { m_doc->SetSprinkleGridSize({static_cast<float>(m_gridX->value()), static_cast<float>(m_gridY->value())}); });
        connect(useGridBtn, &QPushButton::clicked, this,
                [this]()
                {
                    m_useDefGrid->setChecked(false);
                    m_gridX->setValue(m_doc->GetGridSize());
                    m_gridY->setValue(m_doc->GetGridSize());
                });
        connect(m_useDefGrid, &QCheckBox::toggled, this,
                [this](bool chk)
                {
                    m_gridX->setEnabled(!chk);
                    m_gridY->setEnabled(!chk);
                    m_doc->SetSprinkleUseDefGrid(chk);
                    if (chk)
                    {
                        if (const auto* p = m_doc->GetSprinkleDefs().Find(m_typeCombo->currentText().toStdString()))
                        {
                            m_gridX->setValue(p->gridSize);
                            m_gridY->setValue(p->gridSize);
                        }
                    }
                });
        connect(m_randomYaw, &QCheckBox::toggled, m_doc, &Document::SetSprinkleRandomYaw);
        connect(m_radiusSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this](double v) { m_doc->SetSprinkleRadius(static_cast<float>(v)); });

        connect(m_doc, &Document::GameDirectoryChanged, this, &SprinkleDialog::RefreshPresets);
        m_gridX->setEnabled(false);
        m_gridY->setEnabled(false);
        RefreshPresets();
    }

    void SprinkleDialog::RefreshPresets()
    {
        m_updating = true;
        m_typeCombo->clear();
        QStringList names = m_doc->GetSprinkleDefs().GetPresetNames();
        if (names.isEmpty())
            names << "Current Entity";
        m_typeCombo->addItems(names);
        QString cur = QString::fromStdString(m_doc->GetSprinkleType());
        if (names.contains(cur))
            m_typeCombo->setCurrentText(cur);
        else
            m_doc->SetSprinkleType(m_typeCombo->currentText().toStdString());

        if (const auto* p = m_doc->GetSprinkleDefs().Find(m_typeCombo->currentText().toStdString()))
        {
            m_gridX->setValue(p->gridSize);
            m_gridY->setValue(p->gridSize);
        }
        m_updating = false;
    }

    void SprinkleDialog::closeEvent(QCloseEvent* event)
    {
        if (m_doc->GetActiveTool() == EditorTool::Sprinkle)
            m_doc->SetActiveTool(EditorTool::Select);
        QDialog::closeEvent(event);
    }
} // namespace Editor
