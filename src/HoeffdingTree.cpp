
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

// Compact, deterministic 64-bit generator for reservoir sampling. Rejection
// sampling below removes modulo bias without storing a heavyweight RNG per leaf.
std::uint64_t nextRandom(std::uint64_t& state)
{
    if (state == 0) state = 0x9E3779B97F4A7C15ull;
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    return state * 0x2545F4914F6CDD1Dull;
}

std::uint64_t boundedRandom(std::uint64_t& state, std::uint64_t bound)
{
    const std::uint64_t threshold = (std::uint64_t(0) - bound) % bound;
    for (;;) {
        const std::uint64_t value = nextRandom(state);
        if (value >= threshold) return value % bound;
    }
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

    // Score both leaf predictors on this record before learning it.
    if (node->counts[0] + node->counts[1] > 0.0)
    {
        if ((node->counts[1] >= node->counts[0]) == (label == 1)) node->majorityHits += 1.0;
        if ((bayesProbability(*node, x) >= 0.5) == (label == 1)) node->bayesHits += 1.0;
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

            // Class-aware reservoir sampling: keep a bounded, uniform sample
            // for each class so rare attacks remain represented during split search.
            constexpr size_t MAX_SAMPLES_PER_CLASS = 1024;
            const size_t classIndex = static_cast<size_t>(label);
            auto& sample = stats.samples[classIndex];
            auto& seen = stats.sampleSeen[classIndex];
            auto& randomState = stats.samplerState[classIndex];
            ++seen;
            if (randomState == 0) {
                randomState = 0xC1B3A6D5E7F90123ull
                    ^ (static_cast<std::uint64_t>(j + 1) * 0x9E3779B97F4A7C15ull)
                    ^ (static_cast<std::uint64_t>(node->depth + 1) * 0xBF58476D1CE4E5B9ull)
                    ^ (static_cast<std::uint64_t>(classIndex + 1) * 0x94D049BB133111EBull)
                    ^ (static_cast<std::uint64_t>(instances_ + 1) * 0xD6E8FEB86659FD93ull);
            }
            if (sample.size() < MAX_SAMPLES_PER_CLASS) {
                sample.push_back(d);
            } else {
                const std::uint64_t slot = boundedRandom(randomState, seen);
                if (slot < MAX_SAMPLES_PER_CLASS)
                    sample[static_cast<size_t>(slot)] = d;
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
        || stats.samples[0].size() + stats.samples[1].size() < 2
        || !(stats.maxV > stats.minV))
    {
        return candidate;
    }

    // Merge the two bounded class reservoirs. Each class is sampled uniformly,
    // which protects rare classes and keeps memory bounded per numeric observer.
    std::vector<std::pair<double, int>> sorted;
    sorted.reserve(stats.samples[0].size() + stats.samples[1].size());
    for (int c = 0; c < 2; ++c) {
        for (double value : stats.samples[static_cast<size_t>(c)])
            sorted.emplace_back(value, c);
    }
    if (sorted.size() < 2)
        return candidate;

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const auto& a, const auto& b)
        {
            return a.first < b.first;
        }
    );

    std::array<double, 2> sampledClass{{
        static_cast<double>(stats.samples[0].size()),
        static_cast<double>(stats.samples[1].size())
    }};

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
            const double scale = sampledClass[c] > 0.0
                ? stats.n[c] / sampledClass[c]
                : 0.0;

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

double HoeffdingTree::bayesProbability(const Node& leaf, const float* x) const
{
    const double total = leaf.counts[0] + leaf.counts[1];
    double score[2] = { std::log((leaf.counts[0] + 1.0) / (total + 2.0)),
                        std::log((leaf.counts[1] + 1.0) / (total + 2.0)) };
    for (size_t j = 0; j < features_.size(); ++j)
    {
        if (std::isnan(x[j])) continue;
        const Observer& o = leaf.observers[j];
        if (features_[j].nominal)
        {
            const int k = static_cast<int>(o.nominal.size());
            const int v = std::max(0, std::min(static_cast<int>(x[j]), k - 1));
            double seen[2] = {0.0, 0.0};
            for (const auto& cat : o.nominal) { seen[0] += cat[0]; seen[1] += cat[1]; }
            for (int c = 0; c < 2; ++c)
                score[c] += std::log((o.nominal[static_cast<size_t>(v)][c] + 1.0) / (seen[c] + k));
        }
        else
        {
            const NumericStats& s = o.numeric;
            if (s.n[0] < 2.0 || s.n[1] < 2.0 || !(s.maxV > s.minV)) continue;
            const double range = s.maxV - s.minV;
            for (int c = 0; c < 2; ++c)
            {
                const double var = std::max(s.m2[c] / (s.n[c] - 1.0), range * range * 1e-6);
                const double d = x[j] - s.mean[c];
                score[c] += -0.5 * std::log(var) - d * d / (2.0 * var);
            }
        }
    }
    return 1.0 / (1.0 + std::exp(std::max(-50.0, std::min(50.0, score[0] - score[1]))));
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

    // Adaptive leaf: use Naive Bayes only where it has been more accurate.
    if (node->bayesHits > node->majorityHits)
    {
        prediction.probSuspicious = bayesProbability(*node, x);
        prediction.label = prediction.probSuspicious >= 0.5 ? 1 : 0;
    }

    return prediction;
}
