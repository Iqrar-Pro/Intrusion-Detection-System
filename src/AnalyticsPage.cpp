#include "AnalyticsPage.h"
#include "ChartWidgets.h"
#include "StatCard.h"
#include "Theme.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {
QLabel* matrixCell(const QString& caption, const QString& color)
{
    auto* l = new QLabel(caption + "\n0");
    l->setAlignment(Qt::AlignCenter);
    l->setMinimumHeight(70);
    l->setStyleSheet(QString("background:%1;border-radius:10px;font-size:11pt;font-weight:700;color:#FFFFFF;").arg(color));
    return l;
}
}

AnalyticsPage::AnalyticsPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    noteLabel_ = Theme::makeMutedLabel("");
    root->addWidget(noteLabel_);

    auto* cards = new QHBoxLayout;
    cards->setSpacing(14);
    cardAcc_ = new StatCard("Accuracy", Theme::Accent);
    cardPrec_ = new StatCard("Precision", Theme::Teal);
    cardRec_ = new StatCard("Recall", Theme::Success);
    cardF1_ = new StatCard("F1-Score", Theme::Warning);
    for (StatCard* c : { cardAcc_, cardPrec_, cardRec_, cardF1_ }) cards->addWidget(c);
    root->addLayout(cards);

    // ---- row 1: metric bars, confusion matrix, learning curve
    auto* row1 = new QHBoxLayout;
    row1->setSpacing(14);
    metricsBars_ = new BarChartWidget("Held-out test performance");
    metricsBars_->setEmptyText("N/A - no labeled records evaluated yet");
    row1->addWidget(metricsBars_, 2);

    auto* cmCard = Theme::makeCard();
    auto* cm = new QVBoxLayout(cmCard);
    cm->setContentsMargins(16, 14, 16, 14);
    cm->addWidget(Theme::makeSectionTitle("Confusion matrix"));
    auto* grid = new QGridLayout;
    grid->setSpacing(8);
    grid->addWidget(Theme::makeMutedLabel(""), 0, 0);
    grid->addWidget(Theme::makeMutedLabel("Predicted Normal"), 0, 1, Qt::AlignCenter);
    grid->addWidget(Theme::makeMutedLabel("Predicted Suspicious"), 0, 2, Qt::AlignCenter);
    grid->addWidget(Theme::makeMutedLabel("Actual Normal"), 1, 0);
    grid->addWidget(Theme::makeMutedLabel("Actual Suspicious"), 2, 0);
    tn_ = matrixCell("True Negative", "#166534");
    fp_ = matrixCell("False Alarm (FP)", "#9A3412");
    fn_ = matrixCell("Missed Attack (FN)", "#991B1B");
    tp_ = matrixCell("True Positive", "#166534");
    grid->addWidget(tn_, 1, 1);
    grid->addWidget(fp_, 1, 2);
    grid->addWidget(fn_, 2, 1);
    grid->addWidget(tp_, 2, 2);
    cm->addLayout(grid);
    cm->addStretch();
    row1->addWidget(cmCard, 2);

    curve_ = new LineChartWidget("Learning curve (window accuracy)");
    curve_->setSeries({ "Accuracy" }, { Theme::Accent });
    curve_->setFixedYRange(0, 1);
    curve_->setPercentAxis(true);
    row1->addWidget(curve_, 3);
    root->addLayout(row1, 3);

    // ---- row 2: tree internals
    auto* row2 = new QHBoxLayout;
    row2->setSpacing(14);

    auto* treeCard = Theme::makeCard();
    auto* tl = new QVBoxLayout(treeCard);
    tl->setContentsMargins(16, 14, 16, 14);
    tl->addWidget(Theme::makeSectionTitle("Hoeffding Tree - recent split decisions"));
    treeInfo_ = new QLabel;
    treeInfo_->setTextFormat(Qt::RichText);
    tl->addWidget(treeInfo_);
    splitTable_ = new QTableWidget(0, 6);
    splitTable_->setHorizontalHeaderLabels({ "After records", "Feature", "Test", "Gain", "2nd best", "Bound (e)" });
    splitTable_->verticalHeader()->setVisible(false);
    splitTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    splitTable_->setAlternatingRowColors(true);
    splitTable_->setShowGrid(false);
    splitTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    splitTable_->verticalHeader()->setDefaultSectionSize(28);
    tl->addWidget(splitTable_);
    row2->addWidget(treeCard, 3);

    auto* col = new QVBoxLayout;
    col->setSpacing(14);
    featureBars_ = new BarChartWidget("Splits per feature (most used)");
    featureBars_->setEmptyText("The tree has not split yet");
    priorityBars_ = new BarChartWidget("Alerts by priority");
    col->addWidget(featureBars_);
    col->addWidget(priorityBars_);
    row2->addLayout(col, 2);
    root->addLayout(row2, 3);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &AnalyticsPage::refresh);
    timer_->start(700);
}

void AnalyticsPage::showEvent(QShowEvent*) { refresh(); }

