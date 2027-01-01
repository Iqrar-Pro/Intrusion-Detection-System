// PerformanceMetrics.h - Module G: confusion matrix and the four evaluation measures.
// "Positive" class = suspicious (attack).
#pragma once
#include <QtGlobal>
#include <array>
#include <algorithm>
#include <cmath>

struct ConfusionMatrix {
    qint64 tp = 0, fp = 0, tn = 0, fn = 0;

    void add(int actual, int predicted)
    {
        if (actual == 1 && predicted == 1) ++tp;
        else if (actual == 0 && predicted == 1) ++fp;
        else if (actual == 0 && predicted == 0) ++tn;
        else if (actual == 1 && predicted == 0) ++fn;
    }
    void clear() { tp = fp = tn = fn = 0; }
    qint64 total() const { return tp + fp + tn + fn; }
    bool hasData() const { return total() > 0; }

    double accuracy() const { return total() ? double(tp + tn) / double(total()) : 0.0; }
    double precision() const { return (tp + fp) ? double(tp) / double(tp + fp) : 0.0; }
    double recall() const { return (tp + fn) ? double(tp) / double(tp + fn) : 0.0; }
    double f1() const
    {
        const double p = precision(), r = recall();
        return (p + r) > 0.0 ? 2.0 * p * r / (p + r) : 0.0;
    }
};

// Online histogram calibrator. It is fitted only on the training partition;
// the held-out test partition is never used to update calibration.
class ProbabilityCalibrator {
public:
    static constexpr int BinCount = 20;

    void clear() { positive_.fill(0); total_.fill(0); }

    void update(double probability, int actual)
    {
        if (!std::isfinite(probability) || (actual != 0 && actual != 1)) return;
        const int bin = binFor(probability);
        ++total_[static_cast<size_t>(bin)];
        if (actual == 1) ++positive_[static_cast<size_t>(bin)];
    }

    double calibrate(double probability) const
    {
        if (!std::isfinite(probability)) return 0.0;
        const int bin = binFor(probability);
        const size_t i = static_cast<size_t>(bin);
        // Avoid unstable estimates when a bin has very few training examples.
        if (total_[i] < 10) return std::clamp(probability, 0.0, 1.0);
        // Laplace smoothing prevents exact zero/one probabilities.
        return (static_cast<double>(positive_[i]) + 1.0) /
               (static_cast<double>(total_[i]) + 2.0);
    }

    qint64 observations() const
    {
        qint64 n = 0;
        for (qint64 value : total_) n += value;
        return n;
    }

private:
    static int binFor(double probability)
    {
        const double p = std::clamp(probability, 0.0, 1.0);
        return std::min(BinCount - 1, static_cast<int>(p * BinCount));
    }

    std::array<qint64, BinCount> positive_{};
    std::array<qint64, BinCount> total_{};
};
