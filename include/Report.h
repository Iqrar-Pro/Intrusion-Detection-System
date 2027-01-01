// Scan snapshot, persistent history, report HTML and PDF export.
#pragma once
#include "DetectionEngine.h"
#include <QJsonArray>
#include <QJsonObject>

namespace Report {
QJsonObject snapshot(const DetectionEngine& engine);   // real values from the engine
QString html(const QJsonObject& scan);
bool exportPdf(const QJsonObject& scan, const QString& path);
QJsonArray history();
bool saveHistory(const QJsonArray& all);
bool addToHistory(QJsonObject scan);
bool updateLatestAlerts(const DetectionEngine& engine);
}
