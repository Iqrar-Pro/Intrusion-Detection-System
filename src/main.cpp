// Entry point: full-screen animated startup screen followed by the CyberGuard UI.
#include "Logo.h"
#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QFont>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QProgressBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

class SplashScreen final : public QWidget
{
public:
    explicit SplashScreen(QWidget* parent = nullptr) : QWidget(parent)
    {
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground, false);
        setMinimumSize(800, 520);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(36, 34, 36, 28);
        root->addStretch(1);

        auto* content = new QWidget(this);
        content->setObjectName("SplashPanel");
        content->setMaximumWidth(700);
        content->setStyleSheet("QWidget#SplashPanel{background:rgba(12,31,52,220);border:1px solid #244B6B;border-radius:22px;}");
        auto* layout = new QVBoxLayout(content);
        layout->setContentsMargins(42, 34, 42, 34);
        layout->setSpacing(15);

        auto* logo = new QLabel(content);
        logo->setAlignment(Qt::AlignCenter);
        logo->setPixmap(Logo::pixmap(142));
        layout->addWidget(logo);

        auto* title = new QLabel("CYBERGUARD", content);
        title->setAlignment(Qt::AlignCenter);
        title->setStyleSheet("font-size:32pt;font-weight:800;letter-spacing:7px;color:#F4FBFF;");
        layout->addWidget(title);

        auto* subtitle = new QLabel("INTELLIGENT INTRUSION DETECTION SYSTEM", content);
        subtitle->setAlignment(Qt::AlignCenter);
        subtitle->setStyleSheet("font-size:10pt;font-weight:700;letter-spacing:2px;color:#42DDF5;");
        layout->addWidget(subtitle);

        auto* description = new QLabel("Preparing your security workspace", content);
        description->setAlignment(Qt::AlignCenter);
        description->setStyleSheet("font-size:11pt;color:#AFC2D9;margin-top:12px;");
        layout->addWidget(description);

        progress_ = new QProgressBar(content);
        progress_->setRange(0, 100);
        progress_->setValue(0);
        progress_->setFormat("%p%   LOADING");
        progress_->setFixedHeight(22);
        progress_->setStyleSheet(
            "QProgressBar{background:#0B1B30;border:1px solid #285477;border-radius:11px;"
            "color:#EAFBFF;text-align:center;font-size:9pt;font-weight:700;}"
            "QProgressBar::chunk{border-radius:10px;background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
            "stop:0 #0EA5A4,stop:.55 #22D3EE,stop:1 #60A5FA);}");
        layout->addWidget(progress_);

        auto* hint = new QLabel("OFFLINE-FIRST  •  CSV DATASET ANALYSIS  •  SECURITY INSIGHTS", content);
        hint->setAlignment(Qt::AlignCenter);
        hint->setStyleSheet("font-size:8pt;font-weight:600;letter-spacing:1px;color:#7794B3;margin-top:4px;");
        layout->addWidget(hint);

        root->addWidget(content, 0, Qt::AlignHCenter);
        root->addStretch(1);

        auto* developer = new QLabel("Developed by Iqrar Ilyas", this);
        developer->setAlignment(Qt::AlignCenter);
        developer->setStyleSheet("font-size:10pt;font-weight:700;letter-spacing:1px;color:#91DFF0;padding:8px;");
        root->addWidget(developer);

        auto* timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this, timer] {
            const int next = qMin(100, progress_->value() + 2);
            progress_->setValue(next);
            if (next >= 100) timer->stop();
        });
        timer->start(40);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient background(0, 0, width(), height());
        background.setColorAt(0.0, QColor("#071321"));
        background.setColorAt(0.48, QColor("#0B1E35"));
        background.setColorAt(1.0, QColor("#07101E"));
        painter.fillRect(rect(), background);

        painter.setPen(QPen(QColor(34, 211, 238, 24), 1));
        const int step = 54;
        for (int x = 0; x < width(); x += step) painter.drawLine(x, 0, x, height());
        for (int y = 0; y < height(); y += step) painter.drawLine(0, y, width(), y);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(14, 165, 198, 22));
        painter.drawEllipse(QPoint(width() / 2, height() / 2), qMin(width(), height()) / 2, qMin(width(), height()) / 2);
        painter.setBrush(QColor(34, 211, 238, 8));
        painter.drawEllipse(QPoint(width() / 2, height() / 2), qMin(width(), height()) / 3, qMin(width(), height()) / 3);
    }

private:
    QProgressBar* progress_ = nullptr;
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("CyberGuard");
    app.setApplicationName("CyberGuard");
    app.setStyle("Fusion");

    QPalette pal;
    pal.setColor(QPalette::Window, Theme::Background);
    pal.setColor(QPalette::WindowText, Theme::TextPrimary);
    pal.setColor(QPalette::Base, QColor(15, 25, 43));
    pal.setColor(QPalette::AlternateBase, Theme::Card);
    pal.setColor(QPalette::Text, Theme::TextPrimary);
    pal.setColor(QPalette::Button, QColor(30, 51, 80));
    pal.setColor(QPalette::ButtonText, Theme::TextPrimary);
    pal.setColor(QPalette::PlaceholderText, Theme::TextMuted);
    app.setPalette(pal);

    SplashScreen splash;
    splash.showFullScreen();
    app.processEvents();

    MainWindow window;
    QTimer::singleShot(2100, &window, [&] {
        window.show();
        splash.close();
    });

    return app.exec();
}
