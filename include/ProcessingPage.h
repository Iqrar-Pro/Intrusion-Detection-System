// ProcessingPage.h - Module C GUI: Start / Pause / Resume / Stop and recent detection records.
#pragma once
#include "DetectionEngine.h"
#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QTimer;
class StatCard;
class LineChartWidget;

class ProcessingPage : public QWidget {
    Q_OBJECT
public:
    explicit ProcessingPage(DetectionEngine* engine, QWidget* parent = nullptr);
protected:
    void showEvent(QShowEvent*) override;
private slots:
    void refresh();
    void updateButtons();
    void onSpeedChanged();
    void onLearnToggled(bool on);
    void onReset();
private:
    DetectionEngine* engine_;
    QPushButton *startBtn_, *pauseBtn_, *resumeBtn_, *stopBtn_, *resetBtn_;
    QComboBox* speedCombo_;
    QCheckBox* learnCheck_;
    QProgressBar* progress_;
    QLabel *hint_, *progressLabel_;
    StatCard *cardState_, *cardProcessed_, *cardRate_, *cardAlerts_;
    QTableWidget* feed_;
    QPlainTextEdit* log_;
    LineChartWidget* accChart_;
    QTimer* timer_;
};
