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
#include "brush_math.h"
#include <QDialog>
#include <QDoubleSpinBox>
#include <QSpinBox>

namespace Editor
{
    class ArchDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit ArchDialog(QWidget* parent = nullptr);
        ArchParams GetParams() const;

    signals:
        void PreviewRequested();

    private:
        void OnParameterChanged();
        QDoubleSpinBox* m_wallWidth = nullptr;
        QSpinBox* m_sides = nullptr;
        QDoubleSpinBox* m_arc = nullptr;
        QDoubleSpinBox* m_startAngle = nullptr;
        QDoubleSpinBox* m_addHeight = nullptr;
    };

    class TorusDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit TorusDialog(QWidget* parent = nullptr);
        TorusParams GetParams() const;

    signals:
        void PreviewRequested();

    private:
        void OnParameterChanged();
        QSpinBox* m_ringSides = nullptr;
        QSpinBox* m_tubeSides = nullptr;
        QDoubleSpinBox* m_tubeRadius = nullptr;
    };
} // namespace Editor
