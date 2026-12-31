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
#include "main_window.h"
#include "compile_dialog.h"
#include "map_info_dialog.h"
#include "map_properties_dialog.h"
#include "problems_dialog.h"
#include "document.h"
#include "editor_icons.h"
#include "entity_properties_dialog.h"
#include "face_edit_dialog.h"
#include "sprinkle_dialog.h"
#include "primitive_dialogs.h"
#include "properties_panel.h"
#include "texture_browser_dialog.h"
#include "replace_texture_dialog.h"
#include "viewport_2d.h"
#include "viewport_3d.h"
#include <QAction>
#include <QDateTime>
#include <QDir>
#include <QSaveFile>
#include <QTextStream>
#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QCloseEvent>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QShortcut>
#include <QStringList>
#include <QStatusBar>
#include <QSettings>
#include <QScreen>
#include <QGuiApplication>
#include <QTimer>
#include <QToolBar>

namespace Editor
{
    MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
    {
        m_doc = new Document(this);
        if (auto* screen = QGuiApplication::primaryScreen())
            showMaximized();
        else
            resize(1024, 1024);

        SetupMenusAndToolbar();
        {
            QSettings settings("SoftSprintStudios", "TectonicEdit");
            m_recentFiles = settings.value("recentFiles").toStringList();
            UpdateRecentFilesMenu();
        }
        SetupToolPalette();
        SetupRightPanel();
        SetupViewports();
        SetupShortcuts();

        QTimer* autosaveTimer = new QTimer(this);
        autosaveTimer->setInterval(5 * 60 * 1000);
        connect(autosaveTimer, &QTimer::timeout, this,
                [this]()
                {
                    if (m_doc->GetFilePath().isEmpty() || !m_doc->IsDirty())
                        return;
                    const QFileInfo info(m_doc->GetFilePath());
                    const QString stamp = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
                    const QString path = info.dir().filePath(info.completeBaseName() + "_autosave_" + stamp + ".map");
                    QSaveFile file(path);
                    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
                        return;
                    QTextStream out(&file);
                    SyncEditorStateToMap();
                    out << QString::fromStdString(MapFormat::Serialize(m_doc->GetMap()));
                    out.flush();
                    if (out.status() != QTextStream::Ok || !file.commit())
                        statusBar()->showMessage("Autosave failed: " + path, 5000);
                });
        autosaveTimer->start();

        m_statusCoords = new QLabel("0.00, 0.00, 0.00");
        m_statusGrid = new QLabel("Grid: 0.50m");
        statusBar()->addPermanentWidget(m_statusCoords);
        statusBar()->addPermanentWidget(m_statusGrid);

        connect(m_doc, &Document::DocumentChanged, this, &MainWindow::UpdateWindowTitle);
        connect(m_doc, &Document::GridChanged, this,
                [this](float g) { m_statusGrid->setText(QString("Grid: %1m").arg(QString::number(g))); });
        connect(m_doc, &Document::CarveModeChanged, this,
                [this]()
                {
                    if (m_doc->IsCarving())
                    {
                        statusBar()->showMessage(
                            QString("Carve: click brushes to carve them with %1 cutter brush(es) (Esc or right-click to stop).")
                                .arg(m_doc->GetCarveCutterCount()),
                            0);
                    }
                    else
                    {
                        statusBar()->clearMessage();
                    }
                });
        connect(m_doc, &Document::ToolChanged, this,
                [this](EditorTool tool)
                {
                    if (tool != EditorTool::Select && m_doc->IsCarving())
                        m_doc->CancelCarve();
                });
        connect(m_doc, &Document::ToolChanged, this,
                [this](EditorTool tool)
                {
                    if (tool == EditorTool::FaceEdit)
                    {
                        m_view3D->PrepareTextureThumbnails();
                        if (!m_faceDlg)
                            m_faceDlg = new FaceEditDialog(m_doc, this);
                        m_faceDlg->show();
                        m_faceDlg->raise();
                        m_doc->SetDispSculptActive(m_faceDlg->IsDisplacementTabActive());
                    }
                    else if (m_faceDlg && m_faceDlg->isVisible())
                    {
                        m_faceDlg->hide();
                        m_doc->SetDispSculptActive(false);
                    }
                    if (tool == EditorTool::Sprinkle)
                    {
                        if (!m_sprinkleDlg)
                            m_sprinkleDlg = new SprinkleDialog(m_doc, this);
                        m_sprinkleDlg->show();
                        m_sprinkleDlg->raise();
                    }
                    else if (m_sprinkleDlg && m_sprinkleDlg->isVisible())
                    {
                        m_sprinkleDlg->hide();
                    }
                });

        UpdateWindowTitle();

        QTimer::singleShot(0, this,
                           [this]()
                           {
                               if (m_view3D)
                                   m_view3D->setFocus();
                           });
    }

