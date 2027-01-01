/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QString>

namespace Editor
{
    class SoundBrowserDialog : public QDialog
    {
        Q_OBJECT

    public:
        SoundBrowserDialog(const QString& gameDir, const QString& currentSound, QWidget* parent = nullptr);
        ~SoundBrowserDialog() override;

        QString GetSelectedSound() const
        {
            return m_selected;
        }

    private slots:
        void ApplyFilter(const QString& filter);
        void TogglePreview();

    private:
        void Populate();

        QString m_gameDir;
        QString m_selected;
        QLineEdit* m_filter = nullptr;
        QListWidget* m_list = nullptr;
        QPushButton* m_playBtn = nullptr;
    };
} // namespace Editor
