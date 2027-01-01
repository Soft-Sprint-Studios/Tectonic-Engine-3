/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QString>

namespace Editor
{
    class MaterialLibrary;

    class TextureBrowserDialog : public QDialog
    {
        Q_OBJECT

    public:
        TextureBrowserDialog(MaterialLibrary& mats, const QString& currentMat, QWidget* parent = nullptr);
        QString GetSelectedMaterial() const
        {
            return m_selected;
        }

    private:
        void Populate(const QString& filter);

        MaterialLibrary& m_mats;
        QLineEdit* m_filter = nullptr;
        QListWidget* m_list = nullptr;
        QString m_selected;
    };
} // namespace Editor
