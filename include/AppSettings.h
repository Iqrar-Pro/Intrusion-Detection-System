// Persistent preferences (QSettings).
#pragma once
#include "DetectionEngine.h"
#include <QSettings>

struct Prefs {
    QString accent = "#22D3EE";
    bool compact = false, notify = true, criticalPopups = true, sound = false;
    bool confirmClear = true, confirmReset = true;
    int maxRows = 500000, headerMode = -1;   // -1 auto, 0 no header, 1 header
};

namespace AppSettings {
inline Prefs prefs()
{
    QSettings q; Prefs p;
    p.accent = q.value("ui/accent", p.accent).toString();
    p.compact = q.value("ui/compact", p.compact).toBool();
    p.notify = q.value("notify/enabled", p.notify).toBool();
    p.criticalPopups = q.value("notify/critical", p.criticalPopups).toBool();
    p.sound = q.value("notify/sound", p.sound).toBool();
    p.confirmClear = q.value("app/confirmClear", p.confirmClear).toBool();
    p.confirmReset = q.value("app/confirmReset", p.confirmReset).toBool();
    p.maxRows = q.value("data/maxRows", p.maxRows).toInt();
    p.headerMode = q.value("data/headerMode", p.headerMode).toInt();
    return p;
}
inline void save(const Prefs& p)
{
    QSettings q;
    q.setValue("ui/accent", p.accent); q.setValue("ui/compact", p.compact);
    q.setValue("notify/enabled", p.notify); q.setValue("notify/critical", p.criticalPopups); q.setValue("notify/sound", p.sound);
    q.setValue("app/confirmClear", p.confirmClear); q.setValue("app/confirmReset", p.confirmReset);
    q.setValue("data/maxRows", p.maxRows); q.setValue("data/headerMode", p.headerMode);
}
inline EngineSettings engine()
{
    QSettings q; EngineSettings s;
    s.threshold = q.value("det/threshold", s.threshold).toDouble();
    s.criticalScore = q.value("det/critical", s.criticalScore).toDouble();
    s.highScore = q.value("det/high", s.highScore).toDouble();
    s.mediumScore = q.value("det/medium", s.mediumScore).toDouble();
    s.ratePerSecond = q.value("det/rate", s.ratePerSecond).toInt();
    s.onlineLearning = q.value("det/learn", s.onlineLearning).toBool();
    s.tree.delta = q.value("tree/delta", s.tree.delta).toDouble();
    s.tree.tau = q.value("tree/tau", s.tree.tau).toDouble();
    s.tree.gracePeriod = q.value("tree/grace", s.tree.gracePeriod).toInt();
    s.tree.maxDepth = q.value("tree/depth", s.tree.maxDepth).toInt();
    return s;
}
inline void save(const EngineSettings& s)
{
    QSettings q;
    q.setValue("det/threshold", s.threshold); q.setValue("det/critical", s.criticalScore);
    q.setValue("det/high", s.highScore); q.setValue("det/medium", s.mediumScore);
    q.setValue("det/rate", s.ratePerSecond); q.setValue("det/learn", s.onlineLearning);
    q.setValue("tree/delta", s.tree.delta); q.setValue("tree/tau", s.tree.tau);
    q.setValue("tree/grace", s.tree.gracePeriod); q.setValue("tree/depth", s.tree.maxDepth);
}
}
