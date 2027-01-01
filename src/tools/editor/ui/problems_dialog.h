/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>
#include <QListWidget>

namespace Editor
{
    class Document;

    class ProblemsDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit ProblemsDialog(Document* doc, QWidget* parent = nullptr);

    private slots:
        void RunCheck();
        void OnItemSelected();

    private:
        Document* m_doc = nullptr;
        QListWidget* m_list = nullptr;
    };
} // namespace Editor
