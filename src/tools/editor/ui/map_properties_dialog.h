/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QComboBox>
#include <QDialog>
#include <QTableWidget>

namespace Editor
{
    class Document;

    class MapPropertiesDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit MapPropertiesDialog(Document* doc, QWidget* parent = nullptr);

    private slots:
        void ApplyAndAccept();

    private:
        void PopulateSkyboxes();
        void LoadProperties();

        Document* m_doc = nullptr;
        QComboBox* m_skyCombo = nullptr;
    };
} // namespace Editor
