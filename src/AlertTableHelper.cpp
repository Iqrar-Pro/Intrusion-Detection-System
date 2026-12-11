#include "AlertTableHelper.h"
#include "Theme.h"

#include <QHeaderView>
#include <QTableWidget>

namespace AlertTableHelper {

void setupAlertTable(QTableWidget* t)
{
    t->setColumnCount(6);
    t->setHorizontalHeaderLabels({ "Alert ID", "Record #", "Risk Score", "Priority", "Ground Truth", "Raised At" });
    t->verticalHeader()->setVisible(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setHighlightSections(false);
    t->verticalHeader()->setDefaultSectionSize(34);
}

static void setRow(QTableWidget* t, int row, const Alert& a)
{
    auto cell = [&](int col, const QString& text, const QColor& color = QColor()) {
        auto* item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        if (color.isValid()) item->setForeground(color);
        t->setItem(row, col, item);
    };
    cell(0, QString::number(a.id));
    cell(1, QString::number(a.recordIndex + 1));
    cell(2, QString::number(a.riskScore, 'f', 1));
    cell(3, AlertManager::levelName(a.level), Theme::levelColor(a.level));
    cell(4, a.groundTruth);
    cell(5, a.raisedAt.toString("HH:mm:ss"));
    t->item(row, 0)->setData(Qt::UserRole, static_cast<qlonglong>(a.recordIndex));
}

void fillAlerts(QTableWidget* t, const std::vector<Alert>& alerts)
{
    t->setUpdatesEnabled(false);
    t->setRowCount(static_cast<int>(alerts.size()));
    for (size_t i = 0; i < alerts.size(); ++i) setRow(t, static_cast<int>(i), alerts[i]);
    t->setUpdatesEnabled(true);
}

void fillRecent(QTableWidget* t, const AlertManager& m, int n)
{
    std::vector<Alert> recent;
    const auto& h = m.history();
    for (size_t i = h.size(); i > 0 && static_cast<int>(recent.size()) < n; --i) recent.push_back(h[i - 1]);
    fillAlerts(t, recent);
}

} // namespace AlertTableHelper
