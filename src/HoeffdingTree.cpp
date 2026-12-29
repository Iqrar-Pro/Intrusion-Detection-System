
#include "HoeffdingTree.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{

double entropy2(double a, double b)
{
    const double total = a + b;

    if (total <= 0.0)
        return 0.0;

    double result = 0.0;

    if (a > 0.0)
    {
        const double p = a / total;
        result -= p * std::log2(p);
    }

    if (b > 0.0)
    {
        const double p = b / total;
        result -= p * std::log2(p);
    }

    return result;
}

} // namespace

double HoeffdingTree::hoeffdingBound(
    double range,
    double delta,
    double n)
{
    if (n <= 0.0)
        return 1.0;

    if (delta <= 0.0 || delta >= 1.0)
        delta = 0.05;

    return std::sqrt(
        (range * range * std::log(1.0 / delta)) / (2.0 * n)
    );
}

void HoeffdingTree::configure(
    std::vector<FeatureSpec> features,
    const HoeffdingParams& params)
{
    features_ = std::move(features);

    params_ = params;

    if (params_.gracePeriod < 1)
        params_.gracePeriod = 1;

    if (params_.maxDepth < 1)
        params_.maxDepth = 1;

    if (params_.maxNodes < 3)
        params_.maxNodes = 3;

    if (params_.delta <= 0.0 || params_.delta >= 1.0)
        params_.delta = 0.05;

    if (params_.tau <= 0.0)
        params_.tau = 0.05;

    reset();
}

void HoeffdingTree::reset()
{
    instances_ = 0;

    splitLog_.clear();

    splitCount_ = 0;

    splitsPerFeature_.assign(features_.size(), 0);

    root_ = makeNode(0, {{0.0, 0.0}});

    nodeCount_ = 1;

    leafCount_ = 1;

    depth_ = 0;
}

std::unique_ptr<HoeffdingTree::Node>
HoeffdingTree::makeNode(
    int depth,
    const std::array<double, 2>& counts) const
{
    auto node = std::make_unique<Node>();

    node->depth = depth;

    node->counts = counts;

    node->lastCheck = counts[0] + counts[1];

    node->observers.resize(features_.size());

    for (size_t j = 0; j < features_.size(); ++j)
    {
        if (features_[j].nominal)
        {
            const int categories =
                std::max(1, features_[j].numCategories);

            node->observers[j].nominal.assign(
                static_cast<size_t>(categories),
                {{0.0, 0.0}}
            );
        }
    }

    return node;
}

int HoeffdingTree::childIndex(
    const Node& node,
    const float* x)
{
    const float value = x[node.attr];

    if (std::isnan(value))
        return 0;

    if (node.nominalSplit)
    {
        const int index = static_cast<int>(value);

        return std::max(
            0,
            std::min(
                index,
                static_cast<int>(node.children.size()) - 1
            )
        );
    }

    return static_cast<double>(value) <= node.threshold ? 0 : 1;
}

void HoeffdingTree::train(const float* x, int label)
{
    if (!root_ || !x)
        return;

    if (label != 0 && label != 1)
        return;

    if (features_.empty())
        return;

    Node* node = root_.get();

    // Find the leaf where this record belongs.
    while (!node->leaf)
    {
        const int index = childIndex(*node, x);

        node = node->children[
            static_cast<size_t>(index)
        ].get();
    }

    // Update class counts.
    node->counts[static_cast<size_t>(label)] += 1.0;

    // Update feature observers.
    for (size_t j = 0; j < features_.size(); ++j)
    {
        const float value = x[j];

        if (std::isnan(value))
            continue;

        Observer& observer = node->observers[j];

        if (features_[j].nominal)
        {
            if (observer.nominal.empty())
                continue;

            const int index = std::max(
                0,
                std::min(
                    static_cast<int>(value),
                    static_cast<int>(observer.nominal.size()) - 1
                )
            );

            observer.nominal[
                static_cast<size_t>(index)
            ][static_cast<size_t>(label)] += 1.0;
        }
        else
        {
            NumericStats& stats = observer.numeric;

            const double d = static_cast<double>(value);

            stats.n[label] += 1.0;

            const double delta = d - stats.mean[label];

            stats.mean[label] += delta / stats.n[label];

            stats.m2[label] +=
                delta * (d - stats.mean[label]);

            stats.minV = std::min(stats.minV, d);

            stats.maxV = std::max(stats.maxV, d);

            // Keep a bounded sample for numeric split evaluation.
            constexpr size_t MAX_SAMPLES = 4096;

            if (stats.samples.size() < MAX_SAMPLES)
            {
                stats.samples.emplace_back(d, label);
            }
            else
            {
                const unsigned long long seen =
                    static_cast<unsigned long long>(
                        stats.n[0] + stats.n[1]
                    );

                unsigned long long hash =
                    seen + 0x9e3779b97f4a7c15ull;

                hash = (hash ^ (hash >> 30))
                       * 0xbf58476d1ce4e5b9ull;

                hash = (hash ^ (hash >> 27))
                       * 0x94d049bb133111ebull;

                hash ^= (hash >> 31);

                const unsigned long long slot = hash % seen;

                if (slot < MAX_SAMPLES)
                {
                    stats.samples[
                        static_cast<size_t>(slot)
                    ] = {d, label};
                }
            }
        }
    }

    ++instances_;

    const double total =
        node->counts[0] + node->counts[1];

    // Check for a possible split after each grace period.
    if (total - node->lastCheck >= params_.gracePeriod)
    {
        node->lastCheck = total;

        if (node->depth < params_.maxDepth
            && nodeCount_ < params_.maxNodes
            && node->counts[0] > 0.0
            && node->counts[1] > 0.0)
        {
            attemptSplit(node);
        }
    }
}

