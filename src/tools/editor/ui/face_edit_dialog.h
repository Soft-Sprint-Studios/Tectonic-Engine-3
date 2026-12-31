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
