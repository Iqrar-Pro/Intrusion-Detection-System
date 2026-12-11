// AnalyticsPage.h - Module G: accuracy, precision, recall, F1, confusion matrix, tree internals.
#pragma once
#include "DetectionEngine.h"
#include <QWidget>

class BarChartWidget;
class LineChartWidget;
class QLabel;
class QTableWidget;
class QTimer;
class StatCard;

class AnalyticsPage : public QWidget {
    Q_OBJECT
public:
    explicit AnalyticsPage(DetectionEngine* engine, QWidget* parent = nullptr);
protected:
    void showEvent(QShowEvent*) override;
private slots:
    void refresh();
private:
    DetectionEngine* engine_;
    StatCard *cardAcc_, *cardPrec_, *cardRec_, *cardF1_;
    BarChartWidget *metricsBars_, *featureBars_, *priorityBars_;
    LineChartWidget* curve_;
    QLabel *noteLabel_, *tn_, *fp_, *fn_, *tp_, *treeInfo_;
    QTableWidget* splitTable_;
    QTimer* timer_;
};