    void MainWindow::SetupMenusAndToolbar()
    {
        auto* fileMenu = menuBar()->addMenu("&File");
        fileMenu->addAction("&New", QKeySequence::New, this, &MainWindow::OnNewMap);
        fileMenu->addAction("&Open...", QKeySequence::Open, this, &MainWindow::OnOpenMap);
        m_recentFilesMenu = fileMenu->addMenu("Recent &Files");
        fileMenu->addAction("&Save", QKeySequence::Save, this, &MainWindow::OnSaveMap);
        fileMenu->addAction("Save &As...", QKeySequence::SaveAs, this, &MainWindow::OnSaveMapAs);
        fileMenu->addSeparator();
        fileMenu->addAction("&Run Map...", QKeySequence("F9"), this, &MainWindow::OnRunMap);
        fileMenu->addSeparator();
        fileMenu->addAction("Set &Game Directory...", this, &MainWindow::OnSetGameDirectory);
        fileMenu->addSeparator();
        fileMenu->addAction("E&xit", QKeySequence::Quit, this, &QWidget::close);

        auto* editMenu = menuBar()->addMenu("&Edit");
        auto* undoAct = m_doc->GetUndoStack()->createUndoAction(this, "&Undo");
        undoAct->setShortcut(QKeySequence::Undo);
        auto* redoAct = m_doc->GetUndoStack()->createRedoAction(this, "&Redo");
        redoAct->setShortcut(QKeySequence::Redo);
        editMenu->addAction(undoAct);
        editMenu->addAction(redoAct);
        editMenu->addSeparator();
        editMenu->addAction("&Copy", QKeySequence::Copy, m_doc, &Document::CopySelection);
        editMenu->addAction("&Paste", QKeySequence::Paste, this, [this]() { m_doc->PasteClipboard(nullptr); });
        editMenu->addAction("D&uplicate", QKeySequence("Ctrl+D"), m_doc, &Document::DuplicateSelection);
        editMenu->addAction("&Delete", QKeySequence::Delete, this,
                            [this]()
                            {
                                if (auto* le = qobject_cast<QLineEdit*>(QApplication::focusWidget()))
                                {
                                    le->del();
                                    return;
                                }
                                m_doc->DeleteSelected();
                            });
        editMenu->addSeparator();
        editMenu->addAction("&Properties...", QKeySequence("Alt+Return"), this, &MainWindow::OnOpenProperties);

        auto* toolsMenu = menuBar()->addMenu("&Tools");
        toolsMenu->addAction("Make &Hollow...", QKeySequence("Ctrl+H"), this, &MainWindow::OnMakeHollow);
        toolsMenu->addAction("&Carve", QKeySequence("Ctrl+K"), this, &MainWindow::OnCarve);
        toolsMenu->addAction("Create &Prefab from Selection...", this,
                             [this]()
                             {
                                 if (qobject_cast<QLineEdit*>(QApplication::focusWidget()))
                                     return;
                                 bool ok = false;
                                 const QString name =
                                     QInputDialog::getText(this, "Create Prefab", "Prefab name:", QLineEdit::Normal, QString(), &ok);
                                 if (!ok || name.trimmed().isEmpty())
                                     return;
                                 QString err;
                                 if (!m_doc->CreatePrefabFromSelection(name, err))
                                     QMessageBox::warning(this, "Create Prefab Failed", err);
                             });
        toolsMenu->addSeparator();
        toolsMenu->addAction("&Replace Texture...", this,
                             [this]()
                             {
                                 ReplaceTextureDialog dlg(m_doc, this);
                                 dlg.exec();
                             });
        toolsMenu->addSeparator();
        toolsMenu->addAction("&Tie to Entity...", QKeySequence("Ctrl+T"), this, &MainWindow::OnTieToEntity);
        toolsMenu->addAction("Move to &World", QKeySequence("Ctrl+Shift+W"), m_doc, &Document::MoveSelectedEntitiesToWorld);
        toolsMenu->addAction("&Group", QKeySequence("Ctrl+G"), this,
                             [this]()
                             {
                                 if (qobject_cast<QLineEdit*>(QApplication::focusWidget()))
                                     return;
                                 m_doc->GroupSelection();
                             });
        toolsMenu->addAction("&Ungroup", QKeySequence("Ctrl+U"), this,
                             [this]()
                             {
                                 if (qobject_cast<QLineEdit*>(QApplication::focusWidget()))
                                     return;
                                 m_doc->UngroupSelection();
                             });
        toolsMenu->addSeparator();
        auto* texLockAct = toolsMenu->addAction("Texture &Lock");
        texLockAct->setCheckable(true);
        texLockAct->setChecked(m_doc->GetTextureLock());
        connect(texLockAct, &QAction::toggled, m_doc, &Document::SetTextureLock);
        connect(m_doc, &Document::TextureLockChanged, texLockAct, &QAction::setChecked);
        toolsMenu->addSeparator();
        toolsMenu->addAction("Check for &Problems...", QKeySequence("Alt+P"), this,
                             [this]()
                             {
                                 ProblemsDialog dlg(m_doc, this);
                                 dlg.exec();
                             });
        toolsMenu->addAction("Map &Information...", QKeySequence("Ctrl+I"), this,
                             [this]()
                             {
                                 MapInfoDialog dlg(m_doc, this);
                                 dlg.exec();
                             });
        toolsMenu->addAction("Map &Properties...", this,
                             [this]()
                             {
                                 MapPropertiesDialog dlg(m_doc, this);
                                 dlg.exec();
                             });

        editMenu->addSeparator();
        editMenu->addAction("Smaller &Grid", QKeySequence("["), this,
                            [this]()
                            {
                                if (qobject_cast<QLineEdit*>(QApplication::focusWidget()))
                                    return;
                                m_doc->DecreaseGrid();
                            });
        editMenu->addAction("Larger G&rid", QKeySequence("]"), this,
                            [this]()
                            {
                                if (qobject_cast<QLineEdit*>(QApplication::focusWidget()))
                                    return;
                                m_doc->IncreaseGrid();
                            });
    }

