// SettingsPage.h - tree parameters, detection threshold and alert priority levels.
#pragma once
#include "DetectionEngine.h"
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSpinBox;

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(DetectionEngine* engine, QWidget* parent = nullptr);
protected:
    void showEvent(QShowEvent*) override;
private slots:
    void apply();
    void restoreDefaults();
private:
    void load(const EngineSettings& s);
    DetectionEngine* engine_;
    QComboBox* deltaCombo_;
    QDoubleSpinBox *tauSpin_, *thresholdSpin_, *criticalSpin_, *highSpin_, *mediumSpin_;
    QSpinBox *graceSpin_, *depthSpin_;
    QCheckBox* learnCheck_;
    QLabel* status_;
};
