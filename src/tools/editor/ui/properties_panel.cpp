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
#include "properties_panel.h"
#include "document.h"
#include "replace_texture_dialog.h"
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>

namespace Editor
{
    PropertiesPanel::PropertiesPanel(Document* doc, QWidget* parent) : QWidget(parent), m_doc(doc)
    {
        setFixedWidth(220);

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(6, 6, 6, 6);
        layout->setSpacing(8);

        auto* texGroup = new QGroupBox("Texture Group", this);
        auto* texL = new QVBoxLayout(texGroup);
        m_texThumb = new QLabel(texGroup);
        m_texThumb->setFixedSize(92, 92);
        m_texThumb->setScaledContents(true);
        m_texThumb->setFrameShape(QFrame::Box);
        m_texCombo = new QComboBox(texGroup);
        m_texCombo->setEditable(true);
        auto* browseBtn = new QPushButton("Browse...", texGroup);
        texL->addWidget(m_texThumb, 0, Qt::AlignHCenter);
        texL->addWidget(m_texCombo);
        texL->addWidget(browseBtn);

        auto* replaceTexBtn = new QPushButton("Replace Texture...", texGroup);
        replaceTexBtn->setAutoDefault(false);
        texL->addWidget(replaceTexBtn);
        layout->addWidget(texGroup);

        connect(m_texCombo, &QComboBox::currentTextChanged, this,
                [this](const QString& t)
                {
                    if (!m_updating)
                        m_doc->SetActiveMaterial(t.toStdString());
                });
        connect(browseBtn, &QPushButton::clicked, this, &PropertiesPanel::RequestBrowseTexture);
        connect(replaceTexBtn, &QPushButton::clicked, this,
                [this]()
                {
                    ReplaceTextureDialog dlg(m_doc, this);
                    dlg.exec();
                });

        m_newObjectsGroup = new QGroupBox("New Objects", this);
        auto* noL = new QVBoxLayout(m_newObjectsGroup);
        noL->addWidget(new QLabel("Categories:", m_newObjectsGroup));
        m_categoryCombo = new QComboBox(m_newObjectsGroup);
        noL->addWidget(m_categoryCombo);
        noL->addWidget(new QLabel("Objects:", m_newObjectsGroup));
        m_objectCombo = new QComboBox(m_newObjectsGroup);
        noL->addWidget(m_objectCombo);

        auto* sidesRow = new QHBoxLayout();
        m_sidesLabel = new QLabel("Faces / Sides:", m_newObjectsGroup);
        m_sidesSpin = new QSpinBox(m_newObjectsGroup);
        m_sidesSpin->setRange(3, 64);
        m_sidesSpin->setValue(8);
        sidesRow->addWidget(m_sidesLabel);
        sidesRow->addWidget(m_sidesSpin);
        noL->addLayout(sidesRow);

        layout->addWidget(m_newObjectsGroup);

        connect(m_objectCombo, &QComboBox::currentTextChanged, this,
                [this](const QString& txt)
                {
                    if (m_updating || txt.isEmpty())
                        return;
                    if (m_doc->GetActiveTool() == EditorTool::Block)
                    {
                        if (m_categoryCombo->currentText() == "Prefabs")
                        {
                            if (txt == "No prefabs")
                                return;
                            QString err;
                            if (!m_doc->LoadPrefab(txt, err))
                                QMessageBox::warning(this, "Load Prefab Failed", err);
                            return;
                        }

                        m_doc->ClearActivePrefab();
                        if (txt == "block")
                            m_doc->SetActivePrimitive(BrushPrimitive::Block);
                        else if (txt == "cylinder")
                            m_doc->SetActivePrimitive(BrushPrimitive::Cylinder);
                        else if (txt == "wedge")
                            m_doc->SetActivePrimitive(BrushPrimitive::Wedge);
                        else if (txt == "spike")
                            m_doc->SetActivePrimitive(BrushPrimitive::Spike);
                        else if (txt == "sphere")
                            m_doc->SetActivePrimitive(BrushPrimitive::Sphere);
                        else if (txt == "arch")
                            m_doc->SetActivePrimitive(BrushPrimitive::Arch);
                        else if (txt == "torus")
                            m_doc->SetActivePrimitive(BrushPrimitive::Torus);

                        const bool showSides = (txt == "cylinder" || txt == "spike" || txt == "sphere");
                        m_sidesLabel->setVisible(showSides);
                        m_sidesSpin->setVisible(showSides);
                    }
                    else if (m_doc->GetActiveTool() == EditorTool::Entity || m_doc->GetActiveTool() == EditorTool::Sprinkle)
                    {
                        m_doc->SetActiveEntityClass(txt.toStdString());
                    }
                });

        connect(m_categoryCombo, &QComboBox::currentTextChanged, this,
                [this](const QString& txt)
                {
                    if (m_updating || m_doc->GetActiveTool() != EditorTool::Block)
                        return;
                    if (txt != "Prefabs")
                        m_doc->ClearActivePrefab();
                    RefreshObjectList();
                });

        connect(m_sidesSpin, QOverload<int>::of(&QSpinBox::valueChanged), m_doc, &Document::SetPrimitiveSides);

        auto* vgGroup = new QGroupBox("Visgroups", this);
        auto* vgL = new QVBoxLayout(vgGroup);
        auto* vgTabs = new QTabWidget(vgGroup);

        auto* userTab = new QWidget(vgTabs);
        auto* uL = new QVBoxLayout(userTab);
        uL->setContentsMargins(2, 2, 2, 2);
        m_userVisList = new QListWidget(userTab);
        uL->addWidget(m_userVisList, 1);
        auto* uBtns = new QHBoxLayout();
        auto* newVgBtn = new QPushButton("+ New", userTab);
        auto* deleteVgBtn = new QPushButton("Delete", userTab);
        uBtns->addWidget(newVgBtn);
        uBtns->addWidget(deleteVgBtn);
        uL->addLayout(uBtns);
        vgTabs->addTab(userTab, "User");

        m_autoVisList = new QListWidget(vgTabs);
        vgTabs->addTab(m_autoVisList, "Auto");

        auto* cordonTab = new QWidget(vgTabs);
        auto* cL = new QVBoxLayout(cordonTab);
        cL->setContentsMargins(2, 2, 2, 2);
        m_cordonList = new QListWidget(cordonTab);
        cL->addWidget(m_cordonList, 1);
        auto* cBtns = new QHBoxLayout();
        auto* newCordonBtn = new QPushButton("New", cordonTab);
        auto* deleteCordonBtn = new QPushButton("Delete", cordonTab);
        cBtns->addWidget(newCordonBtn);
        cBtns->addWidget(deleteCordonBtn);
        cL->addLayout(cBtns);
        vgTabs->addTab(cordonTab, "Cordon");

        vgL->addWidget(vgTabs, 1);
        layout->addWidget(vgGroup, 1);

        connect(newVgBtn, &QPushButton::clicked, this,
                [this]()
                {
                    bool ok = false;
                    QString name = QInputDialog::getText(this, "New Visgroup", "Visgroup Name:", QLineEdit::Normal, "Group", &ok);
                    if (ok && !name.trimmed().isEmpty())
                    {
                        uint32_t id = m_doc->CreateVisgroup(name.trimmed().toStdString());
                        m_doc->AssignSelectionToVisgroup(id);
                    }
                });
        connect(deleteVgBtn, &QPushButton::clicked, this,
                [this]()
                {
                    auto* item = m_userVisList->currentItem();
                    if (!item)
                        return;
                    m_doc->DeleteVisgroup(item->data(Qt::UserRole).toUInt());
                });
        connect(m_userVisList, &QListWidget::itemChanged, this,
                [this](QListWidgetItem* item)
                {
                    if (m_updating)
                        return;
                    m_doc->SetVisgroupVisible(item->data(Qt::UserRole).toUInt(), item->checkState() == Qt::Checked);
                });
        connect(m_autoVisList, &QListWidget::itemChanged, this,
                [this](QListWidgetItem* item)
                {
                    if (m_updating)
                        return;
                    m_doc->SetAutoVisgroupVisible(item->text(), item->checkState() == Qt::Checked);
                });

        connect(m_doc, &Document::ToolChanged, this, &PropertiesPanel::RefreshAll);
        connect(m_doc, &Document::ActiveMaterialChanged, this, &PropertiesPanel::RefreshAll);
        connect(m_doc, &Document::GameDirectoryChanged, this, &PropertiesPanel::RefreshAll);
        connect(m_doc, &Document::PrefabsChanged, this, &PropertiesPanel::RefreshAll);
        connect(m_doc, &Document::ThumbnailsReady, this,
                [this]() { m_texThumb->setPixmap(m_doc->GetMaterials().GetThumbnail(m_doc->GetActiveMaterial())); });
        connect(m_doc, &Document::VisgroupsChanged, this, &PropertiesPanel::RefreshVisgroups);

        m_userVisList->viewport()->installEventFilter(this);
        m_autoVisList->viewport()->installEventFilter(this);
        m_cordonList->viewport()->installEventFilter(this);

        connect(newCordonBtn, &QPushButton::clicked, this,
                [this]()
                {
                    glm::vec3 center(0.0f, 4.0f, 0.0f);
                    glm::vec3 mn, mx;
                    if (m_doc->GetSelectionBounds(mn, mx))
                        center = (mn + mx) * 0.5f;
                    m_doc->CreateCordon(center - glm::vec3(4.0f), center + glm::vec3(4.0f));
                });
        connect(deleteCordonBtn, &QPushButton::clicked, this,
                [this]()
                {
                    uint32_t id = m_doc->GetSelectedCordonId();
                    if (id == 0)
                    {
                        if (auto* item = m_cordonList->currentItem())
                            id = item->data(Qt::UserRole).toUInt();
                    }
                    if (id != 0)
                        m_doc->DeleteCordon(id);
                });
        connect(m_cordonList, &QListWidget::itemChanged, this,
                [this](QListWidgetItem* item)
                {
                    if (!m_updating)
                        m_doc->SetCordonActive(item->data(Qt::UserRole).toUInt(), item->checkState() == Qt::Checked);
                });
        connect(m_cordonList, &QListWidget::currentItemChanged, this,
                [this](QListWidgetItem* current, QListWidgetItem*)
                {
                    if (!m_updating)
                        m_doc->SetSelectedCordon(current ? current->data(Qt::UserRole).toUInt() : 0);
                });
        connect(m_doc, &Document::SelectionChanged, this, &PropertiesPanel::RefreshVisgroups);

        RefreshAll();
        RefreshVisgroups();
    }

