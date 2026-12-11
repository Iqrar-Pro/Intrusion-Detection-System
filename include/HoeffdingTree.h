// HoeffdingTree.h - Module D: our own implementation of the Hoeffding Tree (VFDT)
// for two-class online learning (0 = normal, 1 = suspicious).
//
// How it works (short version):
//  * Every leaf keeps simple statistics about the records that reached it.
//  * After every "grace period" of records, the leaf evaluates every feature with
//    Information Gain.
//  * The Hoeffding bound  e = sqrt( R^2 * ln(1/delta) / (2n) )  tells us how many
//    records are enough to be statistically sure that the best feature really is
//    better than the second best. If (gain1 - gain2 > e) the leaf is split.
#pragma once
#include <array>
#include <limits>
#include <memory>
#include <string>
#include <vector>

struct FeatureSpec {
    std::string name;
    bool nominal = false;
    int numCategories = 0;
};

struct HoeffdingParams {
    double delta = 1e-7;      // confidence of the Hoeffding bound
    double tau = 0.05;        // tie-breaking threshold
    int gracePeriod = 200;    // records between split attempts
    int maxDepth = 20;
    int maxNodes = 20000;     // safety limit for memory
};

struct TreePrediction {
    int label = 0;                 // 0 normal, 1 suspicious
    double probSuspicious = 0.0;   // 0..1
    bool modelTrained = false;
};

struct SplitEvent {
    long long instances = 0;
    std::string feature;
    bool nominal = false;
    double threshold = 0.0;
    double gain = 0.0;
    double secondGain = 0.0;
    double epsilon = 0.0;
    int depth = 0;
};

class HoeffdingTree {
public:
    void configure(std::vector<FeatureSpec> features, const HoeffdingParams& params);
    void reset();                                   // forget everything, keep configuration

    void train(const float* x, int label);          // online learning step
    TreePrediction predict(const float* x) const;   // classification only, no learning

    static double hoeffdingBound(double range, double delta, double n);

    long long instancesSeen() const { return instances_; }
    int nodeCount() const { return nodeCount_; }
    int leafCount() const { return leafCount_; }
    int depth() const { return depth_; }
    int splitCount() const { return splitCount_; }
    const std::vector<SplitEvent>& splitLog() const { return splitLog_; }
    const std::vector<int>& splitsPerFeature() const { return splitsPerFeature_; }
    const std::vector<FeatureSpec>& features() const { return features_; }

private:
    struct NumericStats {
        double n[2] = {0, 0};
        double mean[2] = {0, 0};
        double m2[2] = {0, 0};
        double minV = std::numeric_limits<double>::infinity();
        double maxV = -std::numeric_limits<double>::infinity();
    };
    struct Observer {
        std::vector<std::array<double, 2>> nominal;   // [category][class]
        NumericStats numeric;
    };
    struct Node {
        bool leaf = true;
        int depth = 0;
        std::array<double, 2> counts{{0.0, 0.0}};
        double lastCheck = 0.0;
        std::vector<Observer> observers;               // only while leaf
        int attr = -1;
        bool nominalSplit = false;
        double threshold = 0.0;
        std::vector<std::unique_ptr<Node>> children;
    };
    struct Candidate {
        int attr = -1;
        double merit = 0.0;
        double threshold = 0.0;
        std::vector<std::array<double, 2>> dist;       // class counts per branch
    };

    std::unique_ptr<Node> makeNode(int depth, const std::array<double, 2>& counts) const;
    static int childIndex(const Node& node, const float* x);
    void attemptSplit(Node* leaf);
    Candidate evaluateNominal(const Node& leaf, int j) const;
    Candidate evaluateNumeric(const Node& leaf, int j) const;

    std::vector<FeatureSpec> features_;
    HoeffdingParams params_;
    std::unique_ptr<Node> root_;
    long long instances_ = 0;
    int nodeCount_ = 0, leafCount_ = 0, depth_ = 0, splitCount_ = 0;
    std::vector<SplitEvent> splitLog_;
    std::vector<int> splitsPerFeature_;
};
