// AlertTableHelper.h - shared helpers for the small alert tables (dashboard + queue view).
#pragma once
#include "Alert.h"
#include <vector>

class QTableWidget;

namespace AlertTableHelper {
void setupAlertTable(QTableWidget* table);                                  // 6 columns, styled
void fillAlerts(QTableWidget* table, const std::vector<Alert>& alerts);     // given order
void fillRecent(QTableWidget* table, const AlertManager& manager, int n);   // newest n alerts
}