    void MainWindow::SetupToolPalette()
    {
        auto* toolBar = new QToolBar("Tools", this);
        toolBar->setMovable(false);
        toolBar->setIconSize(QSize(26, 26));
        toolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
        addToolBar(Qt::LeftToolBarArea, toolBar);

        auto* group = new QActionGroup(this);
        group->setExclusive(true);

        auto addTool = [&](const QString& tip, EditorTool tool)
        {
            QAction* act = toolBar->addAction(CreateToolIcon(tool), tip);
            act->setCheckable(true);
            act->setToolTip(tip);
            group->addAction(act);
            connect(act, &QAction::triggered, this,
                    [this, tool]()
                    {
                        if (tool == EditorTool::Clip && m_doc->GetActiveTool() == EditorTool::Clip)
                            m_doc->CycleClipMode();
                        else
                            m_doc->SetActiveTool(tool);
                    });
            connect(m_doc, &Document::ToolChanged, this,
                    [act, tool](EditorTool cur)
                    {
                        if (cur == tool)
                            act->setChecked(true);
                    });
            return act;
        };

        auto* selAct = addTool("Selection Tool", EditorTool::Select);
        addTool("Block Tool", EditorTool::Block);
        addTool("Entity Tool", EditorTool::Entity);
        addTool("Toggle Texture Application", EditorTool::FaceEdit);

        auto* applyTexAct = toolBar->addAction(CreateApplyTextureIcon(), "Apply Current Texture");
        applyTexAct->setToolTip("Apply Current Texture to Selected Brushes");
        connect(applyTexAct, &QAction::triggered, m_doc, &Document::ApplyActiveMaterialToSelection);

        addTool("Decal Tool", EditorTool::Decal);
        addTool("Vertex Manipulation Tool", EditorTool::VertexEdit);
        addTool("Clipping Tool", EditorTool::Clip);
        addTool("Polygon Tool", EditorTool::Polygon);
        addTool("Sprinkle Tool", EditorTool::Sprinkle);
        selAct->setChecked(true);
    }

