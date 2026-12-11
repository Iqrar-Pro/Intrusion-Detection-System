#include "HoeffdingTree.h"

#include <algorithm>
#include <cmath>

namespace {

double entropy2(double a, double b)
{
    const double t = a + b;
    if (t <= 0.0) return 0.0;
    double h = 0.0;
    if (a > 0.0) h -= (a / t) * std::log2(a / t);
    if (b > 0.0) h -= (b / t) * std::log2(b / t);
    return h;
}

// Estimated fraction of class c with value <= t, using a Gaussian fitted to the values seen.
double gaussianCdf(double n, double mean, double m2, double t)
{
    if (n <= 0.0) return 0.0;
    const double var = n > 1.0 ? m2 / (n - 1.0) : 0.0;
    const double sd = std::sqrt(var);
    if (sd < 1e-12) return mean <= t ? 1.0 : 0.0;
    return 0.5 * (1.0 + std::erf((t - mean) / (sd * 1.4142135623730951)));
}

} // namespace

double HoeffdingTree::hoeffdingBound(double range, double delta, double n)
{
    if (n <= 0.0) return 1.0;
    return std::sqrt((range * range * std::log(1.0 / delta)) / (2.0 * n));
}

void HoeffdingTree::configure(std::vector<FeatureSpec> features, const HoeffdingParams& params)
{
    features_ = std::move(features);
    params_ = params;
    reset();
}

void HoeffdingTree::reset()
{
    instances_ = 0;
    splitLog_.clear();
    splitCount_ = 0;
    splitsPerFeature_.assign(features_.size(), 0);
    root_ = makeNode(0, {{0.0, 0.0}});
    nodeCount_ = 1; leafCount_ = 1; depth_ = 0;
}

std::unique_ptr<HoeffdingTree::Node> HoeffdingTree::makeNode(int depth, const std::array<double, 2>& counts) const
{
    auto node = std::make_unique<Node>();
    node->depth = depth;
    node->counts = counts;
    node->lastCheck = counts[0] + counts[1];
    node->observers.resize(features_.size());
    for (size_t j = 0; j < features_.size(); ++j)
        if (features_[j].nominal)
            node->observers[j].nominal.assign(static_cast<size_t>(std::max(1, features_[j].numCategories)), {{0.0, 0.0}});
    return node;
}

int HoeffdingTree::childIndex(const Node& node, const float* x)
{
    const float v = x[node.attr];
    if (std::isnan(v)) return 0;                       // missing value: first branch
    if (node.nominalSplit) {
        const int idx = static_cast<int>(v);
        return std::max(0, std::min(idx, static_cast<int>(node.children.size()) - 1));
    }
    return static_cast<double>(v) <= node.threshold ? 0 : 1;
}

void HoeffdingTree::train(const float* x, int label)
{
    if (!root_ || (label != 0 && label != 1)) return;

    Node* node = root_.get();
    while (!node->leaf) node = node->children[static_cast<size_t>(childIndex(*node, x))].get();

    node->counts[static_cast<size_t>(label)] += 1.0;
    for (size_t j = 0; j < features_.size(); ++j) {
        const float v = x[j];
        if (std::isnan(v)) continue;
        Observer& o = node->observers[j];
        if (features_[j].nominal) {
            const int idx = std::max(0, std::min(static_cast<int>(v), static_cast<int>(o.nominal.size()) - 1));
            o.nominal[static_cast<size_t>(idx)][static_cast<size_t>(label)] += 1.0;
        } else {
            NumericStats& s = o.numeric;
            const double d = v;
            s.n[label] += 1.0;
            const double delta = d - s.mean[label];
            s.mean[label] += delta / s.n[label];
            s.m2[label] += delta * (d - s.mean[label]);
            s.minV = std::min(s.minV, d);
            s.maxV = std::max(s.maxV, d);
        }
    }
    ++instances_;

    const double n = node->counts[0] + node->counts[1];
    if (n - node->lastCheck >= params_.gracePeriod) {
        node->lastCheck = n;
        if (node->depth < params_.maxDepth && nodeCount_ < params_.maxNodes
            && node->counts[0] > 0.0 && node->counts[1] > 0.0)
            attemptSplit(node);
    }
}

HoeffdingTree::Candidate HoeffdingTree::evaluateNominal(const Node& leaf, int j) const
{
    Candidate c;
    const auto& cats = leaf.observers[static_cast<size_t>(j)].nominal;
    double t0 = 0, t1 = 0;
    int nonEmpty = 0;
    for (const auto& k : cats) { t0 += k[0]; t1 += k[1]; if (k[0] + k[1] > 0) ++nonEmpty; }
    const double total = t0 + t1;
    if (total <= 0 || nonEmpty < 2) return c;
    double after = 0;
    for (const auto& k : cats) after += ((k[0] + k[1]) / total) * entropy2(k[0], k[1]);
    c.attr = j;
    c.merit = entropy2(t0, t1) - after;
    c.dist = cats;
    return c;
}

