/* SPDX-License-Identifier: 0BSD */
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