    void MainWindow::SetupRightPanel()
    {
        auto* dock = new QDockWidget(this);
        dock->setTitleBarWidget(new QWidget());
        dock->setAllowedAreas(Qt::RightDockWidgetArea);
        dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
        m_props = new PropertiesPanel(m_doc, dock);
        dock->setWidget(m_props);
        addDockWidget(Qt::RightDockWidgetArea, dock);

        connect(m_props, &PropertiesPanel::RequestBrowseTexture, this, &MainWindow::OnBrowseTexture);
    }

    void MainWindow::SetupViewports()
    {
        m_view3D = new Viewport3D(m_doc, this);
        m_viewTop = new Viewport2D(m_doc, OrthoAxis::TopXZ, this);
        m_viewFront = new Viewport2D(m_doc, OrthoAxis::FrontXY, this);
        m_viewSide = new Viewport2D(m_doc, OrthoAxis::SideZY, this);

        connect(m_viewTop, &Viewport2D::CursorWorldMoved, this, &MainWindow::UpdateCursorStatus);
        connect(m_viewFront, &Viewport2D::CursorWorldMoved, this, &MainWindow::UpdateCursorStatus);
        connect(m_viewSide, &Viewport2D::CursorWorldMoved, this, &MainWindow::UpdateCursorStatus);

        connect(m_view3D, &Viewport3D::PropertiesRequested, this, &MainWindow::OnOpenProperties);
        connect(m_view3D, &Viewport3D::RequestCommitEnter, this, &MainWindow::OnCommitEnter);
        connect(m_viewTop, &Viewport2D::PropertiesRequested, this, &MainWindow::OnOpenProperties);
        connect(m_viewFront, &Viewport2D::PropertiesRequested, this, &MainWindow::OnOpenProperties);
        connect(m_viewSide, &Viewport2D::PropertiesRequested, this, &MainWindow::OnOpenProperties);

        connect(m_view3D, &Viewport3D::ContextMenuRequested, this, [this](const QPoint& gp) { ShowContextMenu(gp, nullptr); });
        connect(m_viewTop, &Viewport2D::ContextMenuRequested, this,
                [this](const QPoint& gp, const glm::vec3& wp) { ShowContextMenu(gp, &wp); });
        connect(m_viewFront, &Viewport2D::ContextMenuRequested, this,
                [this](const QPoint& gp, const glm::vec3& wp) { ShowContextMenu(gp, &wp); });
        connect(m_viewSide, &Viewport2D::ContextMenuRequested, this,
                [this](const QPoint& gp, const glm::vec3& wp) { ShowContextMenu(gp, &wp); });

        auto* topSplit = new QSplitter(Qt::Horizontal, this);
        topSplit->addWidget(m_view3D);
        topSplit->addWidget(m_viewTop);

        auto* botSplit = new QSplitter(Qt::Horizontal, this);
        botSplit->addWidget(m_viewFront);
        botSplit->addWidget(m_viewSide);

        m_viewportRoot = new QSplitter(Qt::Vertical, this);
        m_viewportRoot->addWidget(topSplit);
        m_viewportRoot->addWidget(botSplit);
        m_viewportRoot->setSizes({450, 450});
        topSplit->setSizes({600, 600});
        botSplit->setSizes({600, 600});

        setCentralWidget(m_viewportRoot);
    }

    void MainWindow::SetupShortcuts()
    {
        auto bindViewportKey = [&](QKeySequence seq, auto fn)
        {
            auto* sc = new QShortcut(seq, m_viewportRoot);
            sc->setContext(Qt::WidgetWithChildrenShortcut);
            connect(sc, &QShortcut::activated, this, fn);
        };

        bindViewportKey(QKeySequence(Qt::Key_Backspace),
                        [this]()
                        {
                            if (m_doc->GetActiveTool() == EditorTool::Polygon && m_doc->HasPolygonPoints())
                                m_doc->PopPolygonPoint();
                            else
                                m_doc->DeleteSelected();
                        });
        bindViewportKey(QKeySequence(Qt::Key_Return), [this]() { OnCommitEnter(); });
        bindViewportKey(QKeySequence(Qt::Key_Enter), [this]() { OnCommitEnter(); });
        bindViewportKey(QKeySequence(Qt::Key_Escape),
                        [this]()
                        {
                            if (m_doc->HasSelectionDrag())
                            {
                                m_doc->CancelSelectionDrag();
                                return;
                            }
                            if (m_doc->IsCarving())
                            {
                                m_doc->CancelCarve();
                                return;
                            }
                            if (m_doc->HasPendingBox())
                                m_doc->ClearPendingBox();
                            else if (m_doc->HasClipLine())
                                m_doc->ClearClipLine();
                            else if (m_doc->HasPolygonPoints())
                                m_doc->ClearPolygonPoints();
                            else
                                m_doc->ClearSelection();
                            m_doc->SetActiveTool(EditorTool::Select);
                        });
        auto* zSc = new QShortcut(QKeySequence(Qt::Key_Z), this);
        zSc->setContext(Qt::ApplicationShortcut);
        connect(zSc, &QShortcut::activated, this,
                [this]()
                {
                    if (m_view3D)
                        m_view3D->ToggleMouseLook();
                });
    }