void AnalyticsPage::refresh()
{
    if (!isVisible()) return;
    const QLocale loc;
    const ConfusionMatrix& m = engine_->metrics();
    const bool has = m.hasData();

    noteLabel_->setText(has
        ? QString("Metrics use a <b>stratified 70/30 holdout</b>: %1 training records and %2 held-out test records. "
                  "The tree and calibrator are frozen during testing; metrics use %3 labeled test records. "
                  "The positive class is 'suspicious'.")
              .arg(loc.toString(engine_->trainingProcessed()))
              .arg(loc.toString(engine_->testingProcessed()))
              .arg(loc.toString(m.total()))
        : "No evaluation yet. Metrics are computed only when the dataset has ground-truth labels and the dataset has been processed.");
    noteLabel_->setTextFormat(Qt::RichText);

    auto pct = [&](double v) { return has ? QString("%1%").arg(v * 100, 0, 'f', 2) : QString("N/A"); };
    cardAcc_->setValue(pct(m.accuracy()));  cardAcc_->setSubtitle("(TP+TN) / all");
    cardPrec_->setValue(pct(m.precision())); cardPrec_->setSubtitle("TP / (TP+FP)");
    cardRec_->setValue(pct(m.recall()));    cardRec_->setSubtitle("TP / (TP+FN)");
    cardF1_->setValue(pct(m.f1()));         cardF1_->setSubtitle("harmonic mean");

    if (has)
        metricsBars_->setBars({ "Accuracy", "Precision", "Recall", "F1-Score" },
                              { m.accuracy(), m.precision(), m.recall(), m.f1() },
                              { Theme::Accent, Theme::Teal, Theme::Success, Theme::Warning }, true);
    else
        metricsBars_->setBars({}, {}, {}, true);

    tn_->setText(QString("True Negative\n%1").arg(loc.toString(m.tn)));
    fp_->setText(QString("False Alarm (FP)\n%1").arg(loc.toString(m.fp)));
    fn_->setText(QString("Missed Attack (FN)\n%1").arg(loc.toString(m.fn)));
    tp_->setText(QString("True Positive\n%1").arg(loc.toString(m.tp)));

    QVector<double> acc;
    for (const ActivityPoint& p : engine_->activity()) acc << (p.windowAccuracy < 0 ? std::nan("") : p.windowAccuracy);
    curve_->setData({ acc });

    // ---- tree
    const HoeffdingTree& t = engine_->tree();
    treeInfo_->setText(QString("Training records <b>%1</b> &nbsp;|&nbsp; test records <b>%2</b> &nbsp;|&nbsp; calibrated observations <b>%3</b> "
                               "&nbsp;|&nbsp; nodes <b>%4</b> &nbsp;|&nbsp; leaves <b>%5</b> &nbsp;|&nbsp; depth <b>%6</b> &nbsp;|&nbsp; splits <b>%7</b>")
                           .arg(loc.toString(static_cast<qint64>(t.instancesSeen())))
                           .arg(loc.toString(engine_->testingProcessed()))
                           .arg(loc.toString(engine_->calibratedObservations()))
                           .arg(t.nodeCount()).arg(t.leafCount()).arg(t.depth()).arg(t.splitCount()));
    const auto& log = t.splitLog();
    const int n = static_cast<int>(std::min<size_t>(12, log.size()));
    splitTable_->setRowCount(n);
    for (int i = 0; i < n; ++i) {
        const SplitEvent& e = log[log.size() - 1 - static_cast<size_t>(i)];
        const QStringList cells = {
            loc.toString(static_cast<qint64>(e.instances)), QString::fromStdString(e.feature),
            e.nominal ? QString("category") : QString("<= %1").arg(e.threshold, 0, 'g', 5),
            QString::number(e.gain, 'f', 4), QString::number(e.secondGain, 'f', 4), QString::number(e.epsilon, 'f', 4) };
        for (int c = 0; c < cells.size(); ++c) {
            auto* it = new QTableWidgetItem(cells[c]);
            it->setTextAlignment(Qt::AlignCenter);
            splitTable_->setItem(i, c, it);
        }
    }

    // splits per feature (top 6)
    std::vector<std::pair<int, int>> ranking;
    for (size_t j = 0; j < t.splitsPerFeature().size(); ++j)
        if (t.splitsPerFeature()[j] > 0) ranking.push_back({ t.splitsPerFeature()[j], static_cast<int>(j) });
    std::sort(ranking.begin(), ranking.end(), [](auto& a, auto& b) { return a.first > b.first; });
    QVector<QString> names; QVector<double> vals; QVector<QColor> cols;
    for (size_t i = 0; i < ranking.size() && i < 6; ++i) {
        names << QString::fromStdString(t.features()[static_cast<size_t>(ranking[i].second)].name);
        vals << ranking[i].first;
        cols << Theme::Accent;
    }
    featureBars_->setBars(names, vals, cols, false);

    const AlertManager& am = engine_->alerts();
    priorityBars_->setBars({ "Critical", "High", "Medium", "Low" },
                           { double(am.countAtLevel(AlertLevel::Critical)), double(am.countAtLevel(AlertLevel::High)),
                             double(am.countAtLevel(AlertLevel::Medium)), double(am.countAtLevel(AlertLevel::Low)) },
                           { Theme::levelColor(AlertLevel::Critical), Theme::levelColor(AlertLevel::High),
                             Theme::levelColor(AlertLevel::Medium), Theme::levelColor(AlertLevel::Low) }, false);
}
