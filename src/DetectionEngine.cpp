#include "DetectionEngine.h"

#include <QLocale>
#include <array>
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

namespace { const int kTickMs = 30; }

DetectionEngine::DetectionEngine(QObject* parent) : QObject(parent)
{
    timer_.setInterval(kTickMs);
    connect(&timer_, &QTimer::timeout, this, &DetectionEngine::onTick);
    alerts_.setThresholds(settings_.criticalScore, settings_.highScore, settings_.mediumScore);
}

QString DetectionEngine::stateText() const
{
    switch (state_) {
    case EngineState::Running: return QStringLiteral("Running");
    case EngineState::Paused: return QStringLiteral("Paused");
    case EngineState::Stopped: return QStringLiteral("Stopped");
    case EngineState::Finished: return QStringLiteral("Finished");
    default: return QStringLiteral("Idle");
    }
}

QString DetectionEngine::modelStatus() const
{
    if (tree_.instancesSeen() == 0) return QStringLiteral("Untrained");
    return QString("Learning (%1 nodes)").arg(tree_.nodeCount());
}

qint64 DetectionEngine::highPriorityAlerts() const
{
    return static_cast<qint64>(alerts_.countAtLevel(AlertLevel::Critical) + alerts_.countAtLevel(AlertLevel::High));
}

double DetectionEngine::throughput() const
{
    return activeMs_ > 0 ? static_cast<double>(cursor_) * 1000.0 / static_cast<double>(activeMs_) : 0.0;
}

void DetectionEngine::setSettings(const EngineSettings& s)
{
    settings_ = s;
    alerts_.setThresholds(s.criticalScore, s.highScore, s.mediumScore);
}

void DetectionEngine::setDataset(std::shared_ptr<Dataset> dataset)
{
    timer_.stop();
    dataset_ = std::move(dataset);
    state_ = EngineState::Idle;
    clearResults();
    emit stateChanged(state_);
    emit datasetChanged();
    if (dataset_)
        emit logMessage(QString("Dataset '%1' loaded: %2 records, %3 features.")
                            .arg(dataset_->fileName(), QLocale().toString(dataset_->size()))
                            .arg(dataset_->featureCount()));
}

void DetectionEngine::clearResults()
{
    detections_.clear();
    activity_.clear();
    alerts_.clear();
    metrics_.clear();
    cursor_ = 0;
    processingOrder_.clear();
    normalCount_ = suspiciousCount_ = highAlerts_ = 0;
    activeMs_ = 0;
    carry_ = 0.0;
    bucketNormal_ = bucketSuspicious_ = bucketLabeled_ = bucketCorrect_ = 0;
    loggedSplits_ = 0;
    trainingRows_ = testingRows_ = 0;
    trainingProcessed_ = testingProcessed_ = 0;
    calibrator_.clear();

    std::vector<FeatureSpec> specs;
    if (dataset_) {
        for (const FeatureInfo& f : dataset_->features()) {
            FeatureSpec s;
            s.name = f.name.toStdString();
            s.nominal = f.nominal;
            s.numCategories = static_cast<int>(f.categories.size());
            specs.push_back(std::move(s));
        }
    }
    tree_.configure(std::move(specs), settings_.tree);
    emit resultsReset();
}

void DetectionEngine::resetAll()
{
    timer_.stop();
    state_ = EngineState::Idle;
    clearResults();
    emit stateChanged(state_);
    emit logMessage("Model, alerts and statistics were reset.");
}