    void MainWindow::OnCommitEnter()
    {
        if (m_doc->HasSelectionDrag())
        {
            m_doc->CommitSelectionDrag();
            return;
        }
        if (m_doc->GetActiveTool() == EditorTool::Block && m_doc->HasPendingBox())
        {
            glm::vec3 bMin = m_doc->GetPendingBoxMin();
            glm::vec3 bMax = m_doc->GetPendingBoxMax();
            if (!m_doc->GetActivePrefab().isEmpty())
            {
                m_doc->ClearPendingBox();
                m_doc->PlaceActivePrefab(bMin, bMax);
                m_doc->SetActiveTool(EditorTool::Select);
                return;
            }
            BrushPrimitive prim = m_doc->GetActivePrimitive();

            if (prim == BrushPrimitive::Arch)
            {
                ArchDialog dlg(this);
                m_doc->ClearPrimitivePreview();
                auto updatePreview = [this, &dlg, bMin, bMax]()
                {
                    ArchParams ap = dlg.GetParams();
                    m_doc->SetPrimitivePreview(MakeArchSolids(0, bMin, bMax, ap, m_doc->GetActiveMaterial()));
                };
                connect(&dlg, &ArchDialog::PreviewRequested, this, updatePreview);
                updatePreview();
                const int result = dlg.exec();
                m_doc->ClearPrimitivePreview();
                if (result != QDialog::Accepted)
                    return;
                ArchParams ap = dlg.GetParams();
                m_doc->ClearPendingBox();
                m_doc->CommitNewPrimitive(bMin, bMax, &ap, nullptr);
                m_doc->SetActiveTool(EditorTool::Select);
            }
            else if (prim == BrushPrimitive::Torus)
            {
                TorusDialog dlg(this);
                m_doc->ClearPrimitivePreview();
                auto updatePreview = [this, &dlg, bMin, bMax]()
                {
                    TorusParams tp = dlg.GetParams();
                    m_doc->SetPrimitivePreview(MakeTorusSolids(0, bMin, bMax, tp, m_doc->GetActiveMaterial()));
                };
                connect(&dlg, &TorusDialog::PreviewRequested, this, updatePreview);
                updatePreview();
                const int result = dlg.exec();
                m_doc->ClearPrimitivePreview();
                if (result != QDialog::Accepted)
                    return;
                TorusParams tp = dlg.GetParams();
                m_doc->ClearPendingBox();
                m_doc->CommitNewPrimitive(bMin, bMax, nullptr, &tp);
                m_doc->SetActiveTool(EditorTool::Select);
            }
            else
            {
                m_doc->ClearPendingBox();
                m_doc->CommitNewPrimitive(bMin, bMax);
                m_doc->SetActiveTool(EditorTool::Select);
            }
        }
        else if (m_doc->GetActiveTool() == EditorTool::Clip && m_doc->HasClipLine())
        {
            m_doc->CommitClip();
        }
        else if (m_doc->GetActiveTool() == EditorTool::Polygon && m_doc->GetPolygonPoints().size() >= 3)
        {
            m_doc->CommitPolygon(2.0f);
        }
    }

