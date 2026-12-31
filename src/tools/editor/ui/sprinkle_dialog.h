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
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QSlider>

namespace Editor
{
    class Document;

    class SprinkleDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit SprinkleDialog(Document* doc, QWidget* parent = nullptr);

    public slots:
        void RefreshPresets();

    protected:
        void closeEvent(QCloseEvent* event) override;

    private:
        Document* m_doc = nullptr;
        QComboBox* m_typeCombo = nullptr;
        QComboBox* m_modeCombo = nullptr;
        QSlider* m_densitySlider = nullptr;
        QLabel* m_densityLabel = nullptr;
        QDoubleSpinBox* m_offX = nullptr;
        QDoubleSpinBox* m_offY = nullptr;
        QDoubleSpinBox* m_gridX = nullptr;
        QDoubleSpinBox* m_gridY = nullptr;
        QCheckBox* m_useDefGrid = nullptr;
        QCheckBox* m_randomYaw = nullptr;
        QDoubleSpinBox* m_radiusSpin = nullptr;
        bool m_updating = false;
    };
} // namespace Editor
