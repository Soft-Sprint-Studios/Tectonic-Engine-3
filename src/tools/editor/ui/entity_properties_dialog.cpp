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
#include "entity_properties_dialog.h"
#include "commands.h"
#include "document.h"
#include "texture_browser_dialog.h"
#include "model_browser_dialog.h"
#include "color_picker_dialog.h"
#include "sound_browser_dialog.h"
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <set>
#include <sstream>

namespace Editor
{
    namespace
    {
        QStringList GatherTargetNames(const MapFormat::MapFile& map)
        {
            std::set<std::string> names;
            for (const auto& e : map.entities)
            {
                auto it = e.keyvalues.find("targetname");
                if (it != e.keyvalues.end() && !it->second.empty())
                    names.insert(it->second);
            }
            QStringList out;
            for (const auto& n : names)
                out.push_back(QString::fromStdString(n));
            return out;
        }

        void ClearLayout(QLayout* layout)
        {
            while (QLayoutItem* item = layout->takeAt(0))
            {
                if (QWidget* w = item->widget())
                    w->deleteLater();
                if (QLayout* sub = item->layout())
                    ClearLayout(sub);
                delete item;
            }
        }
    } // namespace

    EntityPropertiesDialog::EntityPropertiesDialog(Document* doc, QWidget* parent) : QDialog(parent), m_doc(doc)
    {
        setWindowTitle("Object Properties");
        resize(580, 520);

        auto* root = new QVBoxLayout(this);

        auto* topForm = new QFormLayout();
        m_classCombo = new QComboBox(this);
        m_classCombo->setEditable(true);
        topForm->addRow("Class:", m_classCombo);
        root->addLayout(topForm);

        auto* topBtnRow = new QHBoxLayout();
        topBtnRow->addStretch(1);
        m_pointAtBtn = new QPushButton("Point At...", this);
        topBtnRow->addWidget(m_pointAtBtn);
        root->addLayout(topBtnRow);
        connect(m_pointAtBtn, &QPushButton::clicked, this, &EntityPropertiesDialog::PointAtRequested);

        auto* tabs = new QTabWidget(this);

        auto* classScroll = new QScrollArea(tabs);
        classScroll->setWidgetResizable(true);
        classScroll->setFrameShape(QFrame::NoFrame);
        m_fieldsContainer = new QWidget(classScroll);
        m_fieldsForm = new QFormLayout(m_fieldsContainer);
        m_fieldsForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        classScroll->setWidget(m_fieldsContainer);
        tabs->addTab(classScroll, "Class Info");

        auto* outPage = new QWidget(tabs);
        auto* outL = new QVBoxLayout(outPage);

        m_outTable = new QTableWidget(0, 6, outPage);
        m_outTable->setHorizontalHeaderLabels({"Output", "Target", "Input", "Parameter", "Delay", "Once"});
        m_outTable->horizontalHeader()->setStretchLastSection(true);
        m_outTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_outTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_outTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_outTable->verticalHeader()->setVisible(false);
        outL->addWidget(m_outTable, 1);

        auto* outEdBox = new QGroupBox("Output Settings", outPage);
        auto* oeForm = new QFormLayout(outEdBox);
        m_outNameCombo = new QComboBox(outEdBox);
        m_outNameCombo->setEditable(true);
        m_outTargetCombo = new QComboBox(outEdBox);
        m_outTargetCombo->setEditable(true);
        m_outInputCombo = new QComboBox(outEdBox);
        m_outInputCombo->setEditable(true);
        m_outParamEdit = new QLineEdit(outEdBox);
        m_outDelaySpin = new QDoubleSpinBox(outEdBox);
        m_outDelaySpin->setRange(0.0, 9999.0);
        m_outDelaySpin->setDecimals(2);
        m_outDelaySpin->setSingleStep(0.1);
        m_outOnceCheck = new QCheckBox("Fire once only", outEdBox);
        oeForm->addRow("My output named:", m_outNameCombo);
        oeForm->addRow("Target entity:", m_outTargetCombo);
        oeForm->addRow("Via this input:", m_outInputCombo);
        oeForm->addRow("Parameter:", m_outParamEdit);
        oeForm->addRow("Delay (sec):", m_outDelaySpin);
        oeForm->addRow("", m_outOnceCheck);
        outL->addWidget(outEdBox);

        auto* outBtns = new QHBoxLayout();
        auto* addOutBtn = new QPushButton("Add", outPage);
        auto* copyOutBtn = new QPushButton("Copy", outPage);
        auto* pasteOutBtn = new QPushButton("Paste", outPage);
        auto* delOutBtn = new QPushButton("Delete", outPage);
        outBtns->addWidget(addOutBtn);
        outBtns->addWidget(copyOutBtn);
        outBtns->addWidget(pasteOutBtn);
        outBtns->addWidget(delOutBtn);
        outBtns->addStretch(1);
        outL->addLayout(outBtns);
        tabs->addTab(outPage, "Outputs");

        auto* flagScroll = new QScrollArea(tabs);
        flagScroll->setWidgetResizable(true);
        flagScroll->setFrameShape(QFrame::NoFrame);
        m_flagsContainer = new QWidget(flagScroll);
        new QVBoxLayout(m_flagsContainer);
        flagScroll->setWidget(m_flagsContainer);
        tabs->addTab(flagScroll, "Flags");

        auto* vgPage = new QWidget(tabs);
        auto* vgL = new QVBoxLayout(vgPage);
        m_vgList = new QListWidget(vgPage);
        vgL->addWidget(m_vgList, 1);
        auto* vgBtnRow = new QHBoxLayout();
        auto* vgNewBtn = new QPushButton("New", vgPage);
        auto* vgDeleteBtn = new QPushButton("Delete", vgPage);
        vgNewBtn->setMaximumWidth(80);
        vgDeleteBtn->setMaximumWidth(80);
        vgBtnRow->addWidget(vgNewBtn);
        vgBtnRow->addWidget(vgDeleteBtn);
        vgBtnRow->addStretch(1);
        vgL->addLayout(vgBtnRow);
        tabs->addTab(vgPage, "Visgroups");

        connect(m_vgList, &QListWidget::itemChanged, this,
                [this](QListWidgetItem* item)
                {
                    uint32_t vgId = item->data(Qt::UserRole).toUInt();
                    bool member = item->checkState() == Qt::Checked;
                    if (m_brushMode)
                        m_doc->SetSolidVisgroup(m_solidId, member ? vgId : 0);
                    else if (m_entityId != 0)
                        m_doc->SetEntityVisgroup(m_entityId, member ? vgId : 0);
                    RefreshVisgroups();
                });
        connect(vgNewBtn, &QPushButton::clicked, this,
                [this]()
                {
                    bool ok = false;
                    QString name = QInputDialog::getText(this, "New Visgroup", "Visgroup Name:", QLineEdit::Normal, "Group", &ok);
                    if (ok && !name.trimmed().isEmpty())
                    {
                        uint32_t id = m_doc->CreateVisgroup(name.trimmed().toStdString());
                        if (m_brushMode)
                            m_doc->SetSolidVisgroup(m_solidId, id);
                        else if (m_entityId != 0)
                            m_doc->SetEntityVisgroup(m_entityId, id);
                        RefreshVisgroups();
                    }
                });

        connect(vgDeleteBtn, &QPushButton::clicked, this,
                [this]()
                {
                    auto* item = m_vgList->currentItem();
                    if (!item)
                        return;
                    m_doc->DeleteVisgroup(item->data(Qt::UserRole).toUInt());
                    RefreshVisgroups();
                });

        root->addWidget(tabs, 1);

        auto* bottomRow = new QHBoxLayout();
        m_moveToWorldBtn = new QPushButton("Move to World", this);
        bottomRow->addWidget(m_moveToWorldBtn);
        bottomRow->addStretch(1);
        auto* applyBtn = new QPushButton("Apply", this);
        auto* okBtn = new QPushButton("OK", this);
        auto* cancelBtn = new QPushButton("Cancel", this);
        bottomRow->addWidget(applyBtn);
        bottomRow->addWidget(okBtn);
        bottomRow->addWidget(cancelBtn);
        root->addLayout(bottomRow);

        connect(m_classCombo, &QComboBox::currentTextChanged, this,
                [this](const QString& cls)
                {
                    if (!cls.trimmed().isEmpty())
                        RebuildClassFields(cls.trimmed().toStdString());
                });

        connect(m_outTable, &QTableWidget::currentCellChanged, this,
                [this](int row, int, int, int)
                {
                    if (m_updatingOut || row < 0 || row >= static_cast<int>(m_workingOutputs.size()))
                        return;
                    m_updatingOut = true;
                    const auto& [name, io] = m_workingOutputs[row];
                    m_outNameCombo->setCurrentText(QString::fromStdString(name));
                    m_outTargetCombo->setCurrentText(QString::fromStdString(io.targetEntity));
                    RefreshInputChoicesForTarget(QString::fromStdString(io.targetEntity));
                    m_outInputCombo->setCurrentText(QString::fromStdString(io.input));
                    m_outParamEdit->setText(QString::fromStdString(io.parameter));
                    m_outDelaySpin->setValue(io.delay);
                    m_outOnceCheck->setChecked(io.timesToFire == 1);
                    m_updatingOut = false;
                });

        auto commitSelectedOutRow = [this]()
        {
            if (m_updatingOut)
                return;
            int r = m_outTable->currentRow();
            if (r < 0 || r >= static_cast<int>(m_workingOutputs.size()))
                return;
            auto& entry = m_workingOutputs[r];
            entry.first = m_outNameCombo->currentText().trimmed().toStdString();
            entry.second.targetEntity = m_outTargetCombo->currentText().trimmed().toStdString();
            entry.second.input = m_outInputCombo->currentText().trimmed().toStdString();
            entry.second.parameter = m_outParamEdit->text().toStdString();
            entry.second.delay = static_cast<float>(m_outDelaySpin->value());
            entry.second.timesToFire = m_outOnceCheck->isChecked() ? 1 : -1;
            m_updatingOut = true;
            m_outTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(entry.first)));
            m_outTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(entry.second.targetEntity)));
            m_outTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(entry.second.input)));
            m_outTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(entry.second.parameter)));
            m_outTable->setItem(r, 4, new QTableWidgetItem(QString::number(entry.second.delay, 'f', 2)));
            m_outTable->setItem(r, 5, new QTableWidgetItem(entry.second.timesToFire == 1 ? "Yes" : "No"));
            m_updatingOut = false;
        };

        connect(m_outNameCombo, &QComboBox::currentTextChanged, this, commitSelectedOutRow);
        connect(m_outTargetCombo, &QComboBox::currentTextChanged, this,
                [this, commitSelectedOutRow](const QString& t)
                {
                    RefreshInputChoicesForTarget(t);
                    commitSelectedOutRow();
                });
        connect(m_outInputCombo, &QComboBox::currentTextChanged, this, commitSelectedOutRow);
        connect(m_outParamEdit, &QLineEdit::textChanged, this, commitSelectedOutRow);
        connect(m_outDelaySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, commitSelectedOutRow);
        connect(m_outOnceCheck, &QCheckBox::toggled, this, commitSelectedOutRow);

        connect(addOutBtn, &QPushButton::clicked, this, &EntityPropertiesDialog::AddOutput);
        connect(copyOutBtn, &QPushButton::clicked, this, &EntityPropertiesDialog::CopySelectedOutput);
        connect(pasteOutBtn, &QPushButton::clicked, this, &EntityPropertiesDialog::PasteOutput);
        connect(delOutBtn, &QPushButton::clicked, this, &EntityPropertiesDialog::DeleteSelectedOutput);

        connect(m_moveToWorldBtn, &QPushButton::clicked, this,
                [this]()
                {
                    m_doc->MoveSelectedEntitiesToWorld();
                    accept();
                });
        connect(applyBtn, &QPushButton::clicked, this, &EntityPropertiesDialog::ApplyChanges);
        connect(okBtn, &QPushButton::clicked, this,
                [this]()
                {
                    ApplyChanges();
                    accept();
                });
        connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

        connect(m_doc, &Document::SelectionChanged, this, &EntityPropertiesDialog::LoadFromSelection);
        LoadFromSelection();
    }

    void EntityPropertiesDialog::RefreshVisgroups()
    {
        if (!m_vgList)
            return;
        m_vgList->blockSignals(true);
        m_vgList->clear();
        uint32_t currentVg = 0;
        if (m_brushMode)
        {
            if (const auto* s = m_doc->FindSolid(m_solidId))
                currentVg = s->visgroupId;
        }
        else
        {
            for (const auto& e : m_doc->GetMap().entities)
            {
                if (e.id == m_entityId)
                {
                    currentVg = e.visgroupId;
                    break;
                }
            }
        }
        for (const auto& vg : m_doc->GetMap().visgroups)
        {
            auto* item = new QListWidgetItem(QString::fromStdString(vg.name), m_vgList);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(currentVg == vg.id ? Qt::Checked : Qt::Unchecked);
            item->setData(Qt::UserRole, vg.id);
        }
        m_vgList->blockSignals(false);
    }

    void EntityPropertiesDialog::LoadFromSelection()
    {
        m_entityId = 0;
        m_solidId = 0;
        m_brushMode = false;
        auto* tabs = findChild<QTabWidget*>();
        const auto& selE = m_doc->GetSelectedEntities();
        const auto& selS = m_doc->GetSelectedSolids();
        if (selE.empty())
        {
            if (selS.empty())
            {
                setWindowTitle("Object Properties (No Selection)");
                return;
            }
            m_brushMode = true;
            m_solidId = *selS.begin();
            setWindowTitle("Object Properties (Brush)");
            m_classCombo->blockSignals(true);
            m_classCombo->clear();
            m_classCombo->addItem(QString());
            m_classCombo->setCurrentText(QString());
            m_classCombo->blockSignals(false);
            if (tabs)
                for (int i = 0; i < tabs->count(); ++i)
                    tabs->setTabVisible(i, tabs->tabText(i) == "Visgroups");
            if (m_pointAtBtn)
                m_pointAtBtn->hide();
            m_moveToWorldBtn->hide();
            RefreshVisgroups();
            return;
        }
        if (tabs)
            for (int i = 0; i < tabs->count(); ++i)
                tabs->setTabVisible(i, true);
        if (m_pointAtBtn)
            m_pointAtBtn->show();
        m_moveToWorldBtn->show();

        m_entityId = *selE.begin();
        for (const auto& e : m_doc->GetMap().entities)
        {
            if (e.id != m_entityId)
                continue;

            m_workingKV.clear();
            for (const auto& [k, v] : e.keyvalues)
                m_workingKV[k] = v;
            m_workingOutputs = e.outputs;
            m_workingFlags = 0;
            if (auto it = m_workingKV.find("spawnflags"); it != m_workingKV.end() && !it->second.empty())
            {
                try
                {
                    m_workingFlags = std::stoi(it->second);
                }
                catch (...)
                {
                }
            }

            setWindowTitle(QString("Object Properties: %1").arg(QString::fromStdString(e.className)));
            QStringList classes =
                e.solids.empty() ? m_doc->GetEntityDefs().GetPointClassNames() : m_doc->GetEntityDefs().GetSolidClassNames();
            m_classCombo->blockSignals(true);
            m_classCombo->clear();
            QString curCls = QString::fromStdString(e.className);
            if (!classes.contains(curCls))
                m_classCombo->addItem(curCls);
            m_classCombo->addItems(classes);
            m_classCombo->setCurrentText(curCls);
            m_classCombo->blockSignals(false);

            RebuildClassFields(e.className);

            m_originEdit->setText(QString("%1 %2 %3").arg(e.origin.x).arg(e.origin.y).arg(e.origin.z));
            m_anglesEdit->setText(QString("%1 %2 %3").arg(e.angles.x).arg(e.angles.y).arg(e.angles.z));
            m_moveToWorldBtn->setVisible(!e.solids.empty());
            RefreshOutputEditor();
            RefreshVisgroups();
            return;
        }
    }

    void EntityPropertiesDialog::RebuildClassFields(const std::string& className)
    {
        const QString savedOrigin = m_originEdit ? m_originEdit->text() : QString();
        const QString savedAngles = m_anglesEdit ? m_anglesEdit->text() : QString();

        ClearLayout(m_fieldsForm);
        m_fieldGetters.clear();
        m_flagChecks.clear();
        ClearLayout(m_flagsContainer->layout());

        m_originEdit = new QLineEdit(savedOrigin, m_fieldsContainer);
        m_anglesEdit = new QLineEdit(savedAngles, m_fieldsContainer);
        connect(m_originEdit, &QLineEdit::editingFinished, this,
                [this]()
                {
                    if (m_originEdit->isModified())
                    {
                        m_originEdit->setModified(false);
                        ApplyChanges();
                    }
                });
        connect(m_anglesEdit, &QLineEdit::editingFinished, this,
                [this]()
                {
                    if (m_anglesEdit->isModified())
                    {
                        m_anglesEdit->setModified(false);
                        ApplyChanges();
                    }
                });
        m_fieldsForm->addRow("Origin:", m_originEdit);
        m_fieldsForm->addRow("Angles (P Y R):", m_anglesEdit);

        QStringList targetNames = GatherTargetNames(m_doc->GetMap());
        const EntityDef* def = m_doc->GetEntityDefs().Find(className);

        m_outNameCombo->blockSignals(true);
        m_outNameCombo->clear();
        if (def)
            m_outNameCombo->addItems(def->outputs);
        m_outNameCombo->blockSignals(false);

        m_outTargetCombo->blockSignals(true);
        m_outTargetCombo->clear();
        m_outTargetCombo->addItems(targetNames);
        m_outTargetCombo->blockSignals(false);

        if (def)
        {
            for (const auto& kd : def->keys)
            {
                std::string curVal = kd.defaultValue;
                if (auto it = m_workingKV.find(kd.name); it != m_workingKV.end())
                    curVal = it->second;
                QString lbl = QString::fromStdString(kd.label.empty() ? kd.name : kd.label);

                if (kd.type == "color" || kd.type == "color_light")
                {
                    auto* rowW = new QWidget(m_fieldsContainer);
                    auto* row = new QHBoxLayout(rowW);
                    row->setContentsMargins(0, 0, 0, 0);

                    int r = 255, g = 255, b = 255, intensity = 200;
                    std::stringstream ss(curVal);
                    ss >> r >> g >> b >> intensity;
                    QColor initial(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255));

                    auto* swatch = new QPushButton(rowW);
                    swatch->setFixedWidth(48);
                    swatch->setStyleSheet(QString("background-color: %1; border: 1px solid #888;").arg(initial.name()));
                    auto* text = new QLineEdit(QString::fromStdString(curVal), rowW);
                    row->addWidget(swatch);
                    row->addWidget(text, 1);

                    bool hasIntensity = (kd.type == "color_light");
                    QSpinBox* intenSpin = nullptr;
                    if (hasIntensity)
                    {
                        intenSpin = new QSpinBox(rowW);
                        intenSpin->setRange(0, 5000);
                        intenSpin->setValue(intensity);
                        row->addWidget(intenSpin);
                    }

                    connect(swatch, &QPushButton::clicked, this,
                            [this, swatch, text, intenSpin, hasIntensity]()
                            {
                                int cr = 255, cg = 255, cb = 255, ci = 200;
                                std::stringstream s2(text->text().toStdString());
                                s2 >> cr >> cg >> cb >> ci;
                                ColorPickerDialog dlg(QColor(std::clamp(cr, 0, 255), std::clamp(cg, 0, 255), std::clamp(cb, 0, 255)), this);
                                if (dlg.exec() != QDialog::Accepted)
                                    return;
                                QColor picked = dlg.selectedColor();
                                swatch->setStyleSheet(QString("background-color: %1; border: 1px solid #888;").arg(picked.name()));
                                if (hasIntensity && intenSpin)
                                {
                                    text->setText(QString("%1 %2 %3 %4")
                                                      .arg(picked.red())
                                                      .arg(picked.green())
                                                      .arg(picked.blue())
                                                      .arg(intenSpin->value()));
                                }
                                else
                                {
                                    text->setText(QString("%1 %2 %3").arg(picked.red()).arg(picked.green()).arg(picked.blue()));
                                }
                            });

                    if (hasIntensity && intenSpin)
                    {
                        connect(intenSpin, QOverload<int>::of(&QSpinBox::valueChanged), this,
                                [text](int val)
                                {
                                    int cr = 255, cg = 255, cb = 255;
                                    std::stringstream s2(text->text().toStdString());
                                    s2 >> cr >> cg >> cb;
                                    text->setText(QString("%1 %2 %3 %4").arg(cr).arg(cg).arg(cb).arg(val));
                                });
                    }

                    m_fieldsForm->addRow(lbl + ":", rowW);
                    m_fieldGetters.push_back({kd.name, [text]() { return text->text().toStdString(); }});
                }
                else if (kd.type == "float" || kd.type == "radius")
                {
                    auto* sp = new QDoubleSpinBox(m_fieldsContainer);
                    sp->setRange(-100000.0, 100000.0);
                    sp->setDecimals(3);
                    try
                    {
                        sp->setValue(std::stod(curVal));
                    }
                    catch (...)
                    {
                        sp->setValue(0.0);
                    }
                    m_fieldsForm->addRow(lbl + ":", sp);
                    m_fieldGetters.push_back({kd.name, [sp]() { return QString::number(sp->value()).toStdString(); }});
                }
                else if (kd.type == "int")
                {
                    auto* sp = new QSpinBox(m_fieldsContainer);
                    sp->setRange(-100000, 100000);
                    try
                    {
                        sp->setValue(std::stoi(curVal));
                    }
                    catch (...)
                    {
                        sp->setValue(0);
                    }
                    m_fieldsForm->addRow(lbl + ":", sp);
                    m_fieldGetters.push_back({kd.name, [sp]() { return QString::number(sp->value()).toStdString(); }});
                }
                else if (kd.type == "bool")
                {
                    auto* cb = new QCheckBox(m_fieldsContainer);
                    cb->setChecked(curVal == "1" || curVal == "true");
                    m_fieldsForm->addRow(lbl + ":", cb);
                    m_fieldGetters.push_back({kd.name, [cb]() { return cb->isChecked() ? "1" : "0"; }});
                }
                else if (kd.type == "choices")
                {
                    auto* combo = new QComboBox(m_fieldsContainer);
                    int curIdx = 0;
                    for (size_t i = 0; i < kd.options.size(); ++i)
                    {
                        combo->addItem(QString::fromStdString(kd.options[i].second), QString::fromStdString(kd.options[i].first));
                        if (kd.options[i].first == curVal)
                            curIdx = static_cast<int>(i);
                    }
                    combo->setCurrentIndex(curIdx);
                    m_fieldsForm->addRow(lbl + ":", combo);
                    m_fieldGetters.push_back({kd.name, [combo]() { return combo->currentData().toString().toStdString(); }});
                }
                else if (kd.type == "target")
                {
                    auto* combo = new QComboBox(m_fieldsContainer);
                    combo->setEditable(true);
                    combo->addItems(targetNames);
                    combo->setCurrentText(QString::fromStdString(curVal));
                    m_fieldsForm->addRow(lbl + ":", combo);
                    m_fieldGetters.push_back({kd.name, [combo]() { return combo->currentText().trimmed().toStdString(); }});
                }
                else if (kd.type == "material")
                {
                    auto* rowW = new QWidget(m_fieldsContainer);
                    auto* row = new QHBoxLayout(rowW);
                    row->setContentsMargins(0, 0, 0, 0);
                    auto* edit = new QLineEdit(QString::fromStdString(curVal), rowW);
                    auto* btn = new QPushButton("Browse...", rowW);
                    row->addWidget(edit, 1);
                    row->addWidget(btn);
                    connect(btn, &QPushButton::clicked, this,
                            [this, edit]()
                            {
                                TextureBrowserDialog dlg(m_doc->GetMaterials(), edit->text(), this);
                                if (dlg.exec() == QDialog::Accepted && !dlg.GetSelectedMaterial().isEmpty())
                                    edit->setText(dlg.GetSelectedMaterial());
                            });
                    m_fieldsForm->addRow(lbl + ":", rowW);
                    m_fieldGetters.push_back({kd.name, [edit]() { return edit->text().toStdString(); }});
                }
                else if (kd.type == "model")
                {
                    auto* rowW = new QWidget(m_fieldsContainer);
                    auto* row = new QHBoxLayout(rowW);
                    row->setContentsMargins(0, 0, 0, 0);
                    auto* edit = new QLineEdit(QString::fromStdString(curVal), rowW);
                    auto* btn = new QPushButton("Browse...", rowW);
                    row->addWidget(edit, 1);
                    row->addWidget(btn);
                    connect(btn, &QPushButton::clicked, this,
                            [this, edit]()
                            {
                                ModelBrowserDialog dlg(m_doc->GetModels(), m_doc->GetMaterials(), edit->text(), this);
                                if (dlg.exec() == QDialog::Accepted && !dlg.GetSelectedModel().isEmpty())
                                    edit->setText(dlg.GetSelectedModel());
                            });
                    m_fieldsForm->addRow(lbl + ":", rowW);
                    m_fieldGetters.push_back({kd.name, [edit]() { return edit->text().toStdString(); }});
                }
                else if (kd.type == "sound")
                {
                    auto* rowW = new QWidget(m_fieldsContainer);
                    auto* row = new QHBoxLayout(rowW);
                    row->setContentsMargins(0, 0, 0, 0);
                    auto* edit = new QLineEdit(QString::fromStdString(curVal), rowW);
                    auto* btn = new QPushButton("Browse...", rowW);
                    row->addWidget(edit, 1);
                    row->addWidget(btn);
                    connect(btn, &QPushButton::clicked, this,
                            [this, edit]()
                            {
                                SoundBrowserDialog browser(m_doc->GetMaterials().GetGameDirectory(), edit->text(), this);
                                if (browser.exec() == QDialog::Accepted && !browser.GetSelectedSound().isEmpty())
                                    edit->setText(browser.GetSelectedSound());
                            });
                    m_fieldsForm->addRow(lbl + ":", rowW);
                    m_fieldGetters.push_back({kd.name, [edit]() { return edit->text().toStdString(); }});
                }
                else
                {
                    auto* edit = new QLineEdit(QString::fromStdString(curVal), m_fieldsContainer);
                    m_fieldsForm->addRow(lbl + ":", edit);
                    m_fieldGetters.push_back({kd.name, [edit]() { return edit->text().toStdString(); }});
                }
            }

            auto* fLayout = static_cast<QVBoxLayout*>(m_flagsContainer->layout());
            if (def->flags.empty())
            {
                fLayout->addWidget(new QLabel("No flags defined for this entity.", m_flagsContainer));
            }
            else
            {
                for (const auto& fd : def->flags)
                {
                    auto* cb = new QCheckBox(QString("%1 (%2)").arg(QString::fromStdString(fd.label)).arg(fd.bit), m_flagsContainer);
                    cb->setChecked((m_workingFlags & fd.bit) != 0);
                    fLayout->addWidget(cb);
                    m_flagChecks.push_back({fd.bit, cb});
                }
            }
            fLayout->addStretch(1);
        }
        else
        {
            m_fieldsForm->addRow(
                new QLabel(QString("No entity definition for '%1'.").arg(QString::fromStdString(className)), m_fieldsContainer));
            auto* fLayout = static_cast<QVBoxLayout*>(m_flagsContainer->layout());
            fLayout->addWidget(new QLabel("No flags defined.", m_flagsContainer));
            fLayout->addStretch(1);
        }
    }

    void EntityPropertiesDialog::RefreshOutputEditor()
    {
        m_updatingOut = true;
        m_outTable->setRowCount(0);
        for (const auto& [name, io] : m_workingOutputs)
        {
            int r = m_outTable->rowCount();
            m_outTable->insertRow(r);
            m_outTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(name)));
            m_outTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(io.targetEntity)));
            m_outTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(io.input)));
            m_outTable->setItem(r, 3, new QTableWidgetItem(QString::fromStdString(io.parameter)));
            m_outTable->setItem(r, 4, new QTableWidgetItem(QString::number(io.delay, 'f', 2)));
            m_outTable->setItem(r, 5, new QTableWidgetItem(io.timesToFire == 1 ? "Yes" : "No"));
        }
        m_updatingOut = false;
        if (!m_workingOutputs.empty())
            m_outTable->selectRow(0);
    }

    void EntityPropertiesDialog::RefreshInputChoicesForTarget(const QString& targetName)
    {
        QString prev = m_outInputCombo->currentText();
        m_outInputCombo->blockSignals(true);
        m_outInputCombo->clear();
        std::string tn = targetName.trimmed().toStdString();
        for (const auto& e : m_doc->GetMap().entities)
        {
            auto it = e.keyvalues.find("targetname");
            if (it != e.keyvalues.end() && it->second == tn)
            {
                if (const auto* def = m_doc->GetEntityDefs().Find(e.className))
                    m_outInputCombo->addItems(def->inputs);
                break;
            }
        }
        m_outInputCombo->setCurrentText(prev);
        m_outInputCombo->blockSignals(false);
    }

    void EntityPropertiesDialog::AddOutput()
    {
        QString defaultOut = (m_outNameCombo->count() > 0) ? m_outNameCombo->itemText(0) : "OnTrigger";
        m_workingOutputs.push_back({defaultOut.toStdString(), EntityIO{"", "Enable", "", 0.0f, -1}});
        RefreshOutputEditor();
        m_outTable->selectRow(static_cast<int>(m_workingOutputs.size()) - 1);
    }

    void EntityPropertiesDialog::DeleteSelectedOutput()
    {
        int r = m_outTable->currentRow();
        if (r < 0 || r >= static_cast<int>(m_workingOutputs.size()))
            return;
        m_workingOutputs.erase(m_workingOutputs.begin() + r);
        RefreshOutputEditor();
    }

    void EntityPropertiesDialog::CopySelectedOutput()
    {
        int r = m_outTable->currentRow();
        if (r < 0 || r >= static_cast<int>(m_workingOutputs.size()))
            return;
        m_copiedOutput = m_workingOutputs[r];
        m_hasCopiedOutput = true;
    }

    void EntityPropertiesDialog::PasteOutput()
    {
        if (!m_hasCopiedOutput)
            return;
        m_workingOutputs.push_back(m_copiedOutput);
        RefreshOutputEditor();
        m_outTable->selectRow(static_cast<int>(m_workingOutputs.size()) - 1);
    }

    void EntityPropertiesDialog::SetAnglesFromPoint(const glm::vec3& entityOrigin, const glm::vec3& targetPoint)
    {
        glm::vec3 dir = targetPoint - entityOrigin;
        float len = glm::length(dir);
        if (len < 0.001f)
            return;
        dir /= len;
        float pitch = glm::degrees(std::atan2(-dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z)));
        float yaw = glm::degrees(std::atan2(dir.z, dir.x));
        m_anglesEdit->setText(QString("%1 %2 0").arg(pitch, 0, 'f', 1).arg(yaw, 0, 'f', 1));
    }

    void EntityPropertiesDialog::ApplyChanges()
    {
        if (m_entityId == 0)
            return;

        for (const auto& e : m_doc->GetMap().entities)
        {
            if (e.id != m_entityId)
                continue;
            MapFormat::MapEntity updated = e;
            updated.className = m_classCombo->currentText().trimmed().toStdString();

            {
                std::stringstream ss(m_originEdit->text().toStdString());
                ss >> updated.origin.x >> updated.origin.y >> updated.origin.z;
            }
            {
                std::stringstream ss(m_anglesEdit->text().toStdString());
                ss >> updated.angles.x >> updated.angles.y >> updated.angles.z;
            }

            for (const auto& [k, getter] : m_fieldGetters)
                updated.keyvalues[k] = getter();

            int newFlags = 0;
            for (const auto& [bit, cb] : m_flagChecks)
                if (cb->isChecked())
                    newFlags |= bit;
            if (!m_flagChecks.empty())
                updated.keyvalues["spawnflags"] = std::to_string(newFlags);

            updated.outputs = m_workingOutputs;
            m_doc->GetUndoStack()->push(new EditEntityCommand(m_doc, e, updated));
            break;
        }
    }
} // namespace Editor