    void MainWindow::ShowContextMenu(const QPoint& globalPos, const glm::vec3* worldPos)
    {
        QMenu menu(this);
        bool hasSel = !m_doc->GetSelectedSolids().empty() || !m_doc->GetSelectedEntities().empty();
        bool hasWorldSolids = !m_doc->GetSelectedSolids().empty();
        bool hasEnt = !m_doc->GetSelectedEntities().empty();

        bool hasBrushEnt = false;
        for (const auto& e : m_doc->GetMap().entities)
            if (m_doc->GetSelectedEntities().count(e.id) && !e.solids.empty())
                hasBrushEnt = true;

        if (m_doc->HasPendingBox())
        {
            menu.addAction("Create Object (Enter)", this, &MainWindow::OnCommitEnter);
            menu.addAction("Cancel Box (Esc)", m_doc, &Document::ClearPendingBox);
            menu.addSeparator();
        }
        if (m_doc->HasPolygonPoints())
        {
            menu.addAction("Create Polygon (Enter)", this, [this]() { m_doc->CommitPolygon(2.0f); });
            menu.addAction("Undo Last Point (Backspace)", m_doc, &Document::PopPolygonPoint);
            menu.addAction("Cancel Polygon (Esc)", m_doc, &Document::ClearPolygonPoints);
            menu.addSeparator();
        }
        if (m_doc->HasClipLine())
        {
            menu.addAction("Apply Clip (Enter)", m_doc, &Document::CommitClip);
            menu.addAction("Cycle Keep Mode (Shift+X)", m_doc, &Document::CycleClipMode);
            menu.addSeparator();
        }

        auto* copyAct = menu.addAction("Copy", m_doc, &Document::CopySelection);
        copyAct->setEnabled(hasSel);

        auto* pasteAct = menu.addAction("Paste", this, [this, wp = worldPos ? *worldPos : glm::vec3(0.0f), hasPos = (worldPos != nullptr)]()
                                        { m_doc->PasteClipboard(hasPos ? &wp : nullptr); });
        pasteAct->setEnabled(m_doc->HasClipboard());

        auto* dupAct = menu.addAction("Duplicate", m_doc, &Document::DuplicateSelection);
        dupAct->setEnabled(hasSel);

        auto* delAct = menu.addAction("Delete", m_doc, &Document::DeleteSelected);
        delAct->setEnabled(hasSel);

        menu.addSeparator();

        auto* hollowAct = menu.addAction("Make Hollow...", this, &MainWindow::OnMakeHollow);
        hollowAct->setEnabled(hasWorldSolids || hasBrushEnt);

        auto* tieAct = menu.addAction("Tie to Entity...", this, &MainWindow::OnTieToEntity);
        tieAct->setEnabled(hasWorldSolids);

        auto* moveWorldAct = menu.addAction("Move to World", m_doc, &Document::MoveSelectedEntitiesToWorld);
        moveWorldAct->setEnabled(hasBrushEnt);

        if (hasEnt)
        {
            menu.addSeparator();
            menu.addAction("Properties...", this, &MainWindow::OnOpenProperties);
        }

        menu.exec(globalPos);
    }

    void MainWindow::OnOpenProperties()
    {
        if (m_doc->GetSelectedEntities().empty() && m_doc->GetSelectedSolids().empty())
            return;
        if (!m_entityDlg)
        {
            m_entityDlg = new EntityPropertiesDialog(m_doc, this);
            connect(m_entityDlg, &EntityPropertiesDialog::PointAtRequested, this,
                    [this]()
                    {
                        m_entityDlg->hide();
                        m_view3D->EnterPointPickMode();
                    });
            connect(m_view3D, &Viewport3D::PointPicked, this,
                    [this](const glm::vec3& worldPos)
                    {
                        auto& sel = m_doc->GetSelectedEntities();
                        if (!sel.empty())
                        {
                            for (const auto& e : m_doc->GetMap().entities)
                            {
                                if (e.id == *sel.begin())
                                {
                                    m_entityDlg->SetAnglesFromPoint(e.origin, worldPos);
                                    m_entityDlg->show();
                                    m_entityDlg->raise();
                                    break;
                                }
                            }
                        }
                        else
                        {
                            m_entityDlg->show();
                            m_entityDlg->raise();
                        }
                    });
        }
        m_entityDlg->LoadFromSelection();
        m_entityDlg->show();
        m_entityDlg->raise();
    }

    void MainWindow::OnRunMap()
    {
        CompileDialog dlg(m_doc, this);
        dlg.exec();
    }

    void MainWindow::OnMakeHollow()
    {
        if (m_doc->GetSelectedSolids().empty() && m_doc->GetSelectedEntities().empty())
            return;
        bool ok = false;
        double thickness = QInputDialog::getDouble(
            this, "Make Hollow", "Wall thickness in meters (positive = inward, negative = outward):", 0.25, -32.0, 32.0, 3, &ok);
        if (ok && std::abs(thickness) >= 0.01)
            m_doc->MakeHollow(static_cast<float>(thickness));
    }

