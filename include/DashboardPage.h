
#pragma once

#include "DetectionEngine.h"
#include <QWidget>

class StatCard;
class LineChartWidget;
class DonutChartWidget;
class QLabel;
class QProgressBar;
class QTableWidget;
class QTimer;
class QShowEvent;

class DashboardPage : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardPage(
        DetectionEngine* engine,
        QWidget* parent = nullptr
    );

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void refresh();

private:
    DetectionEngine* engine_;

    StatCard* cardTotal_;
    StatCard* cardPending_;
    StatCard* cardCritical_;
    StatCard* cardProcessed_;
    StatCard* cardNormal_;
    StatCard* cardSuspicious_;
    StatCard* cardAlerts_;
    StatCard* cardHigh_;

    LineChartWidget* activityChart_;
    DonutChartWidget* donut_;

    QTableWidget* recentTable_;

    QProgressBar* progress_;

    QLabel* stateLabel_;
    QLabel* modelLabel_;
    QLabel* progressLabel_;
    QLabel* metricsLabel_;

    QTimer* timer_;
};