HoeffdingTree::Candidate HoeffdingTree::evaluateNumeric(const Node& leaf, int j) const
{
    Candidate c;
    const NumericStats& s = leaf.observers[static_cast<size_t>(j)].numeric;
    const double total = s.n[0] + s.n[1];
    if (total <= 0 || !(s.maxV > s.minV)) return c;
    const double pre = entropy2(s.n[0], s.n[1]);

    const int K = 10;                                  // number of candidate thresholds
    double bestMerit = -1;
    for (int k = 1; k <= K; ++k) {
        const double t = s.minV + (s.maxV - s.minV) * k / (K + 1);
        std::array<double, 2> left{{0, 0}}, right{{0, 0}};
        for (int cl = 0; cl < 2; ++cl) {
            const double p = gaussianCdf(s.n[cl], s.mean[cl], s.m2[cl], t);
            left[static_cast<size_t>(cl)] = s.n[cl] * p;
            right[static_cast<size_t>(cl)] = s.n[cl] * (1.0 - p);
        }
        const double wl = left[0] + left[1], wr = right[0] + right[1];
        if (wl <= 0 || wr <= 0) continue;
        const double merit = pre - ((wl / total) * entropy2(left[0], left[1]) + (wr / total) * entropy2(right[0], right[1]));
        if (merit > bestMerit) {
            bestMerit = merit;
            c.attr = j; c.merit = merit; c.threshold = t; c.dist = {left, right};
        }
    }
    return c;
}

void HoeffdingTree::attemptSplit(Node* leaf)
{
    Candidate best;
    best.merit = -1.0;
    double second = 0.0;                               // "do not split" counts as merit 0

    for (size_t j = 0; j < features_.size(); ++j) {
        Candidate c = features_[j].nominal ? evaluateNominal(*leaf, static_cast<int>(j))
                                           : evaluateNumeric(*leaf, static_cast<int>(j));
        if (c.attr < 0) continue;
        if (c.merit > best.merit) {
            if (best.attr >= 0) second = std::max(second, best.merit);
            best = std::move(c);
        } else {
            second = std::max(second, c.merit);
        }
    }
    if (best.attr < 0 || best.merit <= 1e-9) return;

    const double n = leaf->counts[0] + leaf->counts[1];
    const double eps = hoeffdingBound(1.0, params_.delta, n);      // R = log2(2 classes) = 1
    if (!((best.merit - second > eps) || (eps < params_.tau))) return;

    // ---- perform the split
    leaf->leaf = false;
    leaf->attr = best.attr;
    leaf->nominalSplit = features_[static_cast<size_t>(best.attr)].nominal;
    leaf->threshold = best.threshold;
    for (const auto& d : best.dist) leaf->children.push_back(makeNode(leaf->depth + 1, d));
    leaf->observers.clear();
    leaf->observers.shrink_to_fit();

    const int added = static_cast<int>(leaf->children.size());
    nodeCount_ += added;
    leafCount_ += added - 1;
    depth_ = std::max(depth_, leaf->depth + 1);
    ++splitCount_;
    ++splitsPerFeature_[static_cast<size_t>(best.attr)];

    SplitEvent ev;
    ev.instances = instances_;
    ev.feature = features_[static_cast<size_t>(best.attr)].name;
    ev.nominal = leaf->nominalSplit;
    ev.threshold = best.threshold;
    ev.gain = best.merit;
    ev.secondGain = second;
    ev.epsilon = eps;
    ev.depth = leaf->depth;
    splitLog_.push_back(ev);
    if (splitLog_.size() > 500) splitLog_.erase(splitLog_.begin());
}

TreePrediction HoeffdingTree::predict(const float* x) const
{
    TreePrediction p;
    if (!root_ || instances_ == 0) return p;           // untrained: never claim an attack
    p.modelTrained = true;

    const Node* node = root_.get();
    const Node* fallback = node;
    while (!node->leaf) {
        fallback = node;
        node = node->children[static_cast<size_t>(childIndex(*node, x))].get();
    }
    std::array<double, 2> c = node->counts;
    if (c[0] + c[1] <= 0.0) c = fallback->counts;      // empty branch: use parent's knowledge
    p.probSuspicious = (c[1] + 1.0) / (c[0] + c[1] + 2.0);   // Laplace smoothing
    p.label = p.probSuspicious >= 0.5 ? 1 : 0;
    return p;
}
