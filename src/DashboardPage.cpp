
#include "DashboardPage.h"

#include "AlertTableHelper.h"
#include "ChartWidgets.h"
#include "StatCard.h"
#include "Theme.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QScrollBar>
#include <QShowEvent>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

DashboardPage::DashboardPage(
    DetectionEngine* engine,
    QWidget* parent
)
    : QWidget(parent),
      engine_(engine)
{
    auto* root = new QVBoxLayout(this);

    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(18);

    // ================= STATISTIC CARDS =================

    auto* cards = new QGridLayout;

    cards->setSpacing(12);

    cardTotal_ = new StatCard("Total Records", Theme::Accent);
    cardProcessed_ = new StatCard("Processed Records", Theme::Teal);
    cardPending_ = new StatCard("Pending Records", Theme::Warning);
    cardNormal_ = new StatCard("Normal Records", Theme::Success);
    cardSuspicious_ = new StatCard("Suspicious Records", Theme::Danger);
    cardAlerts_ = new StatCard("Alerts Awaiting Review", Theme::Warning);
    cardCritical_ = new StatCard("Critical Alerts", Theme::Danger);
    cardHigh_ = new StatCard("High Alerts", QColor(249, 115, 22));
    int n = 0;
    for (StatCard* card : { cardTotal_, cardProcessed_, cardPending_, cardNormal_,
                            cardSuspicious_, cardAlerts_, cardCritical_, cardHigh_ }) {
        cards->addWidget(card, n / 4, n % 4);
        ++n;
    }

    root->addLayout(cards);

    // ================= CHARTS =================

    auto* charts = new QHBoxLayout;

    charts->setSpacing(14);

    activityChart_ = new LineChartWidget(
        "Network Activity"
    );

    activityChart_->setSeries(
        {"Normal", "Suspicious"},
        {Theme::Success, Theme::Danger}
    );

    activityChart_->setXLabel(
        "Processing time (each point = one window of records)"
    );

    donut_ = new DonutChartWidget(
        "Normal vs Suspicious"
    );

    donut_->setMinimumWidth(260);

    activityChart_->setMinimumHeight(230);
    charts->addWidget(activityChart_, 3);

    charts->addWidget(donut_, 1);

    root->addLayout(charts, 3);

    // ================= BOTTOM SECTION =================

    auto* bottom = new QHBoxLayout;

    bottom->setSpacing(14);

    // ================= RECENT ALERTS =================

    auto* alertCard = Theme::makeCard();

    auto* alertLayout = new QVBoxLayout(alertCard);

    alertLayout->setContentsMargins(
        16, 14, 16, 14
    );

    alertLayout->setSpacing(12);

    auto* alertHeading = new QHBoxLayout;

    alertHeading->addWidget(
        Theme::makeSectionTitle(
            "Recent Security Alerts"
        )
    );

    alertHeading->addStretch();

    auto* latestLabel = Theme::makeMutedLabel(
        "LATEST 8"
    );

    latestLabel->setStyleSheet(
        "color:#8FA3BF;"
        "font-size:8pt;"
        "font-weight:600;"
        "padding:4px 8px;"
        "background:#111C2E;"
        "border:1px solid #223450;"
        "border-radius:6px;"
    );

    alertHeading->addWidget(latestLabel);

    alertLayout->addLayout(alertHeading);

    recentTable_ = new QTableWidget(0, 6);

    AlertTableHelper::setupAlertTable(recentTable_);

    // Professional table appearance
    recentTable_->setObjectName("RecentAlertsTable");

    recentTable_->setMinimumHeight(290);

    recentTable_->setAlternatingRowColors(true);

    recentTable_->setShowGrid(false);

    recentTable_->setWordWrap(false);

    recentTable_->setTextElideMode(Qt::ElideRight);

    recentTable_->setFocusPolicy(Qt::NoFocus);

    recentTable_->setHorizontalScrollBarPolicy(
        Qt::ScrollBarAlwaysOff
    );

    recentTable_->setVerticalScrollBarPolicy(
        Qt::ScrollBarAsNeeded
    );

    // Smooth scrolling instead of jumping between positions.
    recentTable_->setVerticalScrollMode(
        QAbstractItemView::ScrollPerPixel
    );

    recentTable_->setHorizontalScrollMode(
        QAbstractItemView::ScrollPerPixel
    );

    recentTable_->verticalScrollBar()->setSingleStep(12);

    recentTable_->verticalScrollBar()->setPageStep(100);

    // Table headers
    QHeaderView* header =
        recentTable_->horizontalHeader();

    header->setHighlightSections(false);

    header->setMinimumSectionSize(65);

    header->setDefaultAlignment(Qt::AlignCenter);

    header->setSectionResizeMode(
        QHeaderView::Interactive
    );

    recentTable_->setColumnWidth(0, 75);
    recentTable_->setColumnWidth(1, 90);
    recentTable_->setColumnWidth(2, 105);
    recentTable_->setColumnWidth(3, 100);
    recentTable_->setColumnWidth(5, 100);

    header->setSectionResizeMode(
        4,
        QHeaderView::Stretch
    );

    recentTable_->verticalHeader()->setDefaultSectionSize(
        40
    );

    // Better readability
    recentTable_->setStyleSheet(
        "QTableWidget#RecentAlertsTable {"
        " background:#111C2E;"
        " alternate-background-color:#152238;"
        " color:#E5EDF7;"
        " border:1px solid #223450;"
        " border-radius:8px;"
        " selection-background-color:#164E63;"
        " selection-color:#FFFFFF;"
        "}"
        "QTableWidget#RecentAlertsTable::item {"
        " padding:7px;"
        " border-bottom:1px solid #223450;"
        "}"
        "QTableWidget#RecentAlertsTable::item:selected {"
        " background:#164E63;"
        "}"
        "QHeaderView::section {"
        " background:#172438;"
        " color:#8FA3BF;"
        " padding:9px 5px;"
        " border:none;"
        " border-bottom:1px solid #223450;"
        " font-weight:600;"
        " font-size:8pt;"
        "}"
        "QScrollBar:vertical {"
        " background:#111C2E;"
        " width:8px;"
        " margin:2px;"
        " border-radius:4px;"
        "}"
        "QScrollBar::handle:vertical {"
        " background:#36506E;"
        " min-height:25px;"
        " border-radius:4px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        " background:#22D3EE;"
        "}"
        "QScrollBar::add-line:vertical,"
        "QScrollBar::sub-line:vertical {"
        " height:0px;"
        "}"
    );

    alertLayout->addWidget(recentTable_);

    bottom->addWidget(alertCard, 3);

    // ================= PROCESSING STATUS =================

    auto* statusCard = Theme::makeCard();

    auto* statusLayout = new QVBoxLayout(statusCard);

    statusLayout->setContentsMargins(
        16, 14, 16, 14
    );

    statusLayout->setSpacing(10);

    statusLayout->addWidget(
        Theme::makeSectionTitle(
            "Processing & Model Status"
        )
    );

    stateLabel_ = new QLabel;

    stateLabel_->setTextFormat(Qt::RichText);

    progress_ = new QProgressBar;

    progress_->setRange(0, 100);

    progress_->setTextVisible(true);

    progress_->setFixedHeight(12);

    progress_->setStyleSheet(
        "QProgressBar {"
        " background:#111C2E;"
        " border:1px solid #223450;"
        " border-radius:6px;"
        " text-align:center;"
        "}"
        "QProgressBar::chunk {"
        " background:#22D3EE;"
        " border-radius:5px;"
        "}"
    );

    progressLabel_ = Theme::makeMutedLabel("");

    modelLabel_ = new QLabel;

    modelLabel_->setTextFormat(Qt::RichText);

    metricsLabel_ = new QLabel;

    metricsLabel_->setTextFormat(Qt::RichText);

    metricsLabel_->setWordWrap(true);

    statusLayout->addWidget(stateLabel_);

    statusLayout->addWidget(progress_);

    statusLayout->addWidget(progressLabel_);

    statusLayout->addSpacing(8);

    statusLayout->addWidget(modelLabel_);

    statusLayout->addWidget(metricsLabel_);

    statusLayout->addStretch();

    bottom->addWidget(statusCard, 2);

    root->addLayout(bottom, 3);

    // ================= TIMER & SIGNALS =================

    timer_ = new QTimer(this);

    connect(
        timer_,
        &QTimer::timeout,
        this,
        &DashboardPage::refresh
    );

    timer_->start(500);

    connect(
        engine_,
        &DetectionEngine::stateChanged,
        this,
        &DashboardPage::refresh
    );

    connect(
        engine_,
        &DetectionEngine::resultsReset,
        this,
        &DashboardPage::refresh
    );

    connect(
        engine_,
        &DetectionEngine::datasetChanged,
        this,
        &DashboardPage::refresh
    );

    refresh();
}

