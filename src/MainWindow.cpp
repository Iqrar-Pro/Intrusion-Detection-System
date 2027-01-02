
#include "MainWindow.h"
#include "AboutPage.h"
#include "AlertsPage.h"
#include "AnalyticsPage.h"
#include "AppSettings.h"
#include "DashboardPage.h"
#include "DatasetPage.h"
#include "IconFactory.h"
#include "Logo.h"
#include "Notifier.h"
#include "Pages.h"
#include "ProcessingPage.h"
#include "Report.h"
#include "ResultsPage.h"
#include "Theme.h"

#include <QApplication>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QFrame>
#include <QCloseEvent>

using IconFactory::Icon;

enum Page {
    Dashboard,
    DatasetP,
    Processing,
    Results,
    Alerts,
    Analytics,
    Reports,
    Records,
    About
};

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      stack_(nullptr),
      navGroup_(nullptr),
      top_(nullptr),
      pageTitle_(nullptr),
      systemPill_(nullptr),
      modelPill_(nullptr),
      datasetPill_(nullptr),
      riskPill_(nullptr)
{
    setWindowTitle("CYBERGUARD - Intrusion Detection System");
    setWindowIcon(QIcon(Logo::pixmap(128)));

    engine_.setSettings(AppSettings::engine());

    applyAppearance();

    resize(1360, 820);
    setMinimumSize(1100, 640);

    auto* central = new QWidget;
    auto* lay = new QHBoxLayout(central);

    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    setCentralWidget(central);

    // SIDEBAR
    auto* side = new QFrame;
    side->setObjectName("Sidebar");
    side->setFixedWidth(220);

    auto* sl = new QVBoxLayout(side);
    sl->setContentsMargins(0, 16, 0, 12);
    sl->setSpacing(0);

    auto* brand = new QHBoxLayout;
    brand->setContentsMargins(18, 0, 10, 14);

    auto* logo = new QLabel;
    logo->setPixmap(Logo::pixmap(38));

    auto* name = new QLabel("CYBERGUARD");
    name->setObjectName("BrandTitle");

    brand->addWidget(logo);
    brand->addWidget(name);
    brand->addStretch();

    sl->addLayout(brand);

    const QList<QPair<QString, Icon>> items = {
        {"Dashboard", Icon::Dashboard},
        {"Dataset Manager", Icon::Database},
        {"CSV Processing", Icon::Pulse},
        {"Detection Results", Icon::Table},
        {"Security Alerts", Icon::Alert},
        {"Model Analytics", Icon::Chart},
        {"Reports", Icon::Download},
        {"Records", Icon::Folder},
        {"About", Icon::Info}
    };

    navGroup_ = new QButtonGroup(this);

    for (int i = 0; i < items.size(); ++i) {

        auto* b = new QPushButton("  " + items[i].first);

        b->setObjectName("NavButton");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);

        b->setIcon(
            IconFactory::makeToggle(
                items[i].second,
                QColor("#A9BAD3"),
                Theme::Accent,
                20
            )
        );

        navGroup_->addButton(b, i);
        sl->addWidget(b);

        titles_ << items[i].first;
    }

    sl->addStretch();

    lay->addWidget(side);

    // MAIN RIGHT AREA
    auto* right = new QVBoxLayout;
    right->setSpacing(0);

    top_ = new QFrame;
    top_->setObjectName("TopBar");
    top_->setFixedHeight(60);

    auto* tl = new QHBoxLayout(top_);
    tl->setContentsMargins(24, 0, 24, 0);
    tl->setSpacing(10);

    pageTitle_ = new QLabel;
    pageTitle_->setObjectName("PageTitle");

    tl->addWidget(pageTitle_);
    tl->addStretch();

    for (QLabel** p : {
        &systemPill_,
        &modelPill_,
        &datasetPill_,
        &riskPill_
    }) {
        *p = new QLabel;
        (*p)->setMaximumHeight(30);
        tl->addWidget(*p);
    }

    right->addWidget(top_);

    // PAGES
    stack_ = new QStackedWidget;

    auto add = [this](QWidget* page) {

        auto* area = new QScrollArea;

        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);

        area->setHorizontalScrollBarPolicy(
            Qt::ScrollBarAsNeeded
        );

        area->setVerticalScrollBarPolicy(
            Qt::ScrollBarAsNeeded
        );

        area->setStyleSheet(
            "QScrollBar:vertical {"
            "background: transparent;"
            "width: 9px;"
            "margin: 2px 2px 2px 2px;"
            "}"

            "QScrollBar::handle:vertical {"
            "background: #9CA3AF;"
            "border-radius: 4px;"
            "min-height: 30px;"
            "}"

            "QScrollBar::handle:vertical:hover {"
            "background: #6B7280;"
            "}"

            "QScrollBar::add-line:vertical,"
            "QScrollBar::sub-line:vertical {"
            "height: 0px;"
            "width: 0px;"
            "}"

            "QScrollBar::add-page:vertical,"
            "QScrollBar::sub-page:vertical {"
            "background: transparent;"
            "}"
        );

        area->setWidget(page);

        stack_->addWidget(area);
    };

    add(new DashboardPage(&engine_));
    add(new DatasetPage(&engine_));
    add(new ProcessingPage(&engine_));
    add(new ResultsPage(&engine_));
    add(new AlertsPage(&engine_));
    add(new AnalyticsPage(&engine_));
    add(new ReportsPage(&engine_));
    add(new RecordsPage);
    add(new AboutPage);

    right->addWidget(stack_, 1);

    lay->addLayout(right, 1);

    // NAVIGATION
    connect(
        navGroup_,
        &QButtonGroup::idClicked,
        this,
        [this](int i) {
            navigate(i);
        }
    );

    // ENGINE STATE CHANGES
    connect(
        &engine_,
        &DetectionEngine::stateChanged,
        this,
        [this](EngineState s) {

            if (s == EngineState::Finished ||
                s == EngineState::Stopped) {
                saveScan();
            }

            updateStatus();
        }
    );

    connect(
        &engine_,
        &DetectionEngine::datasetChanged,
        this,
        [this] {
            updateStatus();
        }
    );

    new Notifier(
        central,
        &engine_,
        [this] {
            navigate(Alerts);
        }
    );

    auto* timer = new QTimer(this);

    connect(
        timer,
        &QTimer::timeout,
        this,
        [this] {
            updateStatus();
        }
    );

    timer->start(500);

    navigate(Dashboard);
}

