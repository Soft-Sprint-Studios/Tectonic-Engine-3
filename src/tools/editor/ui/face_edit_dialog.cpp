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
#include "face_edit_dialog.h"
#include "commands.h"
#include "document.h"
#include "texture_browser_dialog.h"
#include "replace_texture_dialog.h"
#include <QCloseEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QShowEvent>
#include <QVBoxLayout>
#include <algorithm>

namespace Editor
{
    FaceEditDialog::FaceEditDialog(Document* doc, QWidget* parent) : QDialog(parent, Qt::Tool), m_doc(doc)
    {
        setWindowTitle("Face Edit Sheet");
        resize(335, 400);

        auto* outer = new QVBoxLayout(this);
        m_tabs = new QTabWidget(this);
        connect(m_tabs, &QTabWidget::currentChanged, this, [this](int idx) { m_doc->SetDispSculptActive(idx == 1); });
        outer->addWidget(m_tabs, 1);

        auto* facePage = new QWidget(m_tabs);
        auto* fRoot = new QVBoxLayout(facePage);

        auto* topRow = new QHBoxLayout();
        m_thumb = new QLabel(facePage);
        m_thumb->setFixedSize(72, 72);
        m_thumb->setScaledContents(true);
        m_thumb->setFrameShape(QFrame::Box);
        topRow->addWidget(m_thumb);

        auto* matCol = new QVBoxLayout();
        m_mat = new QLineEdit(facePage);
        auto* browseBtn = new QPushButton("Browse...", facePage);
        matCol->addWidget(m_mat);
        matCol->addWidget(browseBtn);
        topRow->addLayout(matCol, 1);
        auto* fitBtn = new QPushButton("Fit", facePage);
        fitBtn->setFixedWidth(48);
        fitBtn->setToolTip("Fit one texture tile to the selected face");
        topRow->addWidget(fitBtn);
        fRoot->addLayout(topRow);

        auto* replaceTexBtn = new QPushButton("Replace Texture...", facePage);
        fRoot->addWidget(replaceTexBtn);

        auto* form = new QFormLayout();
        m_shiftX = new QDoubleSpinBox(facePage);
        m_shiftX->setRange(-1000, 1000);
        m_shiftX->setDecimals(3);
        m_shiftY = new QDoubleSpinBox(facePage);
        m_shiftY->setRange(-1000, 1000);
        m_shiftY->setDecimals(3);
        m_scaleX = new QDoubleSpinBox(facePage);
        m_scaleX->setRange(0.01, 256);
        m_scaleX->setValue(2.0);
        m_scaleX->setSingleStep(0.25);
        m_scaleY = new QDoubleSpinBox(facePage);
        m_scaleY->setRange(0.01, 256);
        m_scaleY->setValue(2.0);
        m_scaleY->setSingleStep(0.25);
        m_rot = new QDoubleSpinBox(facePage);
        m_rot->setRange(-360, 360);
        m_lmScale = new QDoubleSpinBox(facePage);
        m_lmScale->setRange(1, 256);
        m_lmScale->setValue(16.0);

        for (int i = 0; i < 3; ++i)
        {
            m_uAxis[i] = new QDoubleSpinBox(facePage);
            m_uAxis[i]->setRange(-1000, 1000);
            m_uAxis[i]->setDecimals(3);
            m_uAxis[i]->setSingleStep(0.1);
            m_vAxis[i] = new QDoubleSpinBox(facePage);
            m_vAxis[i]->setRange(-1000, 1000);
            m_vAxis[i]->setDecimals(3);
            m_vAxis[i]->setSingleStep(0.1);
        }

        form->addRow("Shift X:", m_shiftX);
        form->addRow("Shift Y:", m_shiftY);
        form->addRow("Scale X:", m_scaleX);
        form->addRow("Scale Y:", m_scaleY);
        form->addRow("Rotation:", m_rot);
        form->addRow("Lightmap Scale:", m_lmScale);

        auto* uAxisRow = new QWidget(facePage);
        auto* uAxisLayout = new QHBoxLayout(uAxisRow);
        uAxisLayout->setContentsMargins(0, 0, 0, 0);
        uAxisLayout->addWidget(new QLabel("U:", uAxisRow));
        for (int i = 0; i < 3; ++i)
            uAxisLayout->addWidget(m_uAxis[i]);
        form->addRow("U Axis:", uAxisRow);

        auto* vAxisRow = new QWidget(facePage);
        auto* vAxisLayout = new QHBoxLayout(vAxisRow);
        vAxisLayout->setContentsMargins(0, 0, 0, 0);
        vAxisLayout->addWidget(new QLabel("V:", vAxisRow));
        for (int i = 0; i < 3; ++i)
            vAxisLayout->addWidget(m_vAxis[i]);
        form->addRow("V Axis:", vAxisRow);

        auto* resetAxisBtn = new QPushButton("Reset Axes to Default", facePage);
        fRoot->addWidget(resetAxisBtn);

        fRoot->addLayout(form);

        fRoot->addStretch(1);
        m_tabs->addTab(facePage, "Face");

        auto* dispPage = new QWidget(m_tabs);
        auto* dRoot = new QVBoxLayout(dispPage);

        auto* cdRow = new QHBoxLayout();
        m_createDispBtn = new QPushButton("Create", dispPage);
        m_destroyDispBtn = new QPushButton("Destroy", dispPage);
        cdRow->addWidget(m_createDispBtn);
        cdRow->addWidget(m_destroyDispBtn);
        dRoot->addLayout(cdRow);

        auto* dForm = new QFormLayout();
        m_dispPower = new QComboBox(dispPage);
        m_dispPower->addItem("1", 1);
        m_dispPower->addItem("2", 2);
        m_dispPower->addItem("3", 3);
        m_dispPower->addItem("4", 4);
        m_dispPower->addItem("5", 5);

        auto* m2RowW = new QWidget(dispPage);
        auto* m2Row = new QHBoxLayout(m2RowW);
        m2Row->setContentsMargins(0, 0, 0, 0);
        m_dispMat2 = new QLineEdit(m2RowW);
        auto* m2Browse = new QPushButton("Browse...", m2RowW);
        m2Row->addWidget(m_dispMat2, 1);
        m2Row->addWidget(m2Browse);

        m_dispMode = new QComboBox(dispPage);
        m_dispMode->addItems({"Raise", "Flatten", "Paint Alpha", "Raise To"});

        m_dispRadius = new QDoubleSpinBox(dispPage);
        m_dispRadius->setRange(0.25, 32.0);
        m_dispRadius->setValue(1.5);
        m_dispRadius->setSingleStep(0.25);
        m_dispStrength = new QDoubleSpinBox(dispPage);
        m_dispStrength->setRange(0.05, 4.0);
        m_dispStrength->setValue(0.25);
        m_dispStrength->setSingleStep(0.05);

        dForm->addRow("Power:", m_dispPower);
        dForm->addRow("Material 2:", m2RowW);
        dForm->addRow("Brush:", m_dispMode);
        dForm->addRow("Radius (m):", m_dispRadius);
        dForm->addRow("Strength:", m_dispStrength);
        dRoot->addLayout(dForm);

        auto* sewBtn = new QPushButton("Sew Selected", dispPage);
        dRoot->addWidget(sewBtn);

        dRoot->addStretch(1);
        m_tabs->addTab(dispPage, "Displacement");

        connect(browseBtn, &QPushButton::clicked, this, &FaceEditDialog::BrowseMaterial);
        connect(replaceTexBtn, &QPushButton::clicked, this,
                [this]()
                {
                    ReplaceTextureDialog dlg(m_doc, this);
                    dlg.exec();
                });
        connect(m_mat, &QLineEdit::textChanged, this,
                [this](const QString& t)
                {
                    if (m_updating || t.trimmed().isEmpty())
                        return;
                    m_doc->SetActiveMaterial(t.trimmed().toStdString());
                    m_thumb->setPixmap(m_doc->GetMaterials().GetThumbnail(t.trimmed().toStdString()));
                });
        connect(m_shiftX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        connect(m_shiftY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        connect(m_scaleX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        connect(m_scaleY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        connect(fitBtn, &QPushButton::clicked, this,
                [this]()
                {
                    m_doc->FitSelectedFace();
                    RefreshFromFace();
                });
        connect(m_rot, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        connect(m_lmScale, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        for (int i = 0; i < 3; ++i)
        {
            connect(m_uAxis[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
            connect(m_vAxis[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FaceEditDialog::PushFaceSettingsToDoc);
        }
        connect(resetAxisBtn, &QPushButton::clicked, this,
                [this]()
                {
                    const auto& ref = m_doc->GetSelectedFace();
                    if (auto* f = m_doc->GetMutableFace(ref))
                    {
                        glm::vec3 n = glm::normalize(f->normal);
                        glm::vec3 an = glm::abs(n);
                        if (an.y >= an.x && an.y >= an.z)
                        {
                            f->uAxis = {1, 0, 0};
                            f->vAxis = {0, 0, 1};
                        }
                        else if (an.x >= an.y && an.x >= an.z)
                        {
                            f->uAxis = {0, 0, (n.x > 0) ? -1.0f : 1.0f};
                            f->vAxis = {0, 1, 0};
                        }
                        else
                        {
                            f->uAxis = {(n.z > 0) ? 1.0f : -1.0f, 0, 0};
                            f->vAxis = {0, 1, 0};
                        }
                        RefreshFromFace();
                    }
                });

        connect(m_createDispBtn, &QPushButton::clicked, this, &FaceEditDialog::CreateDisplacement);
        connect(m_destroyDispBtn, &QPushButton::clicked, this, &FaceEditDialog::DestroyDisplacement);
        connect(m_dispPower, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int)
                {
                    if (!m_updating)
                        ApplyDisplacementSettings();
                });
        connect(m_dispMat2, &QLineEdit::editingFinished, this, &FaceEditDialog::ApplyDisplacementSettings);
        connect(sewBtn, &QPushButton::clicked, this, &FaceEditDialog::SewSelectedDisplacements);

        for (auto* btn : findChildren<QPushButton*>())
        {
            btn->setAutoDefault(false);
            btn->setDefault(false);
        }
        connect(m2Browse, &QPushButton::clicked, this,
                [this]()
                {
                    TextureBrowserDialog dlg(m_doc->GetMaterials(), m_dispMat2->text(), this);
                    if (dlg.exec() == QDialog::Accepted && !dlg.GetSelectedMaterial().isEmpty())
                    {
                        m_dispMat2->setText(dlg.GetSelectedMaterial());
                        ApplyDisplacementSettings();
                    }
                });

        connect(m_dispMode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) { m_doc->SetDispBrushMode(i); });
        connect(m_dispRadius, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this](double v) { m_doc->SetDispBrushRadius(static_cast<float>(v)); });
        connect(m_dispStrength, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [this](double v) { m_doc->SetDispBrushStrength(static_cast<float>(v)); });

        connect(m_doc, &Document::FaceSelectionChanged, this, &FaceEditDialog::RefreshFromFace);
        connect(m_doc, &Document::ActiveMaterialChanged, this, &FaceEditDialog::RefreshFromFace);
        connect(m_doc, &Document::ThumbnailsReady, this, &FaceEditDialog::RefreshFromFace);

        m_doc->SetDispSculptActive(m_tabs->currentIndex() == 1);
        RefreshFromFace();
        PushFaceSettingsToDoc();
    }

    void FaceEditDialog::showEvent(QShowEvent* event)
    {
        QDialog::showEvent(event);
        m_doc->SetDispSculptActive(m_tabs && m_tabs->currentIndex() == 1);
        m_doc->SetDispBrushMode(m_dispMode->currentIndex());
        m_doc->SetDispBrushRadius(static_cast<float>(m_dispRadius->value()));
        m_doc->SetDispBrushStrength(static_cast<float>(m_dispStrength->value()));
    }

    void FaceEditDialog::closeEvent(QCloseEvent* event)
    {
        m_doc->SetDispSculptActive(false);
        if (m_doc->GetActiveTool() == EditorTool::FaceEdit)
            m_doc->SetActiveTool(EditorTool::Select);
        QDialog::closeEvent(event);
    }

    void FaceEditDialog::PushFaceSettingsToDoc()
    {
        if (m_updating)
            return;
        glm::vec2 shift(static_cast<float>(m_shiftX->value()), static_cast<float>(m_shiftY->value()));
        glm::vec2 scale(static_cast<float>(m_scaleX->value()), static_cast<float>(m_scaleY->value()));
        float rot = static_cast<float>(m_rot->value());
        float lmScale = static_cast<float>(m_lmScale->value());
        m_doc->SetFacePaintSettings(shift, scale, rot, lmScale);

        glm::vec3 uAx(m_uAxis[0]->value(), m_uAxis[1]->value(), m_uAxis[2]->value());
        glm::vec3 vAx(m_vAxis[0]->value(), m_vAxis[1]->value(), m_vAxis[2]->value());

        const auto& ref = m_doc->GetSelectedFace();
        if (!ref.valid || ref.entityId != 0)
            return;
        const MapFormat::MapFace* cur = m_doc->GetMutableFace(ref);
        if (!cur)
            return;
        if (cur->shift == shift && cur->scale == scale && cur->rotation == rot && cur->lightmapScale == lmScale && cur->uAxis == uAx &&
            cur->vAxis == vAx)
        {
            return;
        }

        for (const auto& s : m_doc->GetMap().worldSolids)
        {
            if (s.id != ref.solidId || ref.faceIndex >= s.faces.size())
                continue;
            MapFormat::MapSolid mod = s;
            auto& mf = mod.faces[ref.faceIndex];
            mf.shift = shift;
            mf.scale = scale;
            mf.rotation = rot;
            mf.lightmapScale = lmScale;
            mf.uAxis = uAx;
            mf.vAxis = vAx;
            m_doc->GetUndoStack()->push(new ReplaceSolidsCommand(m_doc, "Face Settings", {s}, {mod}, false));
            return;
        }
    }

    void FaceEditDialog::RefreshFromFace()
    {
        m_updating = true;
        if (auto* f = m_doc->GetMutableFace(m_doc->GetSelectedFace()))
        {
            m_mat->setText(QString::fromStdString(f->material));
            m_thumb->setPixmap(m_doc->GetMaterials().GetThumbnail(f->material));
            m_shiftX->setValue(f->shift.x);
            m_shiftY->setValue(f->shift.y);
            m_scaleX->setValue(f->scale.x);
            m_scaleY->setValue(f->scale.y);
            m_rot->setValue(f->rotation);
            m_lmScale->setValue(f->lightmapScale);
            m_uAxis[0]->setValue(f->uAxis.x);
            m_uAxis[1]->setValue(f->uAxis.y);
            m_uAxis[2]->setValue(f->uAxis.z);
            m_vAxis[0]->setValue(f->vAxis.x);
            m_vAxis[1]->setValue(f->vAxis.y);
            m_vAxis[2]->setValue(f->vAxis.z);

            m_createDispBtn->setEnabled(!f->hasDisplacement && f->vertices.size() == 4);
            m_destroyDispBtn->setEnabled(f->hasDisplacement);
            if (f->hasDisplacement)
            {
                m_dispPower->setCurrentIndex(std::clamp(f->displacement.power - 1, 0, 4));
                m_dispMat2->setText(QString::fromStdString(f->displacement.material2));
            }
        }
        else
        {
            m_mat->setText(QString::fromStdString(m_doc->GetActiveMaterial()));
            m_thumb->setPixmap(m_doc->GetMaterials().GetThumbnail(m_doc->GetActiveMaterial()));
            m_createDispBtn->setEnabled(false);
            m_destroyDispBtn->setEnabled(false);
        }
        m_updating = false;
        PushFaceSettingsToDoc();
    }

    void FaceEditDialog::BrowseMaterial()
    {
        TextureBrowserDialog dlg(m_doc->GetMaterials(), m_mat->text(), this);
        if (dlg.exec() == QDialog::Accepted && !dlg.GetSelectedMaterial().isEmpty())
        {
            m_mat->setText(dlg.GetSelectedMaterial());
            m_doc->SetActiveMaterial(dlg.GetSelectedMaterial().toStdString());
            m_thumb->setPixmap(m_doc->GetMaterials().GetThumbnail(dlg.GetSelectedMaterial().toStdString()));
        }
    }

    void FaceEditDialog::CreateDisplacement()
    {
        const auto& ref = m_doc->GetSelectedFace();
        if (!ref.valid || ref.entityId != 0)
            return;
        for (const auto& s : m_doc->GetMap().worldSolids)
        {
            if (s.id != ref.solidId || ref.faceIndex >= s.faces.size())
                continue;
            if (s.faces[ref.faceIndex].vertices.size() != 4)
            {
                QMessageBox::information(this, "Displacement", "Only 4-vertex quad faces can become displacements.");
                return;
            }
            MapFormat::MapSolid mod = s;
            auto& f = mod.faces[ref.faceIndex];
            int pwr = m_dispPower->currentData().toInt();
            int sz = (1 << pwr) + 1;
            f.hasDisplacement = true;
            f.displacement.power = pwr;
            f.displacement.material2 = m_dispMat2->text().trimmed().toStdString();
            f.displacement.distances.assign(static_cast<size_t>(sz) * sz, 0.0f);
            f.displacement.alphas.assign(static_cast<size_t>(sz) * sz, 0.0f);
            m_doc->GetUndoStack()->push(new ReplaceSolidsCommand(m_doc, "Create Displacement", {s}, {mod}, false));
            m_doc->SetDispSculptActive(m_tabs && m_tabs->currentIndex() == 1);
            RefreshFromFace();
            return;
        }
    }

    void FaceEditDialog::DestroyDisplacement()
    {
        const auto& ref = m_doc->GetSelectedFace();
        if (!ref.valid || ref.entityId != 0)
            return;
        for (const auto& s : m_doc->GetMap().worldSolids)
        {
            if (s.id != ref.solidId || ref.faceIndex >= s.faces.size())
                continue;
            MapFormat::MapSolid mod = s;
            mod.faces[ref.faceIndex].hasDisplacement = false;
            mod.faces[ref.faceIndex].displacement = MapFormat::MapDisplacement{};
            m_doc->GetUndoStack()->push(new ReplaceSolidsCommand(m_doc, "Destroy Displacement", {s}, {mod}, false));
            RefreshFromFace();
            return;
        }
    }

    void FaceEditDialog::ApplyDisplacementSettings()
    {
        const auto& ref = m_doc->GetSelectedFace();
        if (!ref.valid || ref.entityId != 0)
            return;
        for (const auto& s : m_doc->GetMap().worldSolids)
        {
            if (s.id != ref.solidId || ref.faceIndex >= s.faces.size())
                continue;
            MapFormat::MapSolid mod = s;
            auto& f = mod.faces[ref.faceIndex];
            if (!f.hasDisplacement)
                return;
            int newPwr = m_dispPower->currentData().toInt();
            if (newPwr == f.displacement.power && f.displacement.material2 == m_dispMat2->text().trimmed().toStdString())
                return;
            if (newPwr != f.displacement.power)
            {
                int oldSz = (1 << f.displacement.power) + 1;
                int newSz = (1 << newPwr) + 1;
                auto resample = [](const std::vector<float>& src, int oldSize, int newSize)
                {
                    if (src.size() < static_cast<size_t>(oldSize) * oldSize)
                        return std::vector<float>(static_cast<size_t>(newSize) * newSize, 0.0f);
                    std::vector<float> dst(static_cast<size_t>(newSize) * newSize, 0.0f);
                    for (int y = 0; y < newSize; ++y)
                    {
                        float fv = static_cast<float>(y) / static_cast<float>(newSize - 1) * (oldSize - 1);
                        int y0 = static_cast<int>(fv);
                        int y1 = std::min(y0 + 1, oldSize - 1);
                        float fy = fv - y0;
                        for (int x = 0; x < newSize; ++x)
                        {
                            float fu = static_cast<float>(x) / static_cast<float>(newSize - 1) * (oldSize - 1);
                            int x0 = static_cast<int>(fu);
                            int x1 = std::min(x0 + 1, oldSize - 1);
                            float fx = fu - x0;
                            size_t r0 = static_cast<size_t>(y0) * oldSize;
                            size_t r1 = static_cast<size_t>(y1) * oldSize;
                            float top = src[r0 + x0] + (src[r0 + x1] - src[r0 + x0]) * fx;
                            float bot = src[r1 + x0] + (src[r1 + x1] - src[r1 + x0]) * fx;
                            dst[static_cast<size_t>(y) * newSize + x] = top + (bot - top) * fy;
                        }
                    }
                    return dst;
                };
                f.displacement.distances = resample(f.displacement.distances, oldSz, newSz);
                f.displacement.alphas = resample(f.displacement.alphas, oldSz, newSz);
                f.displacement.power = newPwr;
            }
            f.displacement.material2 = m_dispMat2->text().trimmed().toStdString();
            m_doc->GetUndoStack()->push(new ReplaceSolidsCommand(m_doc, "Edit Displacement", {s}, {mod}, false));
            RefreshFromFace();
            return;
        }
    }

    void FaceEditDialog::SewSelectedDisplacements()
    {
        m_doc->SewSelectedDisplacements();
        RefreshFromFace();
    }

} // namespace Editor
