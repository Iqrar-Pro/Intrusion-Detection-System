
#include "Logo.h"
#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QCoreApplication>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <QColor>

class SplashScreen final : public QWidget
{
public:
    explicit SplashScreen(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setWindowFlags(
            Qt::Window |
            Qt::FramelessWindowHint
        );

        background.load(
            ":/branding/cyberguard_splash.png"
        );

        if (background.isNull()) {
            background.load(
                QCoreApplication::applicationDirPath()
                + "/../assets/cyberguard_splash.png"
            );
        }

        setMinimumSize(800, 500);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);

        painter.setRenderHint(
            QPainter::SmoothPixmapTransform
        );

        if (background.isNull()) {
            painter.fillRect(
                rect(),
                QColor("#06152A")
            );

            painter.setPen(Qt::white);

            painter.drawText(
                rect(),
                Qt::AlignCenter,
                "CyberGuard - Loading..."
            );

            return;
        }

        QPixmap scaled = background.scaled(
            size(),
            Qt::KeepAspectRatioByExpanding,
            Qt::SmoothTransformation
        );

        const int x =
            (scaled.width() - width()) / 2;

        const int y =
            (scaled.height() - height()) / 2;

        painter.drawPixmap(-x, -y, scaled);
    }

private:
    QPixmap background;
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    app.setOrganizationName("CyberGuard");
    app.setApplicationName("CyberGuard");
    app.setStyle("Fusion");

    QPalette pal;

    pal.setColor(
        QPalette::Window,
        Theme::Background
    );

    pal.setColor(
        QPalette::WindowText,
        Theme::TextPrimary
    );

    pal.setColor(
        QPalette::Base,
        QColor("#0F192B")
    );

    pal.setColor(
        QPalette::AlternateBase,
        Theme::Card
    );

    pal.setColor(
        QPalette::Text,
        Theme::TextPrimary
    );

    pal.setColor(
        QPalette::Button,
        QColor("#1E3350")
    );

    pal.setColor(
        QPalette::ButtonText,
        Theme::TextPrimary
    );

    pal.setColor(
        QPalette::PlaceholderText,
        Theme::TextMuted
    );

    app.setPalette(pal);

    // SPLASH SCREEN
    SplashScreen splash;

    splash.showFullScreen();

    app.processEvents();

    // MAIN APPLICATION WINDOW
    MainWindow window;

    // CLOSE SPLASH AND OPEN DASHBOARD
    QTimer::singleShot(2500, [&]() {
        splash.close();

        window.show();
        window.raise();
        window.activateWindow();
    });

    return app.exec();
}
