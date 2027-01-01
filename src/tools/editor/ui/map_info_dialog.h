/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>

namespace Editor
{
    class Document;

    class MapInfoDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit MapInfoDialog(Document* doc, QWidget* parent = nullptr);
    };
} // namespace Editor