void DetectionEngine::start()
{
    if (!dataset_) return;
    if (state_ == EngineState::Paused) { resume(); return; }
    if (state_ == EngineState::Running) return;

    clearResults();
    // Build a deterministic stratified 70/30 holdout. Keep only two class
    // buckets plus the final order to reduce temporary memory for large CSVs.
    std::array<std::vector<size_t>, 2> labeledRows;
    std::vector<size_t> unlabeledRows;
    for (auto& rows : labeledRows)
        rows.reserve(static_cast<size_t>(dataset_->size() / 2 + 1));
    unlabeledRows.reserve(static_cast<size_t>(dataset_->size() / 10 + 1));

    for (qint64 i = 0; i < dataset_->size(); ++i) {
        const int label = dataset_->label(i);
        if (label == 0 || label == 1)
            labeledRows[static_cast<size_t>(label)].push_back(static_cast<size_t>(i));
        else
            unlabeledRows.push_back(static_cast<size_t>(i));
    }

    std::mt19937_64 splitRng(0xC7B3A6D5E7F90123ull);
    processingOrder_.clear();
    std::vector<size_t> testOrder;
    processingOrder_.reserve(static_cast<size_t>(dataset_->size()));
    testOrder.reserve(static_cast<size_t>(dataset_->size() / 3 + 1));

    for (auto& rows : labeledRows) {
        std::shuffle(rows.begin(), rows.end(), splitRng);
        if (rows.empty()) continue;
        size_t trainCount = rows.size() >= 2
            ? static_cast<size_t>(std::floor(rows.size() * 0.70)) : rows.size();
        if (rows.size() >= 2)
            trainCount = std::clamp<size_t>(trainCount, 1, rows.size() - 1);
        processingOrder_.insert(processingOrder_.end(), rows.begin(),
                                rows.begin() + static_cast<std::ptrdiff_t>(trainCount));
        testOrder.insert(testOrder.end(), rows.begin() + static_cast<std::ptrdiff_t>(trainCount), rows.end());
    }

    // Unlabeled records are evaluated for detections but never train or affect metrics.
    std::shuffle(unlabeledRows.begin(), unlabeledRows.end(), splitRng);
    testOrder.insert(testOrder.end(), unlabeledRows.begin(), unlabeledRows.end());

    if (testOrder.empty() && processingOrder_.size() >= 2) {
        testOrder.push_back(processingOrder_.back());
        processingOrder_.pop_back();
    }
    std::shuffle(processingOrder_.begin(), processingOrder_.end(), splitRng);
    std::shuffle(testOrder.begin(), testOrder.end(), splitRng);

    trainingRows_ = static_cast<qint64>(processingOrder_.size());
    testingRows_ = static_cast<qint64>(testOrder.size());
    processingOrder_.insert(processingOrder_.end(), testOrder.begin(), testOrder.end());
    bucketSize_ = static_cast<int>(std::max<qint64>(10, std::max<qint64>(1, testingRows_) / 120));
    detections_.reserve(static_cast<size_t>(std::min<qint64>(testingRows_, 100000)));
    state_ = EngineState::Running;
    tickClock_.start();
    timer_.start();
    emit stateChanged(state_);
    emit logMessage(QString("Processing started (%1 records).").arg(QLocale().toString(dataset_->size())));
    emit logMessage(QString("Holdout evaluation: %1 training records, %2 testing records (70/30 split).")
                        .arg(trainingRows_).arg(testingRows_));
    if (!dataset_->hasLabels())
        emit logMessage("WARNING: no labels available. The model cannot learn and no metrics will be computed.");
    else if (!settings_.onlineLearning)
        emit logMessage("WARNING: learning is disabled. The training partition will not train the model.");
}

void DetectionEngine::pause()
{
    if (state_ != EngineState::Running) return;
    timer_.stop();
    state_ = EngineState::Paused;
    emit stateChanged(state_);
    emit logMessage("Processing paused.");
}

void DetectionEngine::resume()
{
    if (state_ != EngineState::Paused) return;
    state_ = EngineState::Running;
    tickClock_.restart();
    timer_.start();
    emit stateChanged(state_);
    emit logMessage("Processing resumed.");
}

void DetectionEngine::stop()
{
    if (state_ != EngineState::Running && state_ != EngineState::Paused) return;
    finish(EngineState::Stopped);
}

void DetectionEngine::finish(EngineState finalState)
{
    timer_.stop();
    if (bucketNormal_ + bucketSuspicious_ >= bucketSize_ / 2) flushBucket();   // ignore a tiny last window
    state_ = finalState;
    emit stateChanged(state_);
    if (finalState == EngineState::Finished) {
        emit logMessage(QString("Processing finished: %1 records, %2 alerts.")
                            .arg(QLocale().toString(static_cast<qint64>(cursor_)))
                            .arg(alerts_.totalCount()));
        if (metrics_.hasData())
            emit logMessage(QString("Held-out test metrics: accuracy %1%, precision %2%, recall %3%, F1 %4%.")
                                .arg(metrics_.accuracy() * 100, 0, 'f', 2).arg(metrics_.precision() * 100, 0, 'f', 2)
                                .arg(metrics_.recall() * 100, 0, 'f', 2).arg(metrics_.f1() * 100, 0, 'f', 2));
    } else {
        emit logMessage(QString("Processing stopped at record %1.").arg(QLocale().toString(static_cast<qint64>(cursor_))));
    }
}

