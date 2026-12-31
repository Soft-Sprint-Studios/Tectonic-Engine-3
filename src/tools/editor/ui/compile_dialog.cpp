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
#include "compile_dialog.h"
#include "document.h"
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QVBoxLayout>

namespace Editor
{
    CompileDialog::CompileDialog(Document* doc, QWidget* parent) : QDialog(parent), m_doc(doc)
    {
        setWindowTitle("Compile");
        resize(620, 440);

        auto* root = new QVBoxLayout(this);
        auto* form = new QFormLayout();

        m_giSamples = new QSpinBox(this);
        m_giSamples->setRange(0, 1024);
        m_giSamples->setValue(64);

        m_bounces = new QSpinBox(this);
        m_bounces->setRange(0, 8);
        m_bounces->setValue(2);

        m_launchEngine = new QCheckBox("Run game after compiling", this);
        m_launchEngine->setChecked(true);
        form->addRow("GI Samples / Bounce:", m_giSamples);
        form->addRow("Light Bounces:", m_bounces);
        form->addRow("", m_launchEngine);
        root->addLayout(form);

        m_log = new QPlainTextEdit(this);
        m_log->setReadOnly(true);
        root->addWidget(m_log, 1);

        auto* row = new QHBoxLayout();
        row->addStretch(1);
        m_runBtn = new QPushButton("Compile", this);
        auto* closeBtn = new QPushButton("Close", this);
        row->addWidget(m_runBtn);
        row->addWidget(closeBtn);
        root->addLayout(row);

        m_proc = new QProcess(this);
        m_proc->setProcessChannelMode(QProcess::MergedChannels);

        connect(m_runBtn, &QPushButton::clicked, this, &CompileDialog::StartCompile);
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);
        connect(m_proc, &QProcess::readyReadStandardOutput, this,
                [this]() { m_log->appendPlainText(QString::fromLocal8Bit(m_proc->readAllStandardOutput()).trimmed()); });
        connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                [this](int code, QProcess::ExitStatus)
                {
                    m_runBtn->setEnabled(true);
                    m_log->appendPlainText(QString("\n[TectonicBuild exited with code %1]").arg(code));
                    if (!m_tempMapPath.isEmpty())
                    {
                        QFile::remove(m_tempMapPath);
                        m_tempMapPath.clear();
                    }
                    if (code == 0 && m_launchEngine->isChecked())
                    {
                        QString launcher = QDir(QCoreApplication::applicationDirPath()).filePath("Launcher");
                        QProcess::startDetached(launcher, {"+map", m_mapName}, QCoreApplication::applicationDirPath());
                    }
                });
    }

    void CompileDialog::StartCompile()
    {
        if (m_doc->GetFilePath().isEmpty())
        {
            QMessageBox::information(this, "Save Required", "Please save your .map file first before compiling.");
            return;
        }

        QString err;
        if (m_doc->IsDirty() && !m_doc->SaveToFile(m_doc->GetFilePath(), err))
        {
            QMessageBox::warning(this, "Save Failed", err);
            return;
        }

        QFileInfo mapInfo(m_doc->GetFilePath());
        m_mapName = mapInfo.baseName();

        m_tempMapPath = QDir::temp().filePath(m_mapName + "_cordon_compile.map");
        QFile tempFile(m_tempMapPath);
        if (!tempFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        {
            QMessageBox::warning(this, "Compile Failed", "Could not create temporary compile map.");
            return;
        }
        QTextStream tempOut(&tempFile);
        tempOut << QString::fromStdString(MapFormat::Serialize(m_doc->MakeCompileMap()));
        tempOut.flush();
        tempFile.close();

        QString appDir = QCoreApplication::applicationDirPath();
        QDir(appDir).mkpath("maps");
        QString outBmap = QDir(appDir).filePath("maps/" + m_mapName + ".bmap");
        QString compilerExe = QDir(appDir).filePath("TectonicBuild");

        QStringList args = {m_tempMapPath,  outBmap,
                            "--gi-samples", QString::number(m_giSamples->value()),
                            "--bounces",    QString::number(m_bounces->value())};
        if (!m_doc->GetMaterials().GetGameDirectory().isEmpty())
            args << "--assets" << m_doc->GetMaterials().GetGameDirectory();
        else
            args << "--assets" << mapInfo.absolutePath();

        m_log->clear();
        m_log->appendPlainText(compilerExe + " " + args.join(" "));
        m_runBtn->setEnabled(false);
        m_proc->setWorkingDirectory(appDir);

        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        QString libPath = appDir;
        if (env.contains("LD_LIBRARY_PATH"))
            libPath = appDir + ":" + env.value("LD_LIBRARY_PATH");
        env.insert("LD_LIBRARY_PATH", libPath);
        m_proc->setProcessEnvironment(env);

        m_proc->start(compilerExe, args);
    }
} // namespace Editor
