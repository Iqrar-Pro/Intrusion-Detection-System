#include "ProcessingPage.h"
#include "AppSettings.h"
#include "ChartWidgets.h"
#include "IconFactory.h"
#include "StatCard.h"
#include "Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

ProcessingPage::ProcessingPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // ---- control card
    auto* ctl = Theme::makeCard();
    auto* cl = new QVBoxLayout(ctl);
    cl->setContentsMargins(16, 14, 16, 14);
    cl->setSpacing(10);
    cl->addWidget(Theme::makeSectionTitle("CSV Dataset Processing"));

    auto* row = new QHBoxLayout;
    row->setSpacing(10);
    startBtn_ = Theme::makeButton("Start", IconFactory::make(IconFactory::Icon::Play, QColor("#FFFFFF")), "success");
    pauseBtn_ = Theme::makeButton("Pause", IconFactory::make(IconFactory::Icon::Pause, QColor("#FFFFFF")), "warning");
    resumeBtn_ = Theme::makeButton("Resume", IconFactory::make(IconFactory::Icon::Play, QColor("#041018")), "primary");
    stopBtn_ = Theme::makeButton("Stop", IconFactory::make(IconFactory::Icon::Stop, QColor("#FFFFFF")), "danger");
    resetBtn_ = Theme::makeButton("Reset Model", IconFactory::make(IconFactory::Icon::Refresh, Theme::TextPrimary), "");
    for (auto* b : { startBtn_, pauseBtn_, resumeBtn_, stopBtn_, resetBtn_ }) row->addWidget(b);
    row->addStretch();
    row->addWidget(new QLabel("Speed:"));
    speedCombo_ = new QComboBox;
    speedCombo_->addItem("50 records/s", 50);
    speedCombo_->addItem("200 records/s", 200);
    speedCombo_->addItem("1,000 records/s", 1000);
    speedCombo_->addItem("5,000 records/s", 5000);
    speedCombo_->addItem("20,000 records/s", 20000);
    speedCombo_->addItem("Maximum", 0);
    row->addWidget(speedCombo_);
    cl->addLayout(row);

    learnCheck_ = new QCheckBox("Train model using labeled records in the 70% training partition");
    cl->addWidget(learnCheck_);
    progress_ = new QProgressBar;
    progressLabel_ = Theme::makeMutedLabel("");
    hint_ = Theme::makeMutedLabel("");
    cl->addWidget(progress_);
    cl->addWidget(progressLabel_);
    cl->addWidget(hint_);
    root->addWidget(ctl);

    // ---- counters
    auto* cards = new QHBoxLayout;
    cards->setSpacing(14);
    cardState_ = new StatCard("State", Theme::Accent);
    cardProcessed_ = new StatCard("Processed", Theme::Teal);
    cardRate_ = new StatCard("Throughput", Theme::Success);
    cardAlerts_ = new StatCard("Alerts Raised", Theme::Warning);
    for (StatCard* c : { cardState_, cardProcessed_, cardRate_, cardAlerts_ }) cards->addWidget(c);
    root->addLayout(cards);

    // ---- feed + log + learning curve
    auto* mid = new QHBoxLayout;
    mid->setSpacing(14);

    auto* feedCard = Theme::makeCard();
    auto* fl = new QVBoxLayout(feedCard);
    fl->setContentsMargins(16, 14, 16, 14);
    fl->addWidget(Theme::makeSectionTitle("Recent detection records"));
    feed_ = new QTableWidget(0, 5);
    feed_->setHorizontalHeaderLabels({ "Record #", "Predicted", "Risk", "Ground Truth", "Result" });
    feed_->verticalHeader()->setVisible(false);
    feed_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    feed_->setAlternatingRowColors(true);
    feed_->setShowGrid(false);
    feed_->setSelectionMode(QAbstractItemView::NoSelection);
    feed_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    feed_->verticalHeader()->setDefaultSectionSize(28);
    fl->addWidget(feed_);
    mid->addWidget(feedCard, 3);

    auto* logCard = Theme::makeCard();
    auto* ll = new QVBoxLayout(logCard);
    ll->setContentsMargins(16, 14, 16, 14);
    ll->addWidget(Theme::makeSectionTitle("Event log"));
    log_ = new QPlainTextEdit;
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(500);
    ll->addWidget(log_);
    mid->addWidget(logCard, 2);
    root->addLayout(mid, 3);

    accChart_ = new LineChartWidget("Learning curve - accuracy inside each window of records");
    accChart_->setSeries({ "Window accuracy" }, { Theme::Accent });
    accChart_->setFixedYRange(0, 1);
    accChart_->setPercentAxis(true);
    accChart_->setXLabel("Processing time");
    accChart_->setMinimumHeight(200);
    root->addWidget(accChart_, 2);

    connect(startBtn_, &QPushButton::clicked, engine_, &DetectionEngine::start);
    connect(pauseBtn_, &QPushButton::clicked, engine_, &DetectionEngine::pause);
    connect(resumeBtn_, &QPushButton::clicked, engine_, &DetectionEngine::resume);
    connect(stopBtn_, &QPushButton::clicked, engine_, &DetectionEngine::stop);
    connect(resetBtn_, &QPushButton::clicked, this, &ProcessingPage::onReset);
    connect(speedCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProcessingPage::onSpeedChanged);
    connect(learnCheck_, &QCheckBox::toggled, this, &ProcessingPage::onLearnToggled);
    connect(engine_, &DetectionEngine::stateChanged, this, &ProcessingPage::updateButtons);
    connect(engine_, &DetectionEngine::datasetChanged, this, &ProcessingPage::updateButtons);
    connect(engine_, &DetectionEngine::logMessage, this, [this](const QString& m) {
        log_->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss") + "  " + m);
    });

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &ProcessingPage::refresh);
    timer_->start(250);
    learnCheck_->setChecked(engine_->settings().onlineLearning);
    const int idx = speedCombo_->findData(engine_->settings().ratePerSecond);
    speedCombo_->setCurrentIndex(idx >= 0 ? idx : 2);
    updateButtons();
}

