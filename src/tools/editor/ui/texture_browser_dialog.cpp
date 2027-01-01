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
#include "texture_browser_dialog.h"
#include "material_library.h"
#include <QDialogButtonBox>
#include <QVBoxLayout>

namespace Editor
{
    TextureBrowserDialog::TextureBrowserDialog(MaterialLibrary& mats, const QString& currentMat, QWidget* parent)
        : QDialog(parent), m_mats(mats), m_selected(currentMat)
    {
        setWindowTitle("Texture Browser");
        resize(760, 540);

        auto* layout = new QVBoxLayout(this);
        m_filter = new QLineEdit(this);
        m_filter->setPlaceholderText("Filter materials...");
        layout->addWidget(m_filter);

        m_list = new QListWidget(this);
        m_list->setViewMode(QListWidget::IconMode);
        m_list->setIconSize(QSize(96, 96));
        m_list->setGridSize(QSize(124, 130));
        m_list->setResizeMode(QListWidget::Adjust);
        m_list->setMovement(QListWidget::Static);
        layout->addWidget(m_list, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        layout->addWidget(buttons);

        connect(m_filter, &QLineEdit::textChanged, this, &TextureBrowserDialog::Populate);
        connect(m_list, &QListWidget::currentTextChanged, this,
                [this](const QString& t)
                {
                    if (!t.isEmpty())
                        m_selected = t;
                });
        connect(m_list, &QListWidget::itemDoubleClicked, this,
                [this](QListWidgetItem* item)
                {
                    m_selected = item->text();
                    accept();
                });

        Populate("");
    }

    void TextureBrowserDialog::Populate(const QString& filter)
    {
        m_list->clear();
        for (const QString& name : m_mats.GetMaterialNames())
        {
            if (name.startsWith("models/"))
                continue;
            if (!filter.isEmpty() && !name.contains(filter, Qt::CaseInsensitive))
                continue;
            auto* item = new QListWidgetItem(QIcon(m_mats.GetThumbnail(name.toStdString())), name, m_list);
            if (name == m_selected)
                m_list->setCurrentItem(item);
        }
    }
} // namespace Editor
