// RecordDetailDialog.h - popup showing every feature of one record and its detection result.
#pragma once
#include "DetectionEngine.h"
#include <QWidget>

namespace RecordDetail {
void show(QWidget* parent, const DetectionEngine& engine, qint64 recordIndex);
}