    bool PropertiesPanel::eventFilter(QObject* watched, QEvent* event)
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            QListWidget* list = nullptr;
            if (watched == m_userVisList->viewport())
                list = m_userVisList;
            else if (watched == m_autoVisList->viewport())
                list = m_autoVisList;
            else if (watched == m_cordonList->viewport())
                list = m_cordonList;

            if (list && list->itemAt(mouse->pos()) == nullptr)
            {
                list->clearSelection();
                list->setCurrentItem(nullptr);
                if (list == m_cordonList && m_doc->GetSelectedCordonId() != 0)
                    m_doc->SetSelectedCordon(0);
                return true;
            }
        }
        return QWidget::eventFilter(watched, event);
    }

    void PropertiesPanel::RefreshObjectList()
    {
        if (m_doc->GetActiveTool() != EditorTool::Block)
            return;

        m_objectCombo->clear();
        m_sidesLabel->setVisible(false);
        m_sidesSpin->setVisible(false);
        if (m_categoryCombo->currentText() == "Prefabs")
        {
            const QStringList names = m_doc->GetPrefabNames();
            if (names.isEmpty())
            {
                m_objectCombo->addItem("No prefabs");
                return;
            }
            m_objectCombo->addItems(names);
            const QString active = m_doc->GetActivePrefab();
            if (!active.isEmpty() && names.contains(active))
                m_objectCombo->setCurrentText(active);
            return;
        }

        m_objectCombo->addItems({"block", "cylinder", "wedge", "spike", "sphere", "arch", "torus"});
        m_objectCombo->setCurrentIndex(static_cast<int>(m_doc->GetActivePrimitive()));
        const QString cur = m_objectCombo->currentText();
        const bool showSides = (cur == "cylinder" || cur == "spike" || cur == "sphere");
        m_sidesLabel->setVisible(showSides);
        m_sidesSpin->setVisible(showSides);
    }

    void PropertiesPanel::RefreshAll()
    {
        m_updating = true;

        QString curMat = QString::fromStdString(m_doc->GetActiveMaterial());
        QStringList mats = m_doc->GetMaterials().GetMaterialNames();
        m_texCombo->clear();
        if (!mats.contains(curMat))
            m_texCombo->addItem(curMat);
        m_texCombo->addItems(mats);
        m_texCombo->setCurrentText(curMat);
        m_texThumb->setPixmap(m_doc->GetMaterials().GetThumbnail(m_doc->GetActiveMaterial()));

        EditorTool tool = m_doc->GetActiveTool();
        bool showNew = (tool == EditorTool::Block || tool == EditorTool::Entity);
        m_newObjectsGroup->setVisible(showNew);

        const QString category = m_categoryCombo->currentText();
        m_categoryCombo->clear();
        m_objectCombo->clear();
        if (tool == EditorTool::Block)
        {
            m_categoryCombo->addItems({"Primitives", "Prefabs"});
            m_categoryCombo->setCurrentText(category == "Prefabs" ? "Prefabs" : "Primitives");
            m_objectCombo->setEditable(false);
            RefreshObjectList();
        }
        else if (tool == EditorTool::Entity || tool == EditorTool::Sprinkle)
        {
            m_categoryCombo->addItem(tool == EditorTool::Sprinkle ? "Sprinkle" : "Entities");
            m_objectCombo->setEditable(true);
            QStringList ptClasses = m_doc->GetEntityDefs().GetPointClassNames();
            if (ptClasses.isEmpty())
                ptClasses << "env_model" << "info_player_start" << "light" << "light_spot";
            m_objectCombo->addItems(ptClasses);
            if (tool == EditorTool::Sprinkle && m_doc->GetActiveEntityClass() == "info_player_start")
                m_doc->SetActiveEntityClass("env_model");
            m_objectCombo->setCurrentText(QString::fromStdString(m_doc->GetActiveEntityClass()));
            m_sidesLabel->setVisible(false);
            m_sidesSpin->setVisible(false);
        }

        m_updating = false;
    }

    void PropertiesPanel::RefreshCordons()
    {
        m_cordonList->clear();
        const uint32_t selected = m_doc->GetSelectedCordonId();
        QListWidgetItem* selectedItem = nullptr;
        for (const auto& c : m_doc->GetCordons())
        {
            auto* item = new QListWidgetItem(QString("Cordon %1").arg(c.id), m_cordonList);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(c.active ? Qt::Checked : Qt::Unchecked);
            item->setData(Qt::UserRole, c.id);
            if (c.id == selected)
                selectedItem = item;
        }
        if (selectedItem)
            m_cordonList->setCurrentItem(selectedItem);
    }

    void PropertiesPanel::RefreshVisgroups()
    {
        m_updating = true;
        RefreshCordons();

        m_userVisList->clear();
        for (const auto& vg : m_doc->GetMap().visgroups)
        {
            auto* item = new QListWidgetItem(QString::fromStdString(vg.name), m_userVisList);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(vg.visible ? Qt::Checked : Qt::Unchecked);
            item->setData(Qt::UserRole, vg.id);
        }

        m_autoVisList->clear();
        const QStringList autoCats = {"World Geometry", "Brush Entities", "Lights", "Models", "Triggers", "Point Entities"};
        for (const QString& cat : autoCats)
        {
            auto* item = new QListWidgetItem(cat, m_autoVisList);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(m_doc->IsAutoVisgroupVisible(cat) ? Qt::Checked : Qt::Unchecked);
        }

        m_updating = false;
    }
} // namespace Editor
