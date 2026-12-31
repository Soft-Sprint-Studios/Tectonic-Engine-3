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
#include "entity_data.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <glm/glm.hpp>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace Editor
{
    class Document;

    class EntityPropertiesDialog : public QDialog
    {
        Q_OBJECT

    signals:
        void PointAtRequested();

    public:
        explicit EntityPropertiesDialog(Document* doc, QWidget* parent = nullptr);
        void SetAnglesFromPoint(const glm::vec3& entityOrigin, const glm::vec3& targetPoint);

    public slots:
        void LoadFromSelection();

    private slots:
        void RebuildClassFields(const std::string& className);
        void RefreshOutputEditor();
        void RefreshInputChoicesForTarget(const QString& targetName);
        void AddOutput();
        void DeleteSelectedOutput();
        void CopySelectedOutput();
        void PasteOutput();
        void ApplyChanges();
        void RefreshVisgroups();

    private:
        Document* m_doc = nullptr;
        uint32_t m_entityId = 0;
        std::map<std::string, std::string> m_workingKV;
        std::vector<std::pair<std::string, EntityIO>> m_workingOutputs;
        std::pair<std::string, EntityIO> m_copiedOutput;
        bool m_hasCopiedOutput = false;
        int m_workingFlags = 0;

        QComboBox* m_classCombo = nullptr;
        QLineEdit* m_originEdit = nullptr;
        QLineEdit* m_anglesEdit = nullptr;

        QWidget* m_fieldsContainer = nullptr;
        QFormLayout* m_fieldsForm = nullptr;
        std::vector<std::pair<std::string, std::function<std::string()>>> m_fieldGetters;

        QTableWidget* m_outTable = nullptr;
        QComboBox* m_outNameCombo = nullptr;
        QComboBox* m_outTargetCombo = nullptr;
        QComboBox* m_outInputCombo = nullptr;
        QLineEdit* m_outParamEdit = nullptr;
        QDoubleSpinBox* m_outDelaySpin = nullptr;
        QCheckBox* m_outOnceCheck = nullptr;
        bool m_updatingOut = false;

        QWidget* m_flagsContainer = nullptr;
        std::vector<std::pair<int, QCheckBox*>> m_flagChecks;

        QPushButton* m_moveToWorldBtn = nullptr;
        QPushButton* m_pointAtBtn = nullptr;
        QListWidget* m_vgList = nullptr;
        uint32_t m_solidId = 0;
        bool m_brushMode = false;
    };
} // namespace Editor
