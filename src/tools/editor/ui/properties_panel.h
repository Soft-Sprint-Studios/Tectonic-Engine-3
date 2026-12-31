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
#pragma once
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QListWidget>
#include <QSpinBox>
#include <QWidget>

namespace Editor
{
    class Document;

    class PropertiesPanel : public QWidget
    {
        Q_OBJECT

    public:
        explicit PropertiesPanel(Document* doc, QWidget* parent = nullptr);

    public slots:
        void RefreshAll();
        void RefreshVisgroups();

    signals:
        void RequestBrowseTexture();

    private:
        bool eventFilter(QObject* watched, QEvent* event) override;
        void RefreshCordons();
        void RefreshObjectList();
        Document* m_doc = nullptr;
        QLabel* m_texThumb = nullptr;
        QComboBox* m_texCombo = nullptr;

        QGroupBox* m_newObjectsGroup = nullptr;
        QComboBox* m_categoryCombo = nullptr;
        QComboBox* m_objectCombo = nullptr;
        QLabel* m_sidesLabel = nullptr;
        QSpinBox* m_sidesSpin = nullptr;

        QListWidget* m_userVisList = nullptr;
        QListWidget* m_autoVisList = nullptr;
        QListWidget* m_cordonList = nullptr;
        bool m_updating = false;
    };
} // namespace Editor