HoeffdingTree::Candidate
HoeffdingTree::evaluateNominal(
    const Node& leaf,
    int j) const
{
    Candidate candidate;

    const auto& categories =
        leaf.observers[static_cast<size_t>(j)].nominal;

    if (categories.size() < 2)
        return candidate;

    double totalNormal = 0.0;

    double totalThreat = 0.0;

    int nonEmpty = 0;

    for (const auto& category : categories)
    {
        totalNormal += category[0];

        totalThreat += category[1];

        if (category[0] + category[1] > 0.0)
            ++nonEmpty;
    }

    const double total = totalNormal + totalThreat;

    if (total <= 0.0 || nonEmpty < 2)
        return candidate;

    double afterSplit = 0.0;

    for (const auto& category : categories)
    {
        const double branchTotal =
            category[0] + category[1];

        if (branchTotal <= 0.0)
            continue;

        afterSplit +=
            (branchTotal / total)
            * entropy2(category[0], category[1]);
    }

    candidate.attr = j;

    candidate.merit =
        entropy2(totalNormal, totalThreat) - afterSplit;

    candidate.dist = categories;

    return candidate;
}

HoeffdingTree::Candidate
HoeffdingTree::evaluateNumeric(
    const Node& leaf,
    int j) const
{
    Candidate candidate;

    const NumericStats& stats =
        leaf.observers[static_cast<size_t>(j)].numeric;

    const double total =
        stats.n[0] + stats.n[1];

    if (total < 2.0
        || stats.samples.size() < 2
        || !(stats.maxV > stats.minV))
    {
        return candidate;
    }

    // Sort observed values.
    std::vector<std::pair<double, int>> sorted =
        stats.samples;

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const auto& a, const auto& b)
        {
            return a.first < b.first;
        }
    );

    // Count sampled observations for each class.
    std::array<double, 2> sampledClass{{0.0, 0.0}};

    for (const auto& sample : sorted)
    {
        sampledClass[
            static_cast<size_t>(sample.second)
        ] += 1.0;
    }

    // If a class is absent from the sample, its distribution
    // cannot be estimated reliably.
    for (int c = 0; c < 2; ++c)
    {
        if (stats.n[c] > 0.0 && sampledClass[c] <= 0.0)
            return candidate;
    }

    std::array<double, 2> left{{0.0, 0.0}};

    std::array<double, 2> right = sampledClass;

    const double preSplitEntropy =
        entropy2(stats.n[0], stats.n[1]);

    double bestMerit = -1.0;

    for (size_t i = 0; i + 1 < sorted.size(); ++i)
    {
        const int label = sorted[i].second;

        left[static_cast<size_t>(label)] += 1.0;

        right[static_cast<size_t>(label)] -= 1.0;

        // Equal adjacent values cannot form a useful threshold.
        if (sorted[i].first == sorted[i + 1].first)
            continue;

        std::array<double, 2> weightedLeft{{0.0, 0.0}};

        std::array<double, 2> weightedRight{{0.0, 0.0}};

        // Scale sampled class counts to the full observed class counts.
        for (int c = 0; c < 2; ++c)
        {
            const double scale =
                stats.n[c] / sampledClass[c];

            weightedLeft[c] = left[c] * scale;

            weightedRight[c] = right[c] * scale;
        }

        const double leftTotal =
            weightedLeft[0] + weightedLeft[1];

        const double rightTotal =
            weightedRight[0] + weightedRight[1];

        if (leftTotal <= 0.0 || rightTotal <= 0.0)
            continue;

        const double afterSplit =
            (leftTotal / total)
                * entropy2(weightedLeft[0], weightedLeft[1])
            +
            (rightTotal / total)
                * entropy2(weightedRight[0], weightedRight[1]);

        const double merit =
            preSplitEntropy - afterSplit;

        if (merit > bestMerit)
        {
            bestMerit = merit;

            candidate.attr = j;

            candidate.merit = merit;

            candidate.threshold =
                sorted[i].first
                + (sorted[i + 1].first - sorted[i].first) * 0.5;

            candidate.dist = {
                weightedLeft,
                weightedRight
            };
        }
    }

    return candidate;
}

