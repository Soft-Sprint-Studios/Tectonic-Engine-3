/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QCheckBox>
#include <QDialog>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>

namespace Editor
{
    class Document;

    class CompileDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit CompileDialog(Document* doc, QWidget* parent = nullptr);

    private slots:
        void StartCompile();

    private:
        Document* m_doc = nullptr;

        QSpinBox* m_giSamples = nullptr;
        QSpinBox* m_bounces = nullptr;
        QCheckBox* m_launchEngine = nullptr;
        QPlainTextEdit* m_log = nullptr;
        QPushButton* m_runBtn = nullptr;
        QProcess* m_proc = nullptr;
        QString m_mapName;
        QString m_tempMapPath;
    };
} // namespace Editor
