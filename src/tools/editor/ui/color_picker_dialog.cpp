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
#include "color_picker_dialog.h"
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>

namespace Editor
{
    namespace
    {
        QSpinBox* MakeColorSpin(QWidget* parent)
        {
            auto* sp = new QSpinBox(parent);
            sp->setRange(0, 255);
            return sp;
        }
    } // namespace

    class PickerWidget : public QWidget
    {
    public:
        explicit PickerWidget(QWidget* parent = nullptr) : QWidget(parent)
        {
            setMinimumSize(280, 210);
        }

        void SetColor(const QColor& c)
        {
            int h = 0, s = 0, v = 0;
            c.getHsv(&h, &s, &v);
            if (h >= 0)
                m_hue = h;
            m_sat = s / 255.0f;
            m_val = v / 255.0f;
            m_color = QColor::fromHsv(m_hue, s, v);
            update();
        }

        QColor GetColor() const
        {
            return m_color;
        }

        std::function<void()> onChanged;

    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);

            for (int x = 0; x < width(); ++x)
            {
                int h = width() > 1 ? x * 359 / (width() - 1) : 0;
                p.setPen(QColor::fromHsv(h, 255, 255));
                p.drawLine(x, 0, x, kHueHeight - 1);
            }

            int hy = m_hue * (width() - 1) / 359;
            p.setPen(QPen(Qt::white, 2));
            p.drawLine(hy, 0, hy, kHueHeight - 1);
            p.setPen(QPen(Qt::black, 1));
            p.drawLine(hy + 1, 0, hy + 1, kHueHeight - 1);

            QRect svRect(0, kHueHeight + kGap, width(), height() - kHueHeight - kGap);
            QLinearGradient base(svRect.topLeft(), svRect.topRight());
            base.setColorAt(0.0, Qt::white);
            base.setColorAt(1.0, QColor::fromHsv(m_hue, 255, 255));
            p.fillRect(svRect, base);

            QLinearGradient shade(svRect.bottomLeft(), svRect.topLeft());
            shade.setColorAt(0.0, QColor(0, 0, 0, 255));
            shade.setColorAt(1.0, QColor(0, 0, 0, 0));
            p.fillRect(svRect, shade);

            int cx = svRect.left() + int(m_sat * (svRect.width() - 1));
            int cy = svRect.top() + int((1.0f - m_val) * (svRect.height() - 1));
            p.setPen(QPen(Qt::black, 3));
            p.drawEllipse(QPoint(cx, cy), 6, 6);
            p.setPen(QPen(Qt::white, 1));
            p.drawEllipse(QPoint(cx, cy), 6, 6);
        }

        void mousePressEvent(QMouseEvent* e) override
        {
            Handle(e);
        }

        void mouseMoveEvent(QMouseEvent* e) override
        {
            if (e->buttons() & Qt::LeftButton)
                Handle(e);
        }

    private:
        void Handle(QMouseEvent* e)
        {
            if (e->pos().y() < kHueHeight + kGap / 2)
            {
                int w = std::max(1, width() - 1);
                m_hue = std::clamp(e->pos().x() * 359 / w, 0, 359);
            }
            else
            {
                QRect svRect(0, kHueHeight + kGap, width(), height() - kHueHeight - kGap);
                m_sat = std::clamp(float(e->pos().x()) / std::max(1, svRect.width() - 1), 0.0f, 1.0f);
                m_val = 1.0f - std::clamp(float(e->pos().y() - svRect.top()) / std::max(1, svRect.height() - 1), 0.0f, 1.0f);
            }
            m_color = QColor::fromHsv(m_hue, int(m_sat * 255.0f), int(m_val * 255.0f));
            update();
            if (onChanged)
                onChanged();
        }

        static constexpr int kHueHeight = 16;
        static constexpr int kGap = 8;

        QColor m_color = QColor(255, 255, 255);
        int m_hue = 0;
        float m_sat = 1.0f;
        float m_val = 1.0f;
    };

    ColorPickerDialog::ColorPickerDialog(const QColor& initial, QWidget* parent)
        : QDialog(parent), m_color(initial.isValid() ? initial : QColor(255, 255, 255))
    {
        setWindowTitle("Pick Color");
        setModal(true);

        m_picker = new PickerWidget(this);
        m_picker->SetColor(m_color);

        m_preview = new QLabel(this);
        m_preview->setFixedSize(56, 28);

        m_r = MakeColorSpin(this);
        m_g = MakeColorSpin(this);
        m_b = MakeColorSpin(this);

        auto* fields = new QHBoxLayout;
        fields->addWidget(m_preview);
        fields->addWidget(new QLabel("R", this));
        fields->addWidget(m_r);
        fields->addWidget(new QLabel("G", this));
        fields->addWidget(m_g);
        fields->addWidget(new QLabel("B", this));
        fields->addWidget(m_b);
        fields->addStretch(1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto* main = new QVBoxLayout(this);
        main->addWidget(m_picker);
        main->addLayout(fields);
        main->addWidget(buttons);

        m_picker->onChanged = [this]() { SyncFromPicker(); };
        connect(m_r, &QSpinBox::valueChanged, this, [this](int) { SyncFromSpins(); });
        connect(m_g, &QSpinBox::valueChanged, this, [this](int) { SyncFromSpins(); });
        connect(m_b, &QSpinBox::valueChanged, this, [this](int) { SyncFromSpins(); });

        SyncFromPicker();
    }

    QColor ColorPickerDialog::selectedColor() const
    {
        return m_color;
    }

    void ColorPickerDialog::SyncFromPicker()
    {
        m_updating = true;
        m_color = m_picker->GetColor();
        m_preview->setStyleSheet(QString("background-color: %1; border: 1px solid #888;").arg(m_color.name()));
        m_r->setValue(m_color.red());
        m_g->setValue(m_color.green());
        m_b->setValue(m_color.blue());
        m_updating = false;
    }

    void ColorPickerDialog::SyncFromSpins()
    {
        if (m_updating)
            return;
        m_updating = true;
        m_color = QColor(m_r->value(), m_g->value(), m_b->value());
        m_picker->SetColor(m_color);
        m_preview->setStyleSheet(QString("background-color: %1; border: 1px solid #888;").arg(m_color.name()));
        m_updating = false;
    }
} // namespace Editor
