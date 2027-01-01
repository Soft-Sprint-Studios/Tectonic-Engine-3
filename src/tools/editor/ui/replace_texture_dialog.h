/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;

namespace Editor
{
    class Document;

    class ReplaceTextureDialog : public QDialog
    {
    public:
        explicit ReplaceTextureDialog(Document* doc, QWidget* parent = nullptr);

    private:
        void BrowseFor(QLineEdit* field, QLabel* preview);
        void UpdatePreview(QLineEdit* field, QLabel* preview);
        void OnReplace();

        Document* m_doc = nullptr;
        QLineEdit* m_from = nullptr;
        QLineEdit* m_to = nullptr;
        QLabel* m_fromPreview = nullptr;
        QLabel* m_toPreview = nullptr;
        QComboBox* m_scope = nullptr;
        QLabel* m_error = nullptr;
    };
} // namespace Editor
