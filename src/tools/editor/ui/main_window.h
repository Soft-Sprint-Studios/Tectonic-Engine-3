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
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenu>
#include <QCloseEvent>
#include <QSplitter>
#include <glm/glm.hpp>

namespace Editor
{
    class Document;
    class EntityPropertiesDialog;
    class FaceEditDialog;
    class SprinkleDialog;
    class PropertiesPanel;
    class Viewport3D;
    class Viewport2D;

    class MainWindow : public QMainWindow
    {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget* parent = nullptr);
        void SyncEditorStateToMap();
        void ApplyEditorStateFromMap();
        bool OpenMap(const QString& path);

    protected:
        void closeEvent(QCloseEvent* event) override;

    private slots:
        void OnNewMap();
        void OnOpenMap();
        void OnSaveMap();
        void OnSaveMapAs();
        void OnSetGameDirectory();
        void OnRunMap();
        void OnMakeHollow();
        void OnCarve();
        void OnTieToEntity();
        void OnOpenProperties();
        void OnBrowseTexture();
        void OnCommitEnter();
        void ShowContextMenu(const QPoint& globalPos, const glm::vec3* worldPos);
        void UpdateWindowTitle();
        void UpdateCursorStatus(const glm::vec3& pos);

    private:
        void SetupMenusAndToolbar();
        void SetupToolPalette();
        void SetupRightPanel();
        void SetupViewports();
        void SetupShortcuts();

        Document* m_doc = nullptr;
        PropertiesPanel* m_props = nullptr;
        EntityPropertiesDialog* m_entityDlg = nullptr;
        FaceEditDialog* m_faceDlg = nullptr;
        SprinkleDialog* m_sprinkleDlg = nullptr;

        QSplitter* m_viewportRoot = nullptr;
        Viewport3D* m_view3D = nullptr;
        Viewport2D* m_viewTop = nullptr;
        Viewport2D* m_viewFront = nullptr;
        Viewport2D* m_viewSide = nullptr;

        QLabel* m_statusCoords = nullptr;
        QLabel* m_statusGrid = nullptr;
        QMenu* m_recentFilesMenu = nullptr;
        QStringList m_recentFiles;
        void AddToRecentFiles(const QString& path);
        void UpdateRecentFilesMenu();
    };
} // namespace Editor