void DetectionEngine::onTick()
{
    if (!dataset_) { timer_.stop(); return; }
    activeMs_ += tickClock_.restart();

    const size_t total = static_cast<size_t>(dataset_->size());
    size_t quota = std::numeric_limits<size_t>::max();
    if (settings_.ratePerSecond > 0) {
        carry_ += settings_.ratePerSecond * (kTickMs / 1000.0);
        quota = static_cast<size_t>(carry_);
        carry_ -= static_cast<double>(quota);
    }

    QElapsedTimer budget;
    budget.start();
    size_t done = 0;
    while (cursor_ < total && done < quota) {
        processRecord(static_cast<qint64>(processingOrder_[cursor_]));
        ++cursor_;
        ++done;
        if ((done & 63) == 0 && budget.elapsed() >= 20) break;   // keep the GUI responsive
    }

    // Log the newest tree splits (at most 3 per tick)
    const int newSplits = tree_.splitCount() - loggedSplits_;
    if (newSplits > 0) {
        const auto& log = tree_.splitLog();
        const int show = std::min<int>(3, std::min<int>(newSplits, static_cast<int>(log.size())));
        for (int i = show; i >= 1; --i) {
            const SplitEvent& e = log[log.size() - static_cast<size_t>(i)];
            emit logMessage(QString("Tree split on '%1'%2 (gain %3 vs %4, Hoeffding bound %5)")
                                .arg(QString::fromStdString(e.feature),
                                     e.nominal ? QString() : QString(" <= %1").arg(e.threshold, 0, 'g', 5))
                                .arg(e.gain, 0, 'f', 3).arg(e.secondGain, 0, 'f', 3).arg(e.epsilon, 0, 'f', 3));
        }
        loggedSplits_ = tree_.splitCount();
    }

    if (cursor_ >= total) finish(EngineState::Finished);
}

void DetectionEngine::processRecord(qint64 index)
{
    const float* x = dataset_->row(index);
    const int actual = dataset_->label(index);

    // PHASE 1: training partition. Predict first so the calibrator learns from
    // out-of-sample-in-time predictions, then update the tree with the label.
    if (static_cast<qint64>(cursor_) < trainingRows_) {
        const TreePrediction raw = tree_.predict(x);
        if (actual >= 0) {
            calibrator_.update(raw.probSuspicious, actual);
            if (settings_.onlineLearning) tree_.train(x, actual);
        }
        ++trainingProcessed_;
        return;
    }

    // PHASE 2: held-out test partition. The model and calibrator are frozen.
    // This makes the reported metrics a genuine train/test evaluation.
    const TreePrediction raw = tree_.predict(x);
    const double calibratedProbability = calibrator_.calibrate(raw.probSuspicious);
    const double risk = calibratedProbability * 100.0;
    const int predicted = (raw.modelTrained && calibratedProbability >= settings_.threshold) ? 1 : 0;

    if (actual >= 0) {
        metrics_.add(actual, predicted);
        ++bucketLabeled_;
        if (actual == predicted) ++bucketCorrect_;
    }

    Detection d;
    d.recordIndex = static_cast<quint32>(index);
    d.risk = static_cast<float>(risk);
    d.predicted = static_cast<qint8>(predicted);
    d.actual = static_cast<qint8>(actual);
    if (predicted == 1) {
        alerts_.addAlert(index, risk, dataset_->labelName(index));
        d.level = static_cast<qint8>(alerts_.history().back().level);
        ++suspiciousCount_;
        ++bucketSuspicious_;
    } else {
        ++normalCount_;
        ++bucketNormal_;
    }
    detections_.push_back(d);
    ++testingProcessed_;

    if (bucketNormal_ + bucketSuspicious_ >= bucketSize_) flushBucket();
}

void DetectionEngine::flushBucket()
{
    if (bucketNormal_ + bucketSuspicious_ == 0) return;
    ActivityPoint pt;
    pt.normal = bucketNormal_;
    pt.suspicious = bucketSuspicious_;
    pt.windowAccuracy = bucketLabeled_ > 0 ? static_cast<double>(bucketCorrect_) / bucketLabeled_ : -1.0;
    activity_.push_back(pt);
    bucketNormal_ = bucketSuspicious_ = bucketLabeled_ = bucketCorrect_ = 0;
}