// ================= PAGE SHOW EVENT =================

void DashboardPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

    refresh();
}

// ================= REFRESH DASHBOARD =================

void DashboardPage::refresh()
{
    if (!isVisible() || !engine_)
        return;

    const QLocale loc;

    const qint64 processed = engine_->processed();

    const qint64 total =
        engine_->hasDataset()
            ? engine_->dataset()->size()
            : 0;

    const AlertManager& alertManager =
        engine_->alerts();

    // ================= STATISTICS =================

    cardProcessed_->setValue(
        loc.toString(processed)
    );

    cardProcessed_->setSubtitle(
        total
            ? QString("of %1 records").arg(loc.toString(total))
            : "No dataset loaded"
    );

    cardNormal_->setValue(
        loc.toString(engine_->normalCount())
    );

    cardNormal_->setSubtitle(
        "Classified as normal"
    );

    cardSuspicious_->setValue(
        loc.toString(engine_->suspiciousCount())
    );

    cardSuspicious_->setSubtitle(
        processed
            ? QString("%1% of processed").arg(
                engine_->suspiciousCount()
                    * 100.0 / processed,
                0,
                'f',
                1
            )
            : "-"
    );

    cardTotal_->setValue(loc.toString(total));
    cardTotal_->setSubtitle(engine_->hasDataset() ? engine_->dataset()->fileName() : QString("No dataset loaded"));
    cardPending_->setValue(loc.toString(total - processed));
    cardPending_->setSubtitle("Not yet processed");
    cardAlerts_->setValue(loc.toString(static_cast<qint64>(alertManager.pendingCount())));
    cardAlerts_->setSubtitle(QString("%1 alerts in total").arg(loc.toString(static_cast<qint64>(alertManager.totalCount()))));
    cardCritical_->setValue(loc.toString(static_cast<qint64>(alertManager.countAtLevel(AlertLevel::Critical))));
    cardHigh_->setValue(loc.toString(static_cast<qint64>(alertManager.countAtLevel(AlertLevel::High))));

    // ================= ACTIVITY CHART =================

    QVector<double> normal;
    QVector<double> suspicious;

    for (const ActivityPoint& point : engine_->activity())
    {
        normal << point.normal;

        suspicious << point.suspicious;
    }

    activityChart_->setData({
        normal,
        suspicious
    });

    // ================= DONUT CHART =================

    donut_->setValues(
        {"Normal", "Suspicious"},
        {
            double(engine_->normalCount()),
            double(engine_->suspiciousCount())
        },
        {
            Theme::Success,
            Theme::Danger
        }
    );

    donut_->setCenterText(
        loc.toString(processed),
        "records"
    );

    // ================= RECENT ALERTS =================

    AlertTableHelper::fillRecent(
        recentTable_,
        alertManager,
        8
    );

    // Add full text as tooltip for readable table cells.
    for (int row = 0; row < recentTable_->rowCount(); ++row)
    {
        for (
            int column = 0;
            column < recentTable_->columnCount();
            ++column
        )
        {
            QTableWidgetItem* item =
                recentTable_->item(row, column);

            if (item)
                item->setToolTip(item->text());
        }
    }

    // ================= SYSTEM STATUS =================

    stateLabel_->setText(
        QString("System state: <b>%1</b>")
            .arg(engine_->stateText())
    );

    const int percentage =
        total > 0
            ? static_cast<int>(
                processed * 100 / total
            )
            : 0;

    progress_->setValue(
        qBound(0, percentage, 100)
    );

    progressLabel_->setText(
        QString("%1 / %2 records | %3 records/s")
            .arg(loc.toString(processed))
            .arg(loc.toString(total))
            .arg(engine_->throughput(), 0, 'f', 0)
    );

    modelLabel_->setText(
        QString("Model: <b>Hoeffding Tree</b> - %1")
            .arg(engine_->modelStatus())
    );

    // ================= PERFORMANCE METRICS =================

    const ConfusionMatrix& metrics =
        engine_->metrics();

    if (metrics.hasData())
    {
        metricsLabel_->setText(
            QString(
                "<span style='color:#8FA3BF'>Held-out test accuracy</span> "
                "<b>%1%</b><br>"
                "<span style='color:#8FA3BF'>Precision</span> "
                "<b>%2%</b><br>"
                "<span style='color:#8FA3BF'>Recall</span> "
                "<b>%3%</b><br>"
                "<span style='color:#8FA3BF'>F1-Score</span> "
                "<b>%4%</b>"
            )
            .arg(
                metrics.accuracy() * 100,
                0, 'f', 2
            )
            .arg(
                metrics.precision() * 100,
                0, 'f', 2
            )
            .arg(
                metrics.recall() * 100,
                0, 'f', 2
            )
            .arg(
                metrics.f1() * 100,
                0, 'f', 2
            )
        );
    }
    else
    {
        metricsLabel_->setText(
            "<span style='color:#8FA3BF'>"
            "Held-out test performance: N/A"
            "<br>No evaluated labeled records yet"
            "</span>"
        );
    }
}
