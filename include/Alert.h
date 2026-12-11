// Alert.h - Module E: alerts and the heap-based priority queue.
//
// std::priority_queue is a binary MAX-HEAP stored in an array:
//   push  : add at the end, "sift up"      -> O(log n)
//   top   : the root is the biggest item   -> O(1)
//   pop   : move last to root, "sift down" -> O(log n)
// Our comparison makes the alert with the highest risk score the root.
#pragma once
#include <QDateTime>
#include <QString>
#include <queue>
#include <vector>

enum class AlertLevel { Low = 0, Medium = 1, High = 2, Critical = 3 };

struct Alert {
    quint64 id = 0;
    qint64 recordIndex = 0;
    double riskScore = 0.0;           // 0..100
    AlertLevel level = AlertLevel::Low;
    QString groundTruth;              // label stored in the dataset (for review only)
    QDateTime raisedAt;
    bool reviewed = false;
};

// Max-heap ordering: higher risk first; for equal risk the older alert first.
struct AlertRiskOrder {
    bool operator()(const Alert& a, const Alert& b) const
    {
        if (a.riskScore != b.riskScore) return a.riskScore < b.riskScore;
        return a.id > b.id;
    }
};

class AlertManager {
public:
    void clear();
    void setThresholds(double critical, double high, double medium);
    AlertLevel levelForScore(double score) const;

    void addAlert(qint64 recordIndex, double risk, const QString& groundTruth);
    bool reviewHighest(Alert& out);                       // pop the heap, mark as reviewed
    std::vector<Alert> peekTop(int n) const;              // top-n without removing

    size_t pendingCount() const { return heap_.size(); }
    size_t totalCount() const { return history_.size(); }
    size_t reviewedCount() const { return reviewed_; }
    size_t countAtLevel(AlertLevel l) const { return levelCounts_[static_cast<int>(l)]; }
    const std::vector<Alert>& history() const { return history_; }

    static QString levelName(AlertLevel level);

private:
    std::priority_queue<Alert, std::vector<Alert>, AlertRiskOrder> heap_;
    std::vector<Alert> history_;                          // every alert ever raised (id-1 = index)
    size_t reviewed_ = 0;
    size_t levelCounts_[4] = {0, 0, 0, 0};
    double critical_ = 90.0, high_ = 75.0, medium_ = 60.0;
};
