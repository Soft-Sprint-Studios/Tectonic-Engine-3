/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QListWidget>
#include <QSpinBox>
#include <QWidget>

namespace Editor
{
    class Document;

    class PropertiesPanel : public QWidget
    {
        Q_OBJECT

    public:
        explicit PropertiesPanel(Document* doc, QWidget* parent = nullptr);

    public slots:
        void RefreshAll();
        void RefreshVisgroups();

    signals:
        void RequestBrowseTexture();

    private:
        bool eventFilter(QObject* watched, QEvent* event) override;
        void RefreshCordons();
        void RefreshObjectList();
        Document* m_doc = nullptr;
        QLabel* m_texThumb = nullptr;
        QComboBox* m_texCombo = nullptr;

        QGroupBox* m_newObjectsGroup = nullptr;
        QComboBox* m_categoryCombo = nullptr;
        QComboBox* m_objectCombo = nullptr;
        QLabel* m_sidesLabel = nullptr;
        QSpinBox* m_sidesSpin = nullptr;

        QListWidget* m_userVisList = nullptr;
        QListWidget* m_autoVisList = nullptr;
        QListWidget* m_cordonList = nullptr;
        bool m_updating = false;
    };
} // namespace Editor
