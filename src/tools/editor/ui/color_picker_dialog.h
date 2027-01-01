/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QDialog>
#include <QColor>

class QLabel;
class QSpinBox;

namespace Editor
{
    class PickerWidget;

    class ColorPickerDialog : public QDialog
    {
    public:
        explicit ColorPickerDialog(const QColor& initial, QWidget* parent = nullptr);

        QColor selectedColor() const;

    private:
        void SyncFromPicker();
        void SyncFromSpins();

        QColor m_color;
        PickerWidget* m_picker = nullptr;
        QLabel* m_preview = nullptr;
        QSpinBox* m_r = nullptr;
        QSpinBox* m_g = nullptr;
        QSpinBox* m_b = nullptr;
        bool m_updating = false;
    };
} // namespace Editor
