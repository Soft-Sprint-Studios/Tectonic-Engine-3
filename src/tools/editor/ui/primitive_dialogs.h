/* SPDX-License-Identifier: 0BSD */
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
