/* SPDX-License-Identifier: 0BSD */
#include "main_window.h"
#include <QApplication>
#include <QLocale>
#include <QPalette>
#include <QStyleFactory>
#include <QSurfaceFormat>

int main(int argc, char** argv)
{
    QSurfaceFormat fmt;
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setVersion(4, 6);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    fmt.setSamples(4);
    QSurfaceFormat::setDefaultFormat(fmt);

    QLocale::setDefault(QLocale::C);
    QApplication app(argc, argv);
    app.setApplicationName("TectonicEdit");
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette dark;
    dark.setColor(QPalette::Window, QColor(36, 36, 40));
    dark.setColor(QPalette::WindowText, QColor(225, 225, 230));
    dark.setColor(QPalette::Base, QColor(26, 26, 29));
    dark.setColor(QPalette::AlternateBase, QColor(42, 42, 47));
    dark.setColor(QPalette::Text, QColor(225, 225, 230));
    dark.setColor(QPalette::Button, QColor(48, 48, 54));
    dark.setColor(QPalette::ButtonText, QColor(225, 225, 230));
    dark.setColor(QPalette::Highlight, QColor(230, 120, 40));
    dark.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    app.setPalette(dark);

    Editor::MainWindow win;
    win.show();

    if (argc >= 2)
        win.OpenMap(QString::fromLocal8Bit(argv[1]));

    return app.exec();
}
