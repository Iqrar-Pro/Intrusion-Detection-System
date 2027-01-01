// DetectionEngine.h - Module C: incremental (streaming) processing.
// It owns the dataset, the Hoeffding Tree, the alert heap and the statistics.
// Records are processed in small time-sliced batches driven by a QTimer, so the
// window stays responsive and Start / Pause / Resume / Stop work immediately.
#pragma once
#include "Alert.h"
#include "Dataset.h"
#include "HoeffdingTree.h"
#include "PerformanceMetrics.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <memory>
#include <vector>

enum class EngineState { Idle, Running, Paused, Stopped, Finished };

struct EngineSettings {
    HoeffdingParams tree;
    double threshold = 0.5;         // probability needed to call a record suspicious
    bool onlineLearning = true;     // train on the 70% training partition
    int ratePerSecond = 1000;       // 0 = as fast as possible
    double criticalScore = 90.0;
    double highScore = 75.0;
    double mediumScore = 60.0;
};

struct Detection {
    quint32 recordIndex = 0;
    float risk = 0.f;
    qint8 predicted = 0;            // 0 normal, 1 suspicious
    qint8 actual = -1;              // -1 = no label
    qint8 level = -1;               // alert level (0..3) or -1 if no alert
};

struct ActivityPoint {
    int normal = 0;
    int suspicious = 0;
    double windowAccuracy = -1.0;   // accuracy inside this window, -1 = no labels
};

class DetectionEngine : public QObject {
    Q_OBJECT
public:
    explicit DetectionEngine(QObject* parent = nullptr);

    void setDataset(std::shared_ptr<Dataset> dataset);
    const std::shared_ptr<Dataset>& dataset() const { return dataset_; }
    bool hasDataset() const { return dataset_ != nullptr; }

    EngineState state() const { return state_; }
    QString stateText() const;
    void start();
    void pause();
    void resume();
    void stop();
    void resetAll();                 // clears model, alerts and statistics

    const EngineSettings& settings() const { return settings_; }
    void setSettings(const EngineSettings& s);

    qint64 processed() const { return static_cast<qint64>(cursor_); }
    qint64 normalCount() const { return normalCount_; }
    qint64 suspiciousCount() const { return suspiciousCount_; }
    qint64 highPriorityAlerts() const;
    double throughput() const;       // records per second while running
    const std::vector<Detection>& detections() const { return detections_; }
    const std::vector<ActivityPoint>& activity() const { return activity_; }
    const ConfusionMatrix& metrics() const { return metrics_; }
    qint64 trainingRows() const { return trainingRows_; }
    qint64 testingRows() const { return testingRows_; }
    qint64 trainingProcessed() const { return trainingProcessed_; }
    qint64 testingProcessed() const { return testingProcessed_; }
    qint64 calibratedObservations() const { return calibrator_.observations(); }
    const HoeffdingTree& tree() const { return tree_; }
    AlertManager& alerts() { return alerts_; }
    const AlertManager& alerts() const { return alerts_; }
    QString modelStatus() const;

signals:
    void stateChanged(EngineState state);
    void datasetChanged();
    void resultsReset();
    void logMessage(const QString& text);

private slots:
    void onTick();

private:
    void clearResults();
    void processRecord(qint64 index);
    void flushBucket();
    void finish(EngineState finalState);

    std::shared_ptr<Dataset> dataset_;
    HoeffdingTree tree_;
    AlertManager alerts_;
    ConfusionMatrix metrics_;
    ProbabilityCalibrator calibrator_;
    EngineSettings settings_;
    EngineState state_ = EngineState::Idle;

    std::vector<Detection> detections_;
    std::vector<ActivityPoint> activity_;
    size_t cursor_ = 0;
    std::vector<size_t> processingOrder_;
    qint64 trainingRows_ = 0, testingRows_ = 0;
    qint64 trainingProcessed_ = 0, testingProcessed_ = 0;
    qint64 normalCount_ = 0, suspiciousCount_ = 0, highAlerts_ = 0;

    QTimer timer_;
    QElapsedTimer tickClock_;
    qint64 activeMs_ = 0;
    double carry_ = 0.0;
    int bucketSize_ = 100;
    int bucketNormal_ = 0, bucketSuspicious_ = 0, bucketLabeled_ = 0, bucketCorrect_ = 0;
    int loggedSplits_ = 0;
};