void HoeffdingTree::attemptSplit(Node* leaf)
{
    if (!leaf || !leaf->leaf)
        return;

    Candidate best;

    best.merit = -1.0;

    double secondBest = 0.0;

    // Evaluate all available features.
    for (size_t j = 0; j < features_.size(); ++j)
    {
        Candidate current =
            features_[j].nominal
                ? evaluateNominal(*leaf, static_cast<int>(j))
                : evaluateNumeric(*leaf, static_cast<int>(j));

        if (current.attr < 0)
            continue;

        if (current.merit > best.merit)
        {
            if (best.attr >= 0)
                secondBest = std::max(secondBest, best.merit);

            best = std::move(current);
        }
        else
        {
            secondBest =
                std::max(secondBest, current.merit);
        }
    }

    if (best.attr < 0 || best.merit <= 1e-9)
        return;

    const double n =
        leaf->counts[0] + leaf->counts[1];

    const double epsilon =
        hoeffdingBound(1.0, params_.delta, n);

    // Standard Hoeffding decision rule:
    // split if the best feature is statistically better,
    // or if the tie threshold has been reached.
    const bool shouldSplit =
        (best.merit - secondBest > epsilon)
        || (epsilon < params_.tau);

    if (!shouldSplit)
        return;

    if (best.dist.size() < 2)
        return;

    const int childCount =
        static_cast<int>(best.dist.size());

    if (nodeCount_ + childCount > params_.maxNodes)
        return;

    // Create the split.
    leaf->leaf = false;

    leaf->attr = best.attr;

    leaf->nominalSplit =
        features_[static_cast<size_t>(best.attr)].nominal;

    leaf->threshold = best.threshold;

    for (const auto& distribution : best.dist)
    {
        leaf->children.push_back(
            makeNode(leaf->depth + 1, distribution)
        );
    }

    // Free leaf-only observers.
    leaf->observers.clear();

    leaf->observers.shrink_to_fit();

    nodeCount_ += childCount;

    leafCount_ += childCount - 1;

    depth_ = std::max(depth_, leaf->depth + 1);

    ++splitCount_;

    ++splitsPerFeature_[
        static_cast<size_t>(best.attr)
    ];

    // Save split information for analytics.
    SplitEvent event;

    event.instances = instances_;

    event.feature =
        features_[static_cast<size_t>(best.attr)].name;

    event.nominal = leaf->nominalSplit;

    event.threshold = best.threshold;

    event.gain = best.merit;

    event.secondGain = secondBest;

    event.epsilon = epsilon;

    event.depth = leaf->depth;

    splitLog_.push_back(event);

    if (splitLog_.size() > 500)
        splitLog_.erase(splitLog_.begin());
}

TreePrediction HoeffdingTree::predict(const float* x) const
{
    TreePrediction prediction;

    if (!root_ || !x || instances_ == 0)
        return prediction;

    prediction.modelTrained = true;

    const Node* node = root_.get();

    const Node* fallback = node;

    // Traverse the tree to reach the correct leaf.
    while (!node->leaf)
    {
        fallback = node;

        const int index = childIndex(*node, x);

        node = node->children[
            static_cast<size_t>(index)
        ].get();
    }

    std::array<double, 2> counts = node->counts;

    // If a branch has no training examples, use parent counts.
    if (counts[0] + counts[1] <= 0.0)
        counts = fallback->counts;

    const double total = counts[0] + counts[1];

    if (total <= 0.0)
        return prediction;

    // Laplace smoothing.
    prediction.probSuspicious =
        (counts[1] + 1.0) / (total + 2.0);

    prediction.label =
        prediction.probSuspicious >= 0.5 ? 1 : 0;

    return prediction;
}
