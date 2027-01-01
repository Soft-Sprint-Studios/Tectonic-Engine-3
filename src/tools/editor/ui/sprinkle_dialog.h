/* SPDX-License-Identifier: 0BSD */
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
