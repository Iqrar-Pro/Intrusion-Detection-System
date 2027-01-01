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
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStatusBar>
#include <QScrollBar>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

using IconFactory::Icon;
enum Page { Dashboard, DatasetP, Processing, Results, Alerts, Analytics, Reports, Records, About };

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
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
        {"Dashboard", Icon::Dashboard}, {"Dataset Manager", Icon::Database}, {"CSV Processing", Icon::Pulse},
        {"Detection Results", Icon::Table}, {"Security Alerts", Icon::Alert}, {"Model Analytics", Icon::Chart},
        {"Reports", Icon::Download}, {"Records", Icon::Folder}, {"About", Icon::Info} };
    navGroup_ = new QButtonGroup(this);
    for (int i = 0; i < items.size(); ++i) {
        auto* b = new QPushButton("  " + items[i].first);
        b->setObjectName("NavButton");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setIcon(IconFactory::makeToggle(items[i].second, QColor("#A9BAD3"), Theme::Accent, 20));
        navGroup_->addButton(b, i);
        sl->addWidget(b);
        titles_ << items[i].first;
    }
    sl->addStretch();
    lay->addWidget(side);

    auto* right = new QVBoxLayout;
    right->setSpacing(0);
    top_ = new QFrame;
    top_->setObjectName("TopBar");
    top_->setFixedHeight(60);
    auto* tl = new QHBoxLayout(top_);
    tl->setContentsMargins(24, 0, 24, 0);
    pageTitle_ = new QLabel;
    pageTitle_->setObjectName("PageTitle");
    tl->addWidget(pageTitle_);
    tl->addStretch();
    for (QLabel** p : { &systemPill_, &modelPill_, &datasetPill_, &riskPill_ }) {
        *p = new QLabel;
        (*p)->setMaximumHeight(30);
        tl->addWidget(*p);
    }
    right->addWidget(top_);

    stack_ = new QStackedWidget;
    auto add = [this](QWidget* page) {
        auto* wrapper = new QWidget;
        auto* grid = new QGridLayout(wrapper);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(0);

        auto* area = new QScrollArea(wrapper);
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        area->setWidget(page);
        grid->addWidget(area, 0, 0);

        auto* controls = new QWidget(wrapper);
        controls->setAttribute(Qt::WA_StyledBackground, true);
        controls->setStyleSheet("background:transparent;");
        auto* buttons = new QVBoxLayout(controls);
        buttons->setContentsMargins(0, 0, 18, 18);
        buttons->setSpacing(8);

        auto* toTop = new QToolButton(controls);
        toTop->setText(QString::fromUtf8("↑"));
        toTop->setToolTip("Scroll to top");
        toTop->setFixedSize(42, 42);
        toTop->setCursor(Qt::PointingHandCursor);
        toTop->setStyleSheet("QToolButton{background:#0E7490;color:white;border:1px solid #38D9F5;border-radius:21px;font-size:19pt;font-weight:700;}QToolButton:hover{background:#0891B2;}QToolButton:disabled{background:#26384D;color:#8295AB;border-color:#3B5068;}");

        auto* toBottom = new QToolButton(controls);
        toBottom->setText(QString::fromUtf8("↓"));
        toBottom->setToolTip("Scroll to bottom");
        toBottom->setFixedSize(42, 42);
        toBottom->setCursor(Qt::PointingHandCursor);
        toBottom->setStyleSheet("QToolButton{background:#0E7490;color:white;border:1px solid #38D9F5;border-radius:21px;font-size:19pt;font-weight:700;}QToolButton:hover{background:#0891B2;}QToolButton:disabled{background:#26384D;color:#8295AB;border-color:#3B5068;}");

        buttons->addWidget(toTop);
        buttons->addWidget(toBottom);
        grid->addWidget(controls, 0, 0, Qt::AlignRight | Qt::AlignBottom);

        QScrollBar* vertical = area->verticalScrollBar();
        connect(toTop, &QToolButton::clicked, vertical, [vertical] { vertical->setValue(vertical->minimum()); });
        connect(toBottom, &QToolButton::clicked, vertical, [vertical] { vertical->setValue(vertical->maximum()); });
        connect(vertical, &QScrollBar::rangeChanged, controls, [controls, toTop, toBottom](int, int maximum) {
            controls->setVisible(maximum > 0);
            toTop->setEnabled(maximum > 0);
            toBottom->setEnabled(maximum > 0);
        });
        controls->setVisible(vertical->maximum() > 0);
        stack_->addWidget(wrapper);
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

    connect(navGroup_, &QButtonGroup::idClicked, this, [this](int i) { navigate(i); });
    connect(&engine_, &DetectionEngine::stateChanged, this, [this](EngineState s) {
        if (s == EngineState::Finished || s == EngineState::Stopped) saveScan();
        updateStatus();
    });
    connect(&engine_, &DetectionEngine::datasetChanged, this, [this] { updateStatus(); });
    new Notifier(central, &engine_, [this] { navigate(Alerts); });
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] { updateStatus(); });
    timer->start(500);
    navigate(Dashboard);
}

