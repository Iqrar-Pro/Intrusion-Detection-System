#include "Alert.h"

void AlertManager::clear()
{
    heap_ = std::priority_queue<Alert, std::vector<Alert>, AlertRiskOrder>();
    history_.clear();
    reviewed_ = 0;
    for (auto& c : levelCounts_) c = 0;
}

void AlertManager::setThresholds(double critical, double high, double medium)
{
    critical_ = critical; high_ = high; medium_ = medium;
}

AlertLevel AlertManager::levelForScore(double s) const
{
    if (s >= critical_) return AlertLevel::Critical;
    if (s >= high_) return AlertLevel::High;
    if (s >= medium_) return AlertLevel::Medium;
    return AlertLevel::Low;
}

void AlertManager::addAlert(qint64 recordIndex, double risk, const QString& groundTruth)
{
    Alert a;
    a.id = static_cast<quint64>(history_.size()) + 1;
    a.recordIndex = recordIndex;
    a.riskScore = risk;
    a.level = levelForScore(risk);
    a.groundTruth = groundTruth;
    a.raisedAt = QDateTime::currentDateTime();
    history_.push_back(a);
    heap_.push(a);
    ++levelCounts_[static_cast<int>(a.level)];
}

bool AlertManager::reviewHighest(Alert& out)
{
    if (heap_.empty()) return false;
    const Alert top = heap_.top();
    heap_.pop();
    Alert& h = history_[static_cast<size_t>(top.id - 1)];
    if (!h.reviewed) { h.reviewed = true; ++reviewed_; }
    out = h;
    return true;
}

std::vector<Alert> AlertManager::peekTop(int n) const
{
    std::vector<Alert> result;
    auto copy = heap_;                                    // copy so the real heap stays untouched
    while (!copy.empty() && static_cast<int>(result.size()) < n) {
        result.push_back(copy.top());
        copy.pop();
    }
    return result;
}

QString AlertManager::levelName(AlertLevel level)
{
    switch (level) {
    case AlertLevel::Critical: return QStringLiteral("Critical");
    case AlertLevel::High: return QStringLiteral("High");
    case AlertLevel::Medium: return QStringLiteral("Medium");
    default: return QStringLiteral("Low");
    }
}
