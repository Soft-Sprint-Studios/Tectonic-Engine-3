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
#include "replace_texture_dialog.h"
#include "document.h"
#include "texture_browser_dialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QPixmap>
#include <QVBoxLayout>

namespace Editor
{
    ReplaceTextureDialog::ReplaceTextureDialog(Document* doc, QWidget* parent) : QDialog(parent), m_doc(doc)
    {
        setWindowTitle("Replace Textures");
        setModal(true);

        m_from = new QLineEdit(QString::fromStdString(doc->GetActiveMaterial()), this);
        m_to = new QLineEdit(this);
        m_fromPreview = new QLabel(this);
        m_toPreview = new QLabel(this);
        for (auto* lbl : {m_fromPreview, m_toPreview})
        {
            lbl->setFixedSize(64, 64);
            lbl->setFrameShape(QFrame::Box);
            lbl->setAlignment(Qt::AlignCenter);
        }

        auto* fromBrowse = new QPushButton("Browse...", this);
        auto* toBrowse = new QPushButton("Browse...", this);
        fromBrowse->setAutoDefault(false);
        toBrowse->setAutoDefault(false);

        auto* fromCol = new QVBoxLayout;
        fromCol->addWidget(m_from);
        fromCol->addWidget(fromBrowse);
        auto* fromRow = new QHBoxLayout;
        fromRow->addWidget(m_fromPreview);
        fromRow->addLayout(fromCol, 1);

        auto* toCol = new QVBoxLayout;
        toCol->addWidget(m_to);
        toCol->addWidget(toBrowse);
        auto* toRow = new QHBoxLayout;
        toRow->addWidget(m_toPreview);
        toRow->addLayout(toCol, 1);

        m_scope = new QComboBox(this);
        m_scope->addItems({"Selected Faces", "Selected Brushes", "Entire Map"});

        m_error = new QLabel(this);
        m_error->setStyleSheet("color: #ff6666;");
        m_error->hide();

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("Replace");
        buttons->button(QDialogButtonBox::Ok)->setDefault(true);

        auto* form = new QFormLayout;
        form->addRow("Find:", fromRow);
        form->addRow("Replace with:", toRow);
        form->addRow("Replace in:", m_scope);

        auto* main = new QVBoxLayout(this);
        main->addLayout(form);
        main->addWidget(m_error);
        main->addWidget(buttons);

        connect(fromBrowse, &QPushButton::clicked, this, [this]() { BrowseFor(m_from, m_fromPreview); });
        connect(toBrowse, &QPushButton::clicked, this, [this]() { BrowseFor(m_to, m_toPreview); });
        connect(m_from, &QLineEdit::textChanged, this, [this]() { UpdatePreview(m_from, m_fromPreview); });
        connect(m_to, &QLineEdit::textChanged, this, [this]() { UpdatePreview(m_to, m_toPreview); });
        connect(buttons, &QDialogButtonBox::accepted, this, &ReplaceTextureDialog::OnReplace);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        UpdatePreview(m_from, m_fromPreview);
        UpdatePreview(m_to, m_toPreview);
    }

    void ReplaceTextureDialog::BrowseFor(QLineEdit* field, QLabel* preview)
    {
        TextureBrowserDialog dlg(m_doc->GetMaterials(), field->text(), this);
        if (dlg.exec() == QDialog::Accepted && !dlg.GetSelectedMaterial().isEmpty())
            field->setText(dlg.GetSelectedMaterial());
        UpdatePreview(field, preview);
    }

    void ReplaceTextureDialog::UpdatePreview(QLineEdit* field, QLabel* preview)
    {
        QString name = field->text().trimmed();
        QPixmap pm = name.isEmpty() ? QPixmap() : m_doc->GetMaterials().GetThumbnail(name.toStdString());
        if (pm.isNull())
        {
            preview->setPixmap(QPixmap());
            preview->setText(name.isEmpty() ? "" : "no preview");
        }
        else
        {
            preview->setPixmap(pm);
            preview->setText("");
        }
    }

    void ReplaceTextureDialog::OnReplace()
    {
        std::string from = m_from->text().trimmed().toStdString();
        std::string to = m_to->text().trimmed().toStdString();
        if (from.empty() || to.empty())
        {
            m_error->setText("Both textures are required.");
            m_error->show();
            return;
        }
        int replaced = m_doc->ReplaceTexture(from, to, static_cast<TextureReplaceScope>(m_scope->currentIndex()));
        if (replaced <= 0)
        {
            m_error->setText("No faces matched the Find texture.");
            m_error->show();
            return;
        }
        accept();
    }
} // namespace Editor
