
#pragma once

#include <QDateTime>
#include <QString>

#include <queue>
#include <vector>
#include <cstddef>
#include <algorithm>
#include <cmath>

enum class AlertLevel
{
    Low = 0,
    Medium = 1,
    High = 2,
    Critical = 3
};

struct Alert
{
    quint64 id = 0;
    qint64 recordIndex = 0;

    double riskScore = 0.0;

    AlertLevel level = AlertLevel::Low;

    QString groundTruth;

    QDateTime raisedAt;

    bool reviewed = false;
};

struct AlertRiskOrder
{
    bool operator()(const Alert& a, const Alert& b) const
    {
        if (a.riskScore != b.riskScore)
            return a.riskScore < b.riskScore;

        return a.id > b.id;
    }
};

class AlertManager
{
public:

    void clear()
    {
        heap_ = decltype(heap_){};

        history_.clear();

        reviewed_ = 0;

        for (auto& count : levelCounts_)
            count = 0;
    }

    void setThresholds(
        double critical,
        double high,
        double medium)
    {
        if (!std::isfinite(critical) ||
            !std::isfinite(high) ||
            !std::isfinite(medium))
            return;

        if (critical < high ||
            high < medium ||
            medium < 0.0 ||
            critical > 100.0)
            return;

        critical_ = critical;
        high_ = high;
        medium_ = medium;
    }

    AlertLevel levelForScore(double score) const
    {
        if (!std::isfinite(score))
            return AlertLevel::Low;

        score = std::clamp(score, 0.0, 100.0);

        if (score >= critical_)
            return AlertLevel::Critical;

        if (score >= high_)
            return AlertLevel::High;

        if (score >= medium_)
            return AlertLevel::Medium;

        return AlertLevel::Low;
    }

    bool addAlert(
        qint64 recordIndex,
        double risk,
        const QString& groundTruth)
    {
        if (recordIndex < 0 ||
            !std::isfinite(risk))
            return false;

        risk = std::clamp(risk, 0.0, 100.0);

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

        return true;
    }

    bool reviewHighest(Alert& out)
    {
        while (!heap_.empty())
        {
            const Alert top = heap_.top();

            heap_.pop();

            if (top.id == 0 ||
                top.id > history_.size())
                continue;

            Alert& h =
                history_[static_cast<size_t>(top.id - 1)];

            if (h.reviewed)
                continue;

            h.reviewed = true;

            ++reviewed_;

            out = h;

            return true;
        }

        return false;
    }

    std::vector<Alert> peekTop(int n) const
    {
        std::vector<Alert> result;

        if (n <= 0)
            return result;

        auto copy = heap_;

        while (!copy.empty() &&
               static_cast<int>(result.size()) < n)
        {
            const Alert top = copy.top();

            copy.pop();

            if (top.id == 0 ||
                top.id > history_.size())
                continue;

            const Alert& original =
                history_[static_cast<size_t>(top.id - 1)];

            if (!original.reviewed)
                result.push_back(original);
        }

        return result;
    }

    // Level on top of the heap, or -1 when nothing awaits review.
    int highestPendingLevel() const
    {
        return heap_.empty() ? -1 : static_cast<int>(heap_.top().level);
    }

    size_t pendingCount() const
    {
        return heap_.size();
    }

    size_t totalCount() const
    {
        return history_.size();
    }

    size_t reviewedCount() const
    {
        return reviewed_;
    }

    size_t countAtLevel(AlertLevel level) const
    {
        const int index = static_cast<int>(level);

        if (index < 0 || index >= 4)
            return 0;

        return levelCounts_[index];
    }

    size_t pendingAtLevel(AlertLevel level) const
    {
        size_t count = 0;

        for (const Alert& a : history_)
        {
            if (!a.reviewed && a.level == level)
                ++count;
        }

        return count;
    }

    const std::vector<Alert>& history() const
    {
        return history_;
    }

    static QString levelName(AlertLevel level)
    {
        switch (level)
        {
        case AlertLevel::Critical:
            return QStringLiteral("Critical");

        case AlertLevel::High:
            return QStringLiteral("High");

        case AlertLevel::Medium:
            return QStringLiteral("Medium");

        default:
            return QStringLiteral("Low");
        }
    }

private:

    std::priority_queue<
        Alert,
        std::vector<Alert>,
        AlertRiskOrder
    > heap_;

    std::vector<Alert> history_;

    size_t reviewed_ = 0;

    size_t levelCounts_[4] = {0, 0, 0, 0};

    double critical_ = 90.0;

    double high_ = 75.0;

    double medium_ = 60.0;
};
