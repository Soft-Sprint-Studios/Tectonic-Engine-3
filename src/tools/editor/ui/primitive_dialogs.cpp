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
#include "primitive_dialogs.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

namespace Editor
{
    ArchDialog::ArchDialog(QWidget* parent) : QDialog(parent)
    {
        setWindowTitle("Arch Properties");
        auto* root = new QVBoxLayout(this);
        auto* form = new QFormLayout();

        m_wallWidth = new QDoubleSpinBox(this);
        m_wallWidth->setRange(0.05, 64.0);
        m_wallWidth->setValue(0.4);
        m_wallWidth->setSingleStep(0.1);
        m_sides = new QSpinBox(this);
        m_sides->setRange(3, 64);
        m_sides->setValue(8);
        m_arc = new QDoubleSpinBox(this);
        m_arc->setRange(-360.0, 360.0);
        m_arc->setValue(180.0);
        m_startAngle = new QDoubleSpinBox(this);
        m_startAngle->setRange(-360.0, 360.0);
        m_startAngle->setValue(0.0);
        m_addHeight = new QDoubleSpinBox(this);
        m_addHeight->setRange(-64.0, 64.0);
        m_addHeight->setValue(0.0);
        m_addHeight->setSingleStep(0.25);

        for (QDoubleSpinBox* spin : {m_wallWidth, m_arc, m_startAngle, m_addHeight})
            connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ArchDialog::OnParameterChanged);
        connect(m_sides, QOverload<int>::of(&QSpinBox::valueChanged), this, &ArchDialog::OnParameterChanged);

        form->addRow("Wall Width (m):", m_wallWidth);
        form->addRow("Number of Sides:", m_sides);
        form->addRow("Arc (degrees):", m_arc);
        form->addRow("Start Angle (deg):", m_startAngle);
        form->addRow("Add Height (m):", m_addHeight);
        root->addLayout(form);

        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(btns);
    }

    ArchParams ArchDialog::GetParams() const
    {
        ArchParams p;
        p.wallWidth = static_cast<float>(m_wallWidth->value());
        p.sides = m_sides->value();
        p.arcDegrees = static_cast<float>(m_arc->value());
        p.startAngle = static_cast<float>(m_startAngle->value());
        p.addHeight = static_cast<float>(m_addHeight->value());
        return p;
    }

    void ArchDialog::OnParameterChanged()
    {
        emit PreviewRequested();
    }

    TorusDialog::TorusDialog(QWidget* parent) : QDialog(parent)
    {
        setWindowTitle("Torus Properties");
        auto* root = new QVBoxLayout(this);
        auto* form = new QFormLayout();

        m_ringSides = new QSpinBox(this);
        m_ringSides->setRange(4, 32);
        m_ringSides->setValue(12);
        m_tubeSides = new QSpinBox(this);
        m_tubeSides->setRange(3, 16);
        m_tubeSides->setValue(6);
        m_tubeRadius = new QDoubleSpinBox(this);
        m_tubeRadius->setRange(0.05, 32.0);
        m_tubeRadius->setValue(0.35);
        m_tubeRadius->setSingleStep(0.05);

        connect(m_tubeRadius, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &TorusDialog::OnParameterChanged);
        connect(m_ringSides, QOverload<int>::of(&QSpinBox::valueChanged), this, &TorusDialog::OnParameterChanged);
        connect(m_tubeSides, QOverload<int>::of(&QSpinBox::valueChanged), this, &TorusDialog::OnParameterChanged);

        form->addRow("Ring Segments:", m_ringSides);
        form->addRow("Tube Sides:", m_tubeSides);
        form->addRow("Tube Radius (m):", m_tubeRadius);
        root->addLayout(form);

        auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(btns);
    }

    void TorusDialog::OnParameterChanged()
    {
        emit PreviewRequested();
    }

    TorusParams TorusDialog::GetParams() const
    {
        TorusParams p;
        p.ringSides = m_ringSides->value();
        p.tubeSides = m_tubeSides->value();
        p.tubeRadius = static_cast<float>(m_tubeRadius->value());
        return p;
    }
} // namespace Editor
