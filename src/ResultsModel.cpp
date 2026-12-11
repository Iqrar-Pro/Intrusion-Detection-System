#include "ResultsModel.h"
#include "Theme.h"

#include <QLocale>

// ============================ DetectionTableModel ============================
DetectionTableModel::DetectionTableModel(const DetectionEngine* engine, QObject* parent)
    : QAbstractTableModel(parent), engine_(engine) {}

static QString resultText(const Detection& d)
{
    if (d.actual < 0) return QStringLiteral("Unlabeled");
    if (d.actual == 1 && d.predicted == 1) return QStringLiteral("Correct (attack caught)");
    if (d.actual == 0 && d.predicted == 0) return QStringLiteral("Correct (normal)");
    if (d.actual == 1) return QStringLiteral("Missed attack");
    return QStringLiteral("False alarm");
}

QVariant DetectionTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= shown_) return {};
    const Detection& d = detectionAt(index.row());
    const int col = index.column();

    if (role == Qt::DisplayRole || role == Qt::UserRole) {
        const bool sort = (role == Qt::UserRole);
        switch (col) {
        case 0: return sort ? QVariant(static_cast<qlonglong>(d.recordIndex)) : QVariant(static_cast<qlonglong>(d.recordIndex) + 1);
        case 1: return engine_->dataset() ? engine_->dataset()->labelName(d.recordIndex) : QString();
        case 2: return d.predicted ? QStringLiteral("Suspicious") : QStringLiteral("Normal");
        case 3: return sort ? QVariant(static_cast<double>(d.risk)) : QVariant(QString::number(static_cast<double>(d.risk), 'f', 1));
        case 4: return d.level < 0 ? (sort ? QVariant(-1) : QVariant(QStringLiteral("-")))
                                   : (sort ? QVariant(static_cast<int>(d.level))
                                           : QVariant(AlertManager::levelName(static_cast<AlertLevel>(d.level))));
        case 5: return resultText(d);
        }
    } else if (role == Qt::ForegroundRole) {
        if (col == 2) return d.predicted ? Theme::Danger : Theme::Success;
        if (col == 4 && d.level >= 0) return Theme::levelColor(static_cast<AlertLevel>(d.level));
        if (col == 5 && d.actual >= 0) return (d.actual == d.predicted) ? Theme::Success : Theme::Warning;
    } else if (role == Qt::TextAlignmentRole) {
        if (col == 0 || col == 3 || col == 4) return int(Qt::AlignCenter);
    }
    return {};
}

QVariant DetectionTableModel::headerData(int section, Qt::Orientation o, int role) const
{
    static const QStringList h = { "Record #", "Ground Truth", "Predicted", "Risk Score", "Priority", "Result" };
    if (o == Qt::Horizontal && role == Qt::DisplayRole && section < h.size()) return h[section];
    return {};
}

void DetectionTableModel::refresh()
{
    const int target = static_cast<int>(engine_->detections().size());
    if (target < shown_) { beginResetModel(); shown_ = target; endResetModel(); }
    else if (target > shown_) { beginInsertRows(QModelIndex(), shown_, target - 1); shown_ = target; endInsertRows(); }
}

void DetectionTableModel::reset() { beginResetModel(); shown_ = 0; endResetModel(); }

DetectionFilterProxy::DetectionFilterProxy(QObject* parent) : QSortFilterProxyModel(parent)
{
    setSortRole(Qt::UserRole);
}

bool DetectionFilterProxy::filterAcceptsRow(int row, const QModelIndex&) const
{
    auto* m = qobject_cast<DetectionTableModel*>(sourceModel());
    if (!m) return true;
    const Detection& d = m->detectionAt(row);
    switch (mode_) {
    case Suspicious: if (d.predicted != 1) return false; break;
    case Normal: if (d.predicted != 0) return false; break;
    case Critical: if (d.level != 3) return false; break;
    case High: if (d.level != 2) return false; break;
    case Medium: if (d.level != 1) return false; break;
    case Low: if (d.level != 0) return false; break;
    case Misclassified: if (d.actual < 0 || d.actual == d.predicted) return false; break;
    default: break;
    }
    if (text_.isEmpty()) return true;
    for (int c = 0; c < 6; ++c)
        if (m->data(m->index(row, c), Qt::DisplayRole).toString().contains(text_, Qt::CaseInsensitive)) return true;
    return false;
}

// ============================== AlertTableModel ===============================
AlertTableModel::AlertTableModel(const DetectionEngine* engine, QObject* parent)
    : QAbstractTableModel(parent), engine_(engine) {}

QVariant AlertTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= shown_) return {};
    const Alert& a = alertAt(index.row());
    const int col = index.column();

    if (role == Qt::DisplayRole || role == Qt::UserRole) {
        const bool sort = (role == Qt::UserRole);
        switch (col) {
        case 0: return static_cast<qulonglong>(a.id);
        case 1: return static_cast<qlonglong>(a.recordIndex + 1);
        case 2: return sort ? QVariant(a.riskScore) : QVariant(QString::number(a.riskScore, 'f', 1));
        case 3: return sort ? QVariant(static_cast<int>(a.level)) : QVariant(AlertManager::levelName(a.level));
        case 4: return a.groundTruth;
        case 5: return a.reviewed ? QStringLiteral("Reviewed") : QStringLiteral("Pending");
        case 6: return sort ? QVariant(a.raisedAt) : QVariant(a.raisedAt.toString("HH:mm:ss.zzz"));
        }
    } else if (role == Qt::ForegroundRole) {
        if (col == 3) return Theme::levelColor(a.level);
        if (col == 5) return a.reviewed ? Theme::Success : Theme::Warning;
    } else if (role == Qt::TextAlignmentRole) {
        if (col <= 3 || col == 5) return int(Qt::AlignCenter);
    }
    return {};
}

QVariant AlertTableModel::headerData(int section, Qt::Orientation o, int role) const
{
    static const QStringList h = { "Alert ID", "Record #", "Risk Score", "Priority", "Ground Truth", "Status", "Raised At" };
    if (o == Qt::Horizontal && role == Qt::DisplayRole && section < h.size()) return h[section];
    return {};
}

void AlertTableModel::refresh()
{
    const int target = static_cast<int>(engine_->alerts().totalCount());
    if (target < shown_) { beginResetModel(); shown_ = target; endResetModel(); }
    else if (target > shown_) { beginInsertRows(QModelIndex(), shown_, target - 1); shown_ = target; endInsertRows(); }
    else if (shown_ > 0) emit dataChanged(index(0, 5), index(shown_ - 1, 5));   // review status may have changed
}

void AlertTableModel::reset() { beginResetModel(); shown_ = 0; endResetModel(); }

AlertFilterProxy::AlertFilterProxy(QObject* parent) : QSortFilterProxyModel(parent) { setSortRole(Qt::UserRole); }

bool AlertFilterProxy::filterAcceptsRow(int row, const QModelIndex&) const
{
    auto* m = qobject_cast<AlertTableModel*>(sourceModel());
    if (!m) return true;
    if (level_ >= 0 && static_cast<int>(m->alertAt(row).level) != level_) return false;
    if (text_.isEmpty()) return true;
    for (int c = 0; c < 6; ++c)
        if (m->data(m->index(row, c), Qt::DisplayRole).toString().contains(text_, Qt::CaseInsensitive)) return true;
    return false;
}
