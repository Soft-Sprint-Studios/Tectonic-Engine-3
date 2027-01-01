/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>

namespace Editor
{
    class Document;

    class FaceEditDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit FaceEditDialog(Document* doc, QWidget* parent = nullptr);

        bool IsDisplacementTabActive() const
        {
            return m_tabs && m_tabs->currentIndex() == 1;
        }

    public slots:
        void RefreshFromFace();

    protected:
        void showEvent(QShowEvent* event) override;
        void closeEvent(QCloseEvent* event) override;

    private slots:
        void PushFaceSettingsToDoc();
        void BrowseMaterial();
        void CreateDisplacement();
        void DestroyDisplacement();
        void ApplyDisplacementSettings();
        void SewSelectedDisplacements();

    private:
        Document* m_doc = nullptr;
        QTabWidget* m_tabs = nullptr;
        bool m_updating = false;

        QLabel* m_thumb = nullptr;
        QLineEdit* m_mat = nullptr;
        QDoubleSpinBox* m_shiftX = nullptr;
        QDoubleSpinBox* m_shiftY = nullptr;
        QDoubleSpinBox* m_scaleX = nullptr;
        QDoubleSpinBox* m_scaleY = nullptr;
        QDoubleSpinBox* m_rot = nullptr;
        QDoubleSpinBox* m_lmScale = nullptr;
        QDoubleSpinBox* m_uAxis[3] = {};
        QDoubleSpinBox* m_vAxis[3] = {};

        QPushButton* m_createDispBtn = nullptr;
        QPushButton* m_destroyDispBtn = nullptr;
        QComboBox* m_dispPower = nullptr;
        QLineEdit* m_dispMat2 = nullptr;
        QComboBox* m_dispMode = nullptr;
        QDoubleSpinBox* m_dispRadius = nullptr;
        QDoubleSpinBox* m_dispStrength = nullptr;
    };
} // namespace Editor
