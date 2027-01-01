
#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct FeatureSpec
{
    std::string name;
    bool nominal = false;
    int numCategories = 0;
};

struct HoeffdingParams
{
    double delta = 1e-5;
    double tau = 0.05;
    int gracePeriod = 100;
    int maxDepth = 20;
    int maxNodes = 20000;
};

struct TreePrediction
{
    int label = 0;
    double probSuspicious = 0.0;
    bool modelTrained = false;
};

struct SplitEvent
{
    long long instances = 0;
    std::string feature;
    bool nominal = false;
    double threshold = 0.0;
    double gain = 0.0;
    double secondGain = 0.0;
    double epsilon = 0.0;
    int depth = 0;
};

class HoeffdingTree
{
public:
    void configure(
        std::vector<FeatureSpec> features,
        const HoeffdingParams& params
    );

    void reset();

    void train(const float* x, int label);

    TreePrediction predict(const float* x) const;

    static double hoeffdingBound(
        double range,
        double delta,
        double n
    );

    long long instancesSeen() const
    {
        return instances_;
    }

    int nodeCount() const
    {
        return nodeCount_;
    }

    int leafCount() const
    {
        return leafCount_;
    }

    int depth() const
    {
        return depth_;
    }

    int splitCount() const
    {
        return splitCount_;
    }

    const std::vector<SplitEvent>& splitLog() const
    {
        return splitLog_;
    }

    const std::vector<int>& splitsPerFeature() const
    {
        return splitsPerFeature_;
    }

    const std::vector<FeatureSpec>& features() const
    {
        return features_;
    }

private:

    struct NumericStats
    {
        double n[2] = {0.0, 0.0};

        double mean[2] = {0.0, 0.0};

        double m2[2] = {0.0, 0.0};

        double minV = std::numeric_limits<double>::infinity();

        double maxV = -std::numeric_limits<double>::infinity();

        // Separate class-aware reservoirs prevent a rare class from disappearing
        // entirely from the bounded numeric sample. Each class reservoir is uniform.
        std::array<std::vector<double>, 2> samples;
        std::array<std::uint64_t, 2> sampleSeen{{0, 0}};
        // Tiny xorshift states avoid the large per-observer memory cost of mt19937.
        std::array<std::uint64_t, 2> samplerState{{0, 0}};
    };

    struct Observer
    {
        std::vector<std::array<double, 2>> nominal;

        NumericStats numeric;
    };

    struct Node
    {
        bool leaf = true;

        int depth = 0;

        std::array<double, 2> counts{{0.0, 0.0}};

        double lastCheck = 0.0;

        double majorityHits = 0.0, bayesHits = 0.0;

        std::vector<Observer> observers;

        int attr = -1;

        bool nominalSplit = false;

        double threshold = 0.0;

        std::vector<std::unique_ptr<Node>> children;
    };

    struct Candidate
    {
        int attr = -1;

        double merit = 0.0;

        double threshold = 0.0;

        std::vector<std::array<double, 2>> dist;
    };

    std::unique_ptr<Node> makeNode(
        int depth,
        const std::array<double, 2>& counts
    ) const;

    static int childIndex(
        const Node& node,
        const float* x
    );

    double bayesProbability(const Node& leaf, const float* x) const;

    void attemptSplit(Node* leaf);

    Candidate evaluateNominal(
        const Node& leaf,
        int j
    ) const;

    Candidate evaluateNumeric(
        const Node& leaf,
        int j
    ) const;

    std::vector<FeatureSpec> features_;

    HoeffdingParams params_;

    std::unique_ptr<Node> root_;

    long long instances_ = 0;

    int nodeCount_ = 0;

    int leafCount_ = 0;

    int depth_ = 0;

    int splitCount_ = 0;

    std::vector<SplitEvent> splitLog_;

    std::vector<int> splitsPerFeature_;
};