void ProcessingPage::showEvent(QShowEvent*)
{
    learnCheck_->blockSignals(true);
    learnCheck_->setChecked(engine_->settings().onlineLearning);
    learnCheck_->blockSignals(false);
    speedCombo_->blockSignals(true);
    speedCombo_->setCurrentIndex(std::max(0, speedCombo_->findData(engine_->settings().ratePerSecond)));
    speedCombo_->blockSignals(false);
    updateButtons();
    refresh();
}

void ProcessingPage::onSpeedChanged()
{
    EngineSettings s = engine_->settings();
    s.ratePerSecond = speedCombo_->currentData().toInt();
    engine_->setSettings(s);
}

void ProcessingPage::onLearnToggled(bool on)
{
    EngineSettings s = engine_->settings();
    s.onlineLearning = on;
    engine_->setSettings(s);
}

void ProcessingPage::onReset()
{
    if (!AppSettings::prefs().confirmReset || QMessageBox::question(this, "Reset", "Reset the active model and clear the current alerts and statistics? Saved history is kept.") == QMessageBox::Yes)
        engine_->resetAll();
}

void ProcessingPage::updateButtons()
{
    const EngineState st = engine_->state();
    const bool has = engine_->hasDataset();
    const bool idle = (st == EngineState::Idle || st == EngineState::Stopped || st == EngineState::Finished);
    startBtn_->setEnabled(has && idle);
    pauseBtn_->setEnabled(st == EngineState::Running);
    resumeBtn_->setEnabled(st == EngineState::Paused);
    stopBtn_->setEnabled(st == EngineState::Running || st == EngineState::Paused);
    resetBtn_->setEnabled(st != EngineState::Running);
    hint_->setText(has ? (idle && st != EngineState::Idle ? "Press Start to analyze the dataset again from the first record (model is retrained)." : QString())
                       : "Load a dataset first (Dataset Manager).");
}

void ProcessingPage::refresh()
{
    if (!isVisible()) return;
    const QLocale loc;
    const qint64 processed = engine_->processed();
    const qint64 total = engine_->hasDataset() ? engine_->dataset()->size() : 0;
    progress_->setValue(total ? static_cast<int>(processed * 100 / total) : 0);
    progressLabel_->setText(QString("%1 / %2 total | training %3 / %4 | testing %5 / %6")
        .arg(loc.toString(processed), loc.toString(total))
        .arg(loc.toString(engine_->trainingProcessed()), loc.toString(engine_->trainingRows()))
        .arg(loc.toString(engine_->testingProcessed()), loc.toString(engine_->testingRows())));
    cardState_->setValue(engine_->stateText());
    cardState_->setSubtitle(engine_->modelStatus());
    cardProcessed_->setValue(loc.toString(processed));
    cardProcessed_->setSubtitle(QString("%1 normal / %2 suspicious").arg(loc.toString(engine_->normalCount()), loc.toString(engine_->suspiciousCount())));
    cardRate_->setValue(QString("%1/s").arg(engine_->throughput(), 0, 'f', 0));
    cardRate_->setSubtitle("average while running");
    cardAlerts_->setValue(loc.toString(static_cast<qint64>(engine_->alerts().totalCount())));
    cardAlerts_->setSubtitle(QString("%1 high priority").arg(engine_->highPriorityAlerts()));

    // Show the newest 12 detections
    const auto& det = engine_->detections();
    const int n = static_cast<int>(std::min<size_t>(12, det.size()));
    feed_->setRowCount(n);
    for (int i = 0; i < n; ++i) {
        const Detection& d = det[det.size() - 1 - static_cast<size_t>(i)];
        auto put = [&](int col, const QString& t, const QColor& c = QColor()) {
            auto* it = new QTableWidgetItem(t);
            it->setTextAlignment(Qt::AlignCenter);
            if (c.isValid()) it->setForeground(c);
            feed_->setItem(i, col, it);
        };
        put(0, QString::number(static_cast<qlonglong>(d.recordIndex) + 1));
        put(1, d.predicted ? "Suspicious" : "Normal", d.predicted ? Theme::Danger : Theme::Success);
        put(2, QString::number(static_cast<double>(d.risk), 'f', 1));
        put(3, engine_->dataset()->labelName(d.recordIndex));
        if (d.actual < 0) put(4, "-");
        else put(4, d.actual == d.predicted ? "Correct" : (d.actual == 1 ? "Missed attack" : "False alarm"),
                 d.actual == d.predicted ? Theme::Success : Theme::Warning);
    }

    QVector<double> acc;
    for (const ActivityPoint& p : engine_->activity()) acc << (p.windowAccuracy < 0 ? std::nan("") : p.windowAccuracy);
    accChart_->setData({ acc });
}
