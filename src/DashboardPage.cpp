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
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

DashboardPage::DashboardPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    // ---- statistic cards
    auto* cards = new QHBoxLayout;
    cards->setSpacing(14);
    cardProcessed_ = new StatCard("Records Processed", Theme::Accent);
    cardNormal_ = new StatCard("Normal Records", Theme::Success);
    cardSuspicious_ = new StatCard("Suspicious Records", Theme::Danger);
    cardAlerts_ = new StatCard("Security Alerts", Theme::Warning);
    cardHigh_ = new StatCard("High-Priority Alerts", QColor(249, 115, 22));
    for (StatCard* c : { cardProcessed_, cardNormal_, cardSuspicious_, cardAlerts_, cardHigh_ }) cards->addWidget(c);
    root->addLayout(cards);

    // ---- charts
    auto* charts = new QHBoxLayout;
    charts->setSpacing(14);
    activityChart_ = new LineChartWidget("Network Activity (records per window)");
    activityChart_->setSeries({ "Normal", "Suspicious" }, { Theme::Success, Theme::Danger });
    activityChart_->setXLabel("Processing time (each point = one window of records)");
    donut_ = new DonutChartWidget("Normal vs Suspicious");
    donut_->setMinimumWidth(300);
    charts->addWidget(activityChart_, 3);
    charts->addWidget(donut_, 1);
    root->addLayout(charts, 3);

    // ---- bottom row: recent alerts + status
    auto* bottom = new QHBoxLayout;
    bottom->setSpacing(14);

    auto* alertCard = Theme::makeCard();
    auto* al = new QVBoxLayout(alertCard);
    al->setContentsMargins(16, 14, 16, 14);
    al->addWidget(Theme::makeSectionTitle("Recent Security Alerts"));
    recentTable_ = new QTableWidget(0, 6);
    AlertTableHelper::setupAlertTable(recentTable_);
    al->addWidget(recentTable_);
    bottom->addWidget(alertCard, 3);

    auto* statusCard = Theme::makeCard();
    auto* sl = new QVBoxLayout(statusCard);
    sl->setContentsMargins(16, 14, 16, 14);
    sl->setSpacing(8);
    sl->addWidget(Theme::makeSectionTitle("Processing & Model Status"));
    stateLabel_ = new QLabel;
    progress_ = new QProgressBar;
    progressLabel_ = Theme::makeMutedLabel("");
    modelLabel_ = new QLabel;
    metricsLabel_ = new QLabel;
    metricsLabel_->setTextFormat(Qt::RichText);
    sl->addWidget(stateLabel_);
    sl->addWidget(progress_);
    sl->addWidget(progressLabel_);
    sl->addSpacing(6);
    sl->addWidget(modelLabel_);
    sl->addWidget(metricsLabel_);
    sl->addStretch();
    bottom->addWidget(statusCard, 2);
    root->addLayout(bottom, 3);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &DashboardPage::refresh);
    timer_->start(400);
    connect(engine_, &DetectionEngine::stateChanged, this, &DashboardPage::refresh);
    connect(engine_, &DetectionEngine::resultsReset, this, &DashboardPage::refresh);
    refresh();
}

void DashboardPage::showEvent(QShowEvent*) { refresh(); }

void DashboardPage::refresh()
{
    if (!isVisible()) return;
    const QLocale loc;
    const qint64 processed = engine_->processed();
    const qint64 total = engine_->hasDataset() ? engine_->dataset()->size() : 0;
    const AlertManager& am = engine_->alerts();

    cardProcessed_->setValue(loc.toString(processed));
    cardProcessed_->setSubtitle(total ? QString("of %1 in dataset").arg(loc.toString(total)) : "No dataset loaded");
    cardNormal_->setValue(loc.toString(engine_->normalCount()));
    cardNormal_->setSubtitle("Classified as normal");
    cardSuspicious_->setValue(loc.toString(engine_->suspiciousCount()));
    cardSuspicious_->setSubtitle(processed ? QString("%1% of processed").arg(engine_->suspiciousCount() * 100.0 / processed, 0, 'f', 1) : "-");
    cardAlerts_->setValue(loc.toString(static_cast<qint64>(am.totalCount())));
    cardAlerts_->setSubtitle(QString("%1 waiting in heap").arg(loc.toString(static_cast<qint64>(am.pendingCount()))));
    cardHigh_->setValue(loc.toString(engine_->highPriorityAlerts()));
    cardHigh_->setSubtitle("Critical + High");

    // charts
    QVector<double> normal, susp;
    for (const ActivityPoint& p : engine_->activity()) { normal << p.normal; susp << p.suspicious; }
    activityChart_->setData({ normal, susp });
    donut_->setValues({ "Normal", "Suspicious" }, { double(engine_->normalCount()), double(engine_->suspiciousCount()) },
                      { Theme::Success, Theme::Danger });
    donut_->setCenterText(loc.toString(processed), "records");

    // recent alerts (newest first)
    AlertTableHelper::fillRecent(recentTable_, am, 8);

    // status
    stateLabel_->setText(QString("System state: <b>%1</b>").arg(engine_->stateText()));
    progress_->setValue(total ? static_cast<int>(processed * 100 / total) : 0);
    progressLabel_->setText(QString("%1 / %2 records  |  %3 records/s")
                                .arg(loc.toString(processed), loc.toString(total))
                                .arg(engine_->throughput(), 0, 'f', 0));
    modelLabel_->setText(QString("Model: <b>Hoeffding Tree</b> - %1").arg(engine_->modelStatus()));
    const ConfusionMatrix& m = engine_->metrics();
    if (m.hasData())
        metricsLabel_->setText(QString("<span style='color:#8FA3BF'>Accuracy</span> <b>%1%</b> &nbsp; "
                                       "<span style='color:#8FA3BF'>Precision</span> <b>%2%</b><br>"
                                       "<span style='color:#8FA3BF'>Recall</span> <b>%3%</b> &nbsp; "
                                       "<span style='color:#8FA3BF'>F1</span> <b>%4%</b>")
                                   .arg(m.accuracy() * 100, 0, 'f', 1).arg(m.precision() * 100, 0, 'f', 1)
                                   .arg(m.recall() * 100, 0, 'f', 1).arg(m.f1() * 100, 0, 'f', 1));
    else
        metricsLabel_->setText("<span style='color:#8FA3BF'>Performance: N/A (no evaluated labeled records yet)</span>");
}
