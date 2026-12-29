
#include "MainWindow.h"

#include "AboutPage.h"
#include "AlertsPage.h"
#include "AnalyticsPage.h"
#include "DashboardPage.h"
#include "DatasetPage.h"
#include "IconFactory.h"
#include "ProcessingPage.h"
#include "ResultsPage.h"
#include "SettingsPage.h"
#include "Theme.h"

#include <QButtonGroup>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

using IconFactory::Icon;

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(
        "Intrusion Detection with Streaming Hoeffding Trees"
    );

    setWindowIcon(
        IconFactory::make(Icon::Shield, Theme::Accent, 64)
    );

    resize(1500, 900);
    setMinimumSize(1180, 720);

    // Main central widget
    auto* central = new QWidget;

    auto* mainLay = new QHBoxLayout(central);

    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(0);

    setCentralWidget(central);

    // ================= SIDEBAR =================

    auto* sidebar = new QFrame;

    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(240);

    auto* sl = new QVBoxLayout(sidebar);

    sl->setContentsMargins(0, 18, 0, 14);
    sl->setSpacing(0);

    // Brand
    auto* brand = new QHBoxLayout;

    brand->setContentsMargins(20, 0, 16, 0);

    auto* logo = new QLabel;

    logo->setPixmap(
        IconFactory::make(
            Icon::Shield,
            Theme::Accent,
            34
        ).pixmap(34, 34)
    );

    auto* brandText = new QVBoxLayout;

    brandText->setSpacing(0);

    auto* bt = new QLabel("IDS Hoeffding");

    bt->setObjectName("BrandTitle");

    auto* bs = new QLabel(
        "Streaming Intrusion Detection"
    );

    bs->setObjectName("Muted");

    bs->setStyleSheet("font-size:8pt;");

    brandText->addWidget(bt);
    brandText->addWidget(bs);

    brand->addWidget(logo);
    brand->addSpacing(8);
    brand->addLayout(brandText);
    brand->addStretch();

    sl->addLayout(brand);
    sl->addSpacing(22);

    // Navigation
    struct NavItem
    {
        QString text;
        Icon icon;
    };

    const QList<NavItem> items = {
        {"Dashboard", Icon::Dashboard},
        {"Dataset Manager", Icon::Database},
        {"Live Processing", Icon::Pulse},
        {"Detection Results", Icon::Table},
        {"Security Alerts", Icon::Alert},
        {"Model Analytics", Icon::Chart},
        {"Settings", Icon::Gear},
        {"About Project", Icon::Info}
    };

    navGroup_ = new QButtonGroup(this);

    navGroup_->setExclusive(true);

    for (int i = 0; i < items.size(); ++i)
    {
        auto* b = new QPushButton(
            "  " + items[i].text
        );

        b->setObjectName("NavButton");

        b->setCheckable(true);

        b->setCursor(Qt::PointingHandCursor);

        b->setIcon(
            IconFactory::makeToggle(
                items[i].icon,
                QColor("#A9BAD3"),
                Theme::Accent,
                22
            )
        );

        b->setIconSize(QSize(22, 22));

        navGroup_->addButton(b, i);

        sl->addWidget(b);

        titles_ << items[i].text;
    }

    sl->addStretch();

    auto* ver = new QLabel(
        "v1.0  -  University of Mianwali"
    );

    ver->setObjectName("Muted");

    ver->setStyleSheet("font-size:8pt;");

    ver->setAlignment(Qt::AlignCenter);

    sl->addWidget(ver);

    mainLay->addWidget(sidebar);

    // ================= RIGHT SIDE =================

    auto* right = new QVBoxLayout;

    right->setContentsMargins(0, 0, 0, 0);
    right->setSpacing(0);

    // ================= TOP BAR =================

    auto* top = new QFrame;

    top->setObjectName("TopBar");

    top->setFixedHeight(72);

    auto* tl = new QHBoxLayout(top);

    tl->setContentsMargins(24, 0, 24, 0);

    tl->setSpacing(8);

    // Page title
    auto* titleCol = new QVBoxLayout;

    titleCol->setSpacing(0);

    pageTitle_ = new QLabel("Dashboard");

    pageTitle_->setObjectName("PageTitle");

    auto* proj = new QLabel(
        "Intrusion Detection with Streaming Hoeffding Trees"
    );

    proj->setObjectName("Muted");

    titleCol->addStretch();

    titleCol->addWidget(pageTitle_);

    titleCol->addWidget(proj);

    titleCol->addStretch();

    tl->addLayout(titleCol);

    tl->addStretch();

    // Search bar REMOVED.
    // Compact status indicators.
    systemPill_ = new QLabel;

    modelPill_ = new QLabel;

    datasetPill_ = new QLabel;

    for (QLabel* p : {
        systemPill_,
        modelPill_,
        datasetPill_
    })
    {
        p->setAlignment(Qt::AlignCenter);

        p->setSizePolicy(
            QSizePolicy::Preferred,
            QSizePolicy::Fixed
        );

        p->setMaximumHeight(30);

        p->setMaximumWidth(185);

        p->setMinimumWidth(0);
    }

    tl->addWidget(systemPill_);
    tl->addWidget(modelPill_);
    tl->addWidget(datasetPill_);

    right->addWidget(top);

    // ================= PAGE STACK =================

    stack_ = new QStackedWidget;

    resultsPage_ = new ResultsPage(&engine_);

    stack_->addWidget(
        wrapInScroll(new DashboardPage(&engine_))
    );

    stack_->addWidget(
        wrapInScroll(new DatasetPage(&engine_))
    );

    stack_->addWidget(
        wrapInScroll(new ProcessingPage(&engine_))
    );

    stack_->addWidget(
        wrapInScroll(resultsPage_)
    );

    stack_->addWidget(
        wrapInScroll(new AlertsPage(&engine_))
    );

    stack_->addWidget(
        wrapInScroll(new AnalyticsPage(&engine_))
    );

    stack_->addWidget(
        wrapInScroll(new SettingsPage(&engine_))
    );

    stack_->addWidget(
        wrapInScroll(new AboutPage)
    );

    right->addWidget(stack_, 1);

    mainLay->addLayout(right, 1);

    // ================= CONNECTIONS =================

    connect(
        navGroup_,
        &QButtonGroup::idClicked,
        this,
        &MainWindow::navigate
    );

    connect(
        &engine_,
        &DetectionEngine::stateChanged,
        this,
        &MainWindow::updateStatus
    );

    connect(
        &engine_,
        &DetectionEngine::datasetChanged,
        this,
        &MainWindow::updateStatus
    );

    statusTimer_ = new QTimer(this);

    connect(
        statusTimer_,
        &QTimer::timeout,
        this,
        &MainWindow::updateStatus
    );

    statusTimer_->start(500);

    navGroup_->button(0)->setChecked(true);

    navigate(0);

    updateStatus();
}

