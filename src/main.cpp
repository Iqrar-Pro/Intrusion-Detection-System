// main.cpp - program entry point: applies the dark theme and shows the main window.
#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QPalette>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Intrusion Detection with Streaming Hoeffding Trees");
    app.setStyle("Fusion");

    // Dark palette so that anything not covered by the stylesheet is still readable
    QPalette pal;
    pal.setColor(QPalette::Window, Theme::Background);
    pal.setColor(QPalette::WindowText, Theme::TextPrimary);
    pal.setColor(QPalette::Base, QColor(15, 25, 43));
    pal.setColor(QPalette::AlternateBase, Theme::Card);
    pal.setColor(QPalette::Text, Theme::TextPrimary);
    pal.setColor(QPalette::Button, QColor(30, 51, 80));
    pal.setColor(QPalette::ButtonText, Theme::TextPrimary);
    pal.setColor(QPalette::ToolTipBase, Theme::Card);
    pal.setColor(QPalette::ToolTipText, Theme::TextPrimary);
    pal.setColor(QPalette::Highlight, QColor(14, 116, 144));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::PlaceholderText, Theme::TextMuted);
    app.setPalette(pal);
    app.setStyleSheet(Theme::styleSheet());

    MainWindow window;
    window.show();
    return app.exec();
}