    void MainWindow::OnCarve()
    {
        if (m_doc->GetSelectedSolids().empty() && m_doc->GetSelectedEntities().empty())
        {
            statusBar()->showMessage("Carve: select the brush(es) or brush entities to carve with first.", 5000);
            return;
        }
        if (!m_doc->BeginCarve())
        {
            statusBar()->showMessage("Carve: cutters must be brushes without displacement faces.", 5000);
            return;
        }
        m_doc->SetActiveTool(EditorTool::Select);
    }

    void MainWindow::OnTieToEntity()
    {
        if (m_doc->GetSelectedSolids().empty())
            return;
        QStringList classes = m_doc->GetEntityDefs().GetSolidClassNames();
        if (classes.isEmpty())
            classes << "func_brush" << "func_door" << "func_breakable" << "trigger_multiple";

        bool ok = false;
        QString chosen = QInputDialog::getItem(this, "Tie to Entity", "Entity Class:", classes, 0, true, &ok);
        if (ok && !chosen.trimmed().isEmpty())
            m_doc->TieSelectionToEntity(chosen.trimmed().toStdString());
    }

    void MainWindow::OnBrowseTexture()
    {
        m_view3D->PrepareTextureThumbnails();
        TextureBrowserDialog dlg(m_doc->GetMaterials(), QString::fromStdString(m_doc->GetActiveMaterial()), this);
        if (dlg.exec() == QDialog::Accepted && !dlg.GetSelectedMaterial().isEmpty())
            m_doc->SetActiveMaterial(dlg.GetSelectedMaterial().toStdString());
    }

    void MainWindow::SyncEditorStateToMap()
    {
        auto& props = m_doc->GetMapMutable().properties;
        props["editor_grid"] = std::to_string(m_doc->GetGridSize());

        glm::vec3 pos(0.0f);
        float yaw = 0.0f;
        float pitch = 0.0f;
        if (m_view3D)
            m_view3D->GetCameraState(pos, yaw, pitch);
        props["editor_cam_pos"] =
            (QString::number(pos.x, 'g', 9) + " " + QString::number(pos.y, 'g', 9) + " " + QString::number(pos.z, 'g', 9)).toStdString();
        props["editor_cam_rot"] = (QString::number(yaw, 'g', 9) + " " + QString::number(pitch, 'g', 9)).toStdString();
    }

    void MainWindow::ApplyEditorStateFromMap()
    {
        const auto& props = m_doc->GetMap().properties;

        if (auto it = props.find("editor_grid"); it != props.end())
        {
            bool ok = false;
            const float grid = QString::fromStdString(it->second).toFloat(&ok);
            if (ok)
                m_doc->SetGridSize(grid);
        }

        const auto posIt = props.find("editor_cam_pos");
        const auto rotIt = props.find("editor_cam_rot");
        if (posIt == props.end() || rotIt == props.end() || !m_view3D)
            return;

        const QStringList posParts = QString::fromStdString(posIt->second).split(' ', Qt::SkipEmptyParts);
        const QStringList rotParts = QString::fromStdString(rotIt->second).split(' ', Qt::SkipEmptyParts);
        if (posParts.size() == 3 && rotParts.size() == 2)
        {
            const glm::vec3 pos(posParts[0].toFloat(), posParts[1].toFloat(), posParts[2].toFloat());
            m_view3D->SetCameraState(pos, rotParts[0].toFloat(), rotParts[1].toFloat());
        }
    }

    bool MainWindow::OpenMap(const QString& path)
    {
        QString err;
        if (!m_doc->LoadFromFile(path, err))
        {
            QMessageBox::warning(this, "Open Map Failed", err);
            return false;
        }
        AddToRecentFiles(path);
        ApplyEditorStateFromMap();
        m_view3D->PrepareTextureThumbnails();
        return true;
    }

    void MainWindow::AddToRecentFiles(const QString& path)
    {
        m_recentFiles.removeAll(path);
        m_recentFiles.prepend(path);
        while (m_recentFiles.size() > 10)
            m_recentFiles.removeLast();
        QSettings settings("SoftSprintStudios", "TectonicEdit");
        settings.setValue("recentFiles", m_recentFiles);
        UpdateRecentFilesMenu();
    }

