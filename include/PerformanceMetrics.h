// PerformanceMetrics.h - Module G: confusion matrix and the four evaluation measures.
// "Positive" class = suspicious (attack).
#pragma once
#include <QtGlobal>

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