// ================= SCROLL WRAPPER =================

QWidget* MainWindow::wrapInScroll(QWidget* page)
{
    auto* area = new QScrollArea;

    area->setWidgetResizable(true);

    area->setFrameShape(QFrame::NoFrame);

    area->setWidget(page);

    return area;
}

// ================= NAVIGATION =================

void MainWindow::navigate(int index)
{
    stack_->setCurrentIndex(index);

    pageTitle_->setText(
        titles_.value(index)
    );
}

// ================= STATUS PILL =================

void MainWindow::setPill(
    QLabel* label,
    const QString& text,
    const QColor& color)
{
    label->setToolTip(text);

    const QString style = QString(
        "background:rgba(%1,%2,%3,28);"
        "color:%4;"
        "border:1px solid rgba(%1,%2,%3,85);"
        "border-radius:9px;"
        "padding:4px 8px;"
        "font-weight:600;"
        "font-size:8pt;"
    )
    .arg(color.red())
    .arg(color.green())
    .arg(color.blue())
    .arg(color.name());

    label->setStyleSheet(style);

    // Prevent long dataset names from expanding the top bar.
    const QFontMetrics fm(label->font());

    const int availableWidth =
        label->maximumWidth() - 18;

    label->setText(
        fm.elidedText(
            text,
            Qt::ElideRight,
            availableWidth
        )
    );
}

// ================= UPDATE STATUS =================

void MainWindow::updateStatus()
{
    QColor systemColor = Theme::TextMuted;

    switch (engine_.state())
    {
        case EngineState::Running:
            systemColor = Theme::Success;
            break;

        case EngineState::Paused:
            systemColor = Theme::Warning;
            break;

        case EngineState::Finished:
            systemColor = Theme::Accent;
            break;

        case EngineState::Stopped:
            systemColor = Theme::Danger;
            break;

        default:
            break;
    }

    // System status
    setPill(
        systemPill_,
        "System: " + engine_.stateText(),
        systemColor
    );

    // Model status
    setPill(
        modelPill_,
        "Model: " + engine_.modelStatus(),
        engine_.tree().instancesSeen()
            ? Theme::Teal
            : Theme::TextMuted
    );

    // Dataset status
    if (engine_.hasDataset())
    {
        const QString datasetText = QString(
            "Dataset: %1 (%2)"
        )
        .arg(engine_.dataset()->fileName())
        .arg(
            QLocale().toString(
                engine_.dataset()->size()
            )
        );

        setPill(
            datasetPill_,
            datasetText,
            Theme::Accent
        );
    }
    else
    {
        setPill(
            datasetPill_,
            "Dataset: None",
            Theme::TextMuted
        );
    }
}