    void MainWindow::UpdateRecentFilesMenu()
    {
        if (!m_recentFilesMenu)
            return;
        m_recentFilesMenu->clear();
        if (m_recentFiles.isEmpty())
        {
            m_recentFilesMenu->setEnabled(false);
            return;
        }
        m_recentFilesMenu->setEnabled(true);
        for (const QString& path : m_recentFiles)
        {
            QFileInfo info(path);
            auto* act = m_recentFilesMenu->addAction(info.fileName());
            act->setToolTip(path);
            connect(act, &QAction::triggered, this, [this, path]() { OpenMap(path); });
        }
        m_recentFilesMenu->addSeparator();
        auto* clearAct = m_recentFilesMenu->addAction("Clear Recent Files");
        connect(clearAct, &QAction::triggered, this,
                [this]()
                {
                    m_recentFiles.clear();
                    QSettings settings("SoftSprintStudios", "TectonicEdit");
                    settings.remove("recentFiles");
                    UpdateRecentFilesMenu();
                });
    }

    void MainWindow::closeEvent(QCloseEvent* event)
    {
        if (m_doc && m_doc->IsDirty())
        {
            QMessageBox box(QMessageBox::Warning, "Unsaved Changes", "The level has unsaved changes. Save before exiting?",
                            QMessageBox::NoButton, this);
            auto* saveBtn = box.addButton("Save", QMessageBox::AcceptRole);
            auto* dontBtn = box.addButton("Don't Save", QMessageBox::DestructiveRole);
            auto* cancelBtn = box.addButton("Cancel", QMessageBox::RejectRole);
            box.setDefaultButton(saveBtn);
            box.setEscapeButton(cancelBtn);
            box.exec();

            auto* clicked = box.clickedButton();
            if (clicked == saveBtn)
            {
                if (m_doc->GetFilePath().isEmpty())
                    OnSaveMapAs();
                else
                    OnSaveMap();
                if (m_doc->IsDirty())
                {
                    event->ignore();
                    return;
                }
            }
            else if (clicked != dontBtn)
            {
                event->ignore();
                return;
            }
        }
        QMainWindow::closeEvent(event);
    }

    void MainWindow::OnNewMap()
    {
        m_doc->NewMap();
    }

    void MainWindow::OnOpenMap()
    {
        QString path = QFileDialog::getOpenFileName(this, "Open Tectonic Map", QString(), "Tectonic Maps (*.map)");
        if (!path.isEmpty())
            OpenMap(path);
    }

    void MainWindow::OnSaveMap()
    {
        if (m_doc->GetFilePath().isEmpty())
        {
            OnSaveMapAs();
            return;
        }
        QString err;
        SyncEditorStateToMap();
        if (!m_doc->SaveToFile(m_doc->GetFilePath(), err))
            QMessageBox::warning(this, "Save Map Failed", err);
    }

    void MainWindow::OnSaveMapAs()
    {
        QString path = QFileDialog::getSaveFileName(this, "Save Tectonic Map", QString(), "Tectonic Maps (*.map)");
        if (path.isEmpty())
            return;
        if (!path.endsWith(".map"))
            path += ".map";
        QString err;
        SyncEditorStateToMap();
        if (!m_doc->SaveToFile(path, err))
            QMessageBox::warning(this, "Save Map Failed", err);
    }

    void MainWindow::OnSetGameDirectory()
    {
        QString dir = QFileDialog::getExistingDirectory(this, "Select Game Directory");
        if (!dir.isEmpty())
        {
            m_doc->SetGameDirectory(dir);
            m_view3D->update();
        }
    }

    void MainWindow::UpdateWindowTitle()
    {
        QString name = m_doc->GetFilePath().isEmpty() ? "Untitled" : QFileInfo(m_doc->GetFilePath()).fileName();
        setWindowTitle(QString("TectonicEdit - %1%2").arg(name, m_doc->IsDirty() ? "*" : ""));
    }

    void MainWindow::UpdateCursorStatus(const glm::vec3& pos)
    {
        m_statusCoords->setText(QString("%1, %2, %3").arg(pos.x, 0, 'f', 2).arg(pos.y, 0, 'f', 2).arg(pos.z, 0, 'f', 2));
    }
} // namespace Editor