int MainWindow::pageCount() const
{
    return stack_->count();
}

void MainWindow::saveScan()
{
    if (engine_.processed() > 0 &&
        !Report::addToHistory(Report::snapshot(engine_))) {

        statusBar()->showMessage(
            "The scan could not be saved to history.",
            10000
        );
    }
}

void MainWindow::applyAppearance()
{
    const Prefs p = AppSettings::prefs();

    Theme::Accent = QColor(p.accent);

    qApp->setStyleSheet(
        Theme::styleSheet(p.compact)
    );
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    if (engine_.state() == EngineState::Running ||
        engine_.state() == EngineState::Paused) {

        engine_.stop();
    }

    AppSettings::save(engine_.settings());

    QMainWindow::closeEvent(e);
}

void MainWindow::navigate(int index)
{
    if (index < 0 || index >= stack_->count()) {
        return;
    }

    stack_->setCurrentIndex(index);

    if (navGroup_->button(index)) {
        navGroup_->button(index)->setChecked(true);
    }

    pageTitle_->setText(
        titles_.value(index)
    );

    updateStatus();
}

static void pill(
    QLabel* l,
    bool visible,
    const QString& text,
    const QColor& c
)
{
    l->setVisible(visible);

    l->setText(
        l->fontMetrics().elidedText(
            text,
            Qt::ElideMiddle,
            230
        )
    );

    l->setToolTip(text);

    l->setStyleSheet(
        QString(
            "color:%1;"
            "border:1px solid %1;"
            "border-radius:9px;"
            "padding:3px 9px;"
            "font-size:8pt;"
            "font-weight:600;"
        ).arg(c.name())
    );
}

void MainWindow::updateStatus()
{
    const int page = stack_->currentIndex();

    const int level =
        engine_.alerts().highestPendingLevel();

    const QColor risk =
        level >= 1
        ? Theme::levelColor(AlertLevel(level))
        : Theme::Accent;

    const QString riskText =
        level < 0
        ? QString("No alerts awaiting review")
        : "Highest open risk: " +
          AlertManager::levelName(AlertLevel(level));

    pill(
        systemPill_,
        page == Dashboard || page == Processing,
        "System: " + engine_.stateText(),
        Theme::Accent
    );

    pill(
        modelPill_,
        page == Dashboard ||
        page == Processing ||
        page == Analytics,
        "Model: " + engine_.modelStatus(),
        Theme::Teal
    );

    pill(
        datasetPill_,
        page == Dashboard ||
        page == DatasetP ||
        page == Results ||
        page == Reports,
        "Dataset: " +
        (engine_.hasDataset()
            ? engine_.dataset()->fileName()
            : QString("None")),
        Theme::Accent
    );

    pill(
        riskPill_,
        page == Alerts ||
        (page == Dashboard && level >= 2),
        riskText,
        risk
    );

    top_->setStyleSheet(
        page == Alerts && level >= 1
        ? QString(
            "QFrame#TopBar{border-bottom:3px solid %1;}"
          ).arg(risk.name())
        : QString()
    );
}