int MainWindow::pageCount() const { return stack_->count(); }

void MainWindow::saveScan()
{
    if (engine_.processed() > 0 && !Report::addToHistory(Report::snapshot(engine_)))
        statusBar()->showMessage("The scan could not be saved to history.", 10000);
}

void MainWindow::applyAppearance()
{
    const Prefs p = AppSettings::prefs();
    Theme::Accent = QColor(p.accent);
    qApp->setStyleSheet(Theme::styleSheet(p.compact));
}

void MainWindow::closeEvent(QCloseEvent* e)
{
    if (engine_.state() == EngineState::Running || engine_.state() == EngineState::Paused)
        engine_.stop();                      // saves the partial scan
    AppSettings::save(engine_.settings());
    QMainWindow::closeEvent(e);
}

void MainWindow::navigate(int index)
{
    stack_->setCurrentIndex(index);
    navGroup_->button(index)->setChecked(true);
    pageTitle_->setText(titles_.value(index));
    updateStatus();
}

static void pill(QLabel* l, bool visible, const QString& text, const QColor& c)
{
    l->setVisible(visible);
    l->setText(l->fontMetrics().elidedText(text, Qt::ElideMiddle, 230));
    l->setToolTip(text);
    l->setStyleSheet(QString("color:%1;border:1px solid %1;border-radius:9px;padding:3px 9px;font-size:8pt;font-weight:600;").arg(c.name()));
}

void MainWindow::updateStatus()
{
    const int page = stack_->currentIndex();
    // Highest unreviewed level: the top of the heap.
    const int level = engine_.alerts().highestPendingLevel();
    const QColor risk = level >= 1 ? Theme::levelColor(AlertLevel(level)) : Theme::Accent;
    const QString riskText = level < 0 ? QString("No alerts awaiting review")
        : "Highest open risk: " + AlertManager::levelName(AlertLevel(level));

    pill(systemPill_, page == Dashboard || page == Processing, "System: " + engine_.stateText(), Theme::Accent);
    pill(modelPill_, page == Dashboard || page == Processing || page == Analytics, "Model: " + engine_.modelStatus(), Theme::Teal);
    pill(datasetPill_, page == Dashboard || page == DatasetP || page == Results || page == Reports,
         "Dataset: " + (engine_.hasDataset() ? engine_.dataset()->fileName() : QString("None")), Theme::Accent);
    pill(riskPill_, page == Alerts || (page == Dashboard && level >= 2), riskText, risk);
    // The warning accent is used on the Security Alerts page only.
    top_->setStyleSheet(page == Alerts && level >= 1
        ? QString("QFrame#TopBar{border-bottom:3px solid %1;}").arg(risk.name()) : QString());
}
