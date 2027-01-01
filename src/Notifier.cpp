#include "Notifier.h"
#include "AppSettings.h"
#include "Theme.h"
#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

Notifier::Notifier(QWidget* host, DetectionEngine* engine, std::function<void()> openAlerts)
    : QObject(host), host_(host), engine_(engine)
{
    box_ = new QFrame(host);
    box_->setObjectName("Toast");
    auto* v = new QVBoxLayout(box_);
    text_ = new QLabel; text_->setWordWrap(true); text_->setTextFormat(Qt::RichText);
    v->addWidget(text_);
    auto* row = new QHBoxLayout;
    auto* view = Theme::makeButton("View alerts", QIcon(), "");
    auto* close = Theme::makeButton("Dismiss", QIcon(), "");
    row->addStretch(); row->addWidget(view); row->addWidget(close);
    v->addLayout(row);
    box_->setFixedWidth(360);
    box_->hide();
    hide_.setSingleShot(true);
    connect(&hide_, &QTimer::timeout, box_, &QWidget::hide);
    connect(close, &QPushButton::clicked, box_, &QWidget::hide);
    connect(view, &QPushButton::clicked, this, [this, openAlerts] { box_->hide(); openAlerts(); });
    connect(&poll_, &QTimer::timeout, this, [this] { check(); });
    poll_.start(1000);
    host_->installEventFilter(this);
}

bool Notifier::eventFilter(QObject* o, QEvent* e)
{
    if (e->type() == QEvent::Resize && box_->isVisible()) place();
    return QObject::eventFilter(o, e);
}

void Notifier::place()
{
    box_->adjustSize();
    box_->move(host_->width() - box_->width() - 20, host_->height() - box_->height() - 20);
}

void Notifier::show(const QString& title, const QString& body, const QColor& color)
{
    box_->setStyleSheet(QString("QFrame#Toast{background:#15233A;border:2px solid %1;border-radius:12px;}").arg(color.name()));
    text_->setText(QString("<b style='color:%1;font-size:11pt'>%2</b><br>%3").arg(color.name(), title, body));
    place();
    box_->show();
    box_->raise();
    hide_.start(9000);
    if (AppSettings::prefs().sound) QApplication::beep();
}

void Notifier::check()
{
    const Prefs p = AppSettings::prefs();
    const EngineState now = engine_->state();
    const bool justFinished = now == EngineState::Finished && state_ != now;
    state_ = now;
    const auto& h = engine_->alerts().history();
    if (h.size() < seen_) seen_ = 0;
    if (justFinished) { seen_ = h.size(); if (p.notify) summary(); return; }
    if (h.size() == seen_ || (last_.isValid() && last_.elapsed() < 6000)) return;
    int count[4] = { 0, 0, 0, 0 };
    for (size_t i = seen_; i < h.size(); ++i) ++count[static_cast<int>(h[i].level)];
    int top = 3;
    while (top > 0 && !count[top]) --top;
    const size_t fresh = h.size() - seen_;
    seen_ = h.size();
    if (!p.notify || (top == 3 && !p.criticalPopups)) return;
    last_.start();
    show("SECURITY ALERT DETECTED",
         QString("%1 potentially suspicious record(s) found.<br>Highest risk level: <b>%2</b>.<br>Review the Security Alerts page.")
             .arg(fresh).arg(AlertManager::levelName(AlertLevel(top)).toUpper()),
         Theme::levelColor(AlertLevel(top)));
}

void Notifier::summary()
{
    const qint64 n = engine_->processed(), bad = engine_->suspiciousCount(), good = engine_->normalCount();
    if (!n) return;
    show("DATASET SCAN COMPLETED",
         QString("Total records: %1<br>Classified normal: %2 (%3%)<br>Classified suspicious: %4 (%5%)<br>"
                 "These are model classifications, not proof that data is safe or unsafe.%6")
             .arg(n).arg(good).arg(good * 100.0 / n, 0, 'f', 1).arg(bad).arg(bad * 100.0 / n, 0, 'f', 1)
             .arg(bad ? "<br><b>Review the alerts before treating this dataset as safe.</b>" : ""),
         bad ? Theme::Warning : Theme::Success);
}
