// Grouped, throttled toast notifications for new alerts and scan summaries.
#pragma once
#include "DetectionEngine.h"
#include <QElapsedTimer>
#include <functional>
class QFrame;
class QLabel;

class Notifier : public QObject {
public:
    Notifier(QWidget* host, DetectionEngine* engine, std::function<void()> openAlerts);
    void check();
protected:
    bool eventFilter(QObject* o, QEvent* e) override;
private:
    void show(const QString& title, const QString& body, const QColor& color);
    void place();
    void summary();
    QWidget* host_;
    DetectionEngine* engine_;
    QFrame* box_;
    QLabel* text_;
    QTimer hide_, poll_;
    QElapsedTimer last_;
    size_t seen_ = 0;
    EngineState state_ = EngineState::Idle;
};
