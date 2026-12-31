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
#include "sound_browser_dialog.h"
#include "sound_preview.h"
#include <QDialogButtonBox>
#include <QDir>
#include <QDirIterator>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <algorithm>
#include <vector>

namespace Editor
{
    SoundBrowserDialog::SoundBrowserDialog(const QString& gameDir, const QString& currentSound, QWidget* parent)
        : QDialog(parent), m_gameDir(gameDir), m_selected(currentSound)
    {
        setWindowTitle("Sound Browser");
        resize(640, 480);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(8, 8, 8, 8);
        root->setSpacing(6);

        m_list = new QListWidget(this);
        m_list->setStyleSheet("QListWidget { background: #26262a; border: 1px solid #3c3c44; outline: 0; }"
                              "QListWidget::item { color: #dcdce2; padding: 4px 6px; }"
                              "QListWidget::item:hover { background: #36363e; }"
                              "QListWidget::item:selected { background: #5a3c24; color: #ffffff; }");
        root->addWidget(m_list, 1);

        auto* bottomRow = new QHBoxLayout();
        bottomRow->addWidget(new QLabel("Filter:", this));
        m_filter = new QLineEdit(this);
        m_filter->setPlaceholderText("Filter sounds...");
        m_filter->setClearButtonEnabled(true);
        bottomRow->addWidget(m_filter, 1);

        m_playBtn = new QPushButton("Play", this);
        m_playBtn->setFixedWidth(64);
        m_playBtn->setAutoDefault(false);
        m_playBtn->setEnabled(false);
        bottomRow->addWidget(m_playBtn);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        bottomRow->addWidget(buttons);
        root->addLayout(bottomRow);

        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(this, &QDialog::finished, this, [](int) { SoundPreview::Instance().Stop(); });
        connect(m_filter, &QLineEdit::textChanged, this, &SoundBrowserDialog::ApplyFilter);
        connect(m_playBtn, &QPushButton::clicked, this, &SoundBrowserDialog::TogglePreview);
        connect(&SoundPreview::Instance(), &SoundPreview::StateChanged, this,
                [this](bool playing, QObject* owner) { m_playBtn->setText((playing && owner == this) ? "Stop" : "Play"); });

        connect(m_list, &QListWidget::currentItemChanged, this,
                [this](QListWidgetItem* item, QListWidgetItem*)
                {
                    if (item)
                        m_selected = item->data(Qt::UserRole).toString();
                    if (SoundPreview::Instance().IsPlayingFor(this))
                        SoundPreview::Instance().Stop();
                    m_playBtn->setEnabled(item != nullptr);
                });
        connect(m_list, &QListWidget::itemDoubleClicked, this,
                [this](QListWidgetItem* item)
                {
                    if (item)
                    {
                        m_selected = item->data(Qt::UserRole).toString();
                        accept();
                    }
                });

        Populate();
    }

    SoundBrowserDialog::~SoundBrowserDialog()
    {
        if (SoundPreview::Instance().IsPlayingFor(this))
            SoundPreview::Instance().Stop();
    }

    void SoundBrowserDialog::Populate()
    {
        m_list->clear();
        if (m_gameDir.isEmpty())
            return;

        QDir baseDir(m_gameDir);
        QDir soundsDir(baseDir.filePath("sounds"));
        if (!soundsDir.exists())
            return;

        struct SoundEntry
        {
            QString relPath;
            QString displayName;
        };

        std::vector<SoundEntry> entries;
        QDirIterator it(soundsDir.absolutePath(), {"*.mp3", "*.MP3"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext())
        {
            QString absPath = it.next();
            QString relPath = QDir::fromNativeSeparators(baseDir.relativeFilePath(absPath));
            QString displayName = QDir::fromNativeSeparators(soundsDir.relativeFilePath(absPath));
            entries.push_back({relPath, displayName});
        }

        std::sort(entries.begin(), entries.end(), [](const SoundEntry& a, const SoundEntry& b)
                  { return QString::compare(a.displayName, b.displayName, Qt::CaseInsensitive) < 0; });

        QString normalizedSel = QDir::fromNativeSeparators(m_selected.trimmed());
        QListWidgetItem* selectedItem = nullptr;

        for (const auto& entry : entries)
        {
            auto* item = new QListWidgetItem(entry.displayName, m_list);
            item->setData(Qt::UserRole, entry.relPath);
            item->setToolTip(entry.relPath);

            if (!normalizedSel.isEmpty() && (QString::compare(entry.relPath, normalizedSel, Qt::CaseInsensitive) == 0 ||
                                             QString::compare(entry.displayName, normalizedSel, Qt::CaseInsensitive) == 0))
            {
                selectedItem = item;
            }
        }

        if (selectedItem)
        {
            m_list->setCurrentItem(selectedItem);
            m_list->scrollToItem(selectedItem, QAbstractItemView::PositionAtCenter);
            m_playBtn->setEnabled(true);
        }
    }

    void SoundBrowserDialog::ApplyFilter(const QString& filter)
    {
        for (int i = 0; i < m_list->count(); ++i)
        {
            QListWidgetItem* item = m_list->item(i);
            bool match = filter.isEmpty() || item->data(Qt::UserRole).toString().contains(filter, Qt::CaseInsensitive);
            item->setHidden(!match);
        }
    }

    void SoundBrowserDialog::TogglePreview()
    {
        if (SoundPreview::Instance().IsPlayingFor(this))
        {
            SoundPreview::Instance().Stop();
            return;
        }

        QListWidgetItem* item = m_list->currentItem();
        if (!item)
            return;

        QString relPath = item->data(Qt::UserRole).toString();
        if (!SoundPreview::Instance().Play(m_gameDir, relPath, this))
            m_playBtn->setText("Play");
    }
} // namespace Editor
