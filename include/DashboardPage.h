// DashboardPage.h - Module A: overview dashboard.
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

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(DetectionEngine* engine, QWidget* parent = nullptr);
protected:
    void showEvent(QShowEvent*) override;
private slots:
    void refresh();
private:
    DetectionEngine* engine_;
    StatCard *cardProcessed_, *cardNormal_, *cardSuspicious_, *cardAlerts_, *cardHigh_;
    LineChartWidget* activityChart_;
    DonutChartWidget* donut_;
    QTableWidget* recentTable_;
    QProgressBar* progress_;
    QLabel *stateLabel_, *modelLabel_, *progressLabel_, *metricsLabel_;
    QTimer* timer_;
};
