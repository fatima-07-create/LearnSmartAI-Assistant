#ifndef LEARNSMART_RECOMMENDER_H
#define LEARNSMART_RECOMMENDER_H

#include <string>
#include <vector>
#include <iomanip>
#include <sstream>
#include "avl_tree.cpp"
#include "graph.cpp"
#include "max_heap.cpp"
#include "performance.cpp"

struct Recommendation {
    std::string topicId;
    std::string topicName;
    std::string reason;          // shown to the student next to the topic
    bool isPrerequisite;         // true if recommended because another topic depends on it
};

// Combines the catalogue (AVL), prerequisite graph, performance bands
// and the revision max-heap into an ordered list of recommendations.
class Recommender {
public:
    Recommender(const Graph& graph, const AVLTree& catalogue);

    // Priority = 100 - average for attempted topics. Unattempted get a fixed 50.
    static double priorityFor(const TopicPerformance& perf);

    // Push one entry per topic into the heap.
    void buildPriorityHeap(const std::vector<TopicPerformance>& perf, MaxHeap& heap) const;

    // Prerequisites of topicId (direct + indirect) that are not yet Good or Strong,
    // in study order. Unattempted prerequisites count as not mastered.
    std::vector<std::string> prerequisitesToStudyFirst(
        const std::string& topicId, const std::vector<TopicPerformance>& perf) const;

    // Up to limit recommendations, highest revision priority first.
    // Prerequisites are placed before the topics that need them.
    // Empty if there are no attempts (UI shows "take your first quiz").
    std::vector<Recommendation> recommend(const std::vector<Attempt>& attempts,
                                          int limit = 5) const;

private:
    const Graph& graph_;
    const AVLTree& catalogue_;

    std::string nameOf(const std::string& id) const;
    std::string joinNames(const std::vector<std::string>& ids) const;
    std::string ownReason(const TopicPerformance& perf) const;
    std::string prerequisiteReason(const TopicPerformance* prereq,
                                   const std::string& dependentId) const;
};

// ---------- implementation ----------

namespace {

const double kUnattemptedPriority = 50.0;

const TopicPerformance* findPerformance(const std::vector<TopicPerformance>& perf,
                                        const std::string& id) {
    for (const TopicPerformance& p : perf) {
        if (p.topicId == id) return &p;
    }
    return nullptr;
}

std::string formatPercent(double value) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(0) << value;
    return os.str();
}

// Strong or Good counts as mastered for prerequisite checks.
bool isMastered(const TopicPerformance* p) {
    return p && p->attempted && (p->band == Band::Strong || p->band == Band::Good);
}

}  // namespace

Recommender::Recommender(const Graph& graph, const AVLTree& catalogue)
    : graph_(graph), catalogue_(catalogue) {}

double Recommender::priorityFor(const TopicPerformance& perf) {
    return perf.attempted ? 100.0 - perf.average : kUnattemptedPriority;
}

void Recommender::buildPriorityHeap(const std::vector<TopicPerformance>& perf,
                                    MaxHeap& heap) const {
    for (const TopicPerformance& p : perf) {
        heap.insert(HeapEntry{p.topicId, priorityFor(p)});
    }
}

std::vector<std::string> Recommender::prerequisitesToStudyFirst(
    const std::string& topicId, const std::vector<TopicPerformance>& perf) const {
    std::vector<std::string> needed;
    for (const std::string& id : graph_.prerequisiteChain(topicId)) {
        if (!isMastered(findPerformance(perf, id))) needed.push_back(id);
    }
    return needed;
}

std::string Recommender::nameOf(const std::string& id) const {
    Topic topic;
    if (catalogue_.search(id, topic)) return topic.name;
    return id;
}

std::string Recommender::joinNames(const std::vector<std::string>& ids) const {
    std::string out;
    for (size_t i = 0; i < ids.size(); ++i) {
        if (i) out += ", ";
        out += nameOf(ids[i]);
    }
    return out;
}

std::string Recommender::ownReason(const TopicPerformance& perf) const {
    if (!perf.attempted) {
        return "You have not attempted this topic yet. Its prerequisites are mastered, "
               "so it is ready to start.";
    }
    std::string reason = "Your latest score is " + formatPercent(perf.latestPercent) +
                         "%, so this topic needs revision.";
    switch (perf.trend) {
        case Trend::Declining:
            reason += " Your score dropped since the last attempt.";
            break;
        case Trend::Improving:
            reason += " Your score is improving, so keep practising.";
            break;
        case Trend::Stable:
            reason += " Your score has not changed since the last attempt.";
            break;
        default:
            break;
    }
    return reason;
}

std::string Recommender::prerequisiteReason(const TopicPerformance* prereq,
                                           const std::string& dependentId) const {
    std::string dependent = nameOf(dependentId);
    if (prereq && prereq->attempted) {
        return "Your latest score is " + formatPercent(prereq->latestPercent) +
               "%, and this topic is a prerequisite for " + dependent + ".";
    }
    return "You have not attempted this topic yet, and it is a prerequisite for " +
           dependent + ".";
}

std::vector<Recommendation> Recommender::recommend(const std::vector<Attempt>& attempts,
                                                  int limit) const {
    std::vector<Recommendation> result;
    if (attempts.empty() || limit <= 0) return result;

    std::vector<std::string> ids;
    for (const Topic& t : catalogue_.inorder()) ids.push_back(t.id);
    std::vector<TopicPerformance> perf = summarizePerformance(attempts, ids);

    MaxHeap heap(static_cast<int>(ids.size()) + 1);
    buildPriorityHeap(perf, heap);

    auto alreadyListed = [&result](const std::string& id) {
        for (const Recommendation& r : result) {
            if (r.topicId == id) return true;
        }
        return false;
    };

    HeapEntry entry;
    while (static_cast<int>(result.size()) < limit && heap.extractMax(entry)) {
        const TopicPerformance* p = findPerformance(perf, entry.topicId);
        if (!p || p->band == Band::Strong || alreadyListed(entry.topicId)) continue;

        // Prerequisites come first, so they are added before this topic.
        std::vector<std::string> blockers = prerequisitesToStudyFirst(entry.topicId, perf);
        for (const std::string& blocker : blockers) {
            if (static_cast<int>(result.size()) >= limit) break;
            if (alreadyListed(blocker)) continue;
            Recommendation r;
            r.topicId = blocker;
            r.topicName = nameOf(blocker);
            r.reason = prerequisiteReason(findPerformance(perf, blocker), entry.topicId);
            r.isPrerequisite = true;
            result.push_back(r);
        }

        if (static_cast<int>(result.size()) >= limit) break;
        Recommendation r;
        r.topicId = entry.topicId;
        r.topicName = nameOf(entry.topicId);
        r.isPrerequisite = false;
        if (blockers.empty()) {
            r.reason = ownReason(*p);
        } else {
            r.reason = "Its prerequisites need work first: " + joinNames(blockers) + ".";
        }
        result.push_back(r);
    }
    return result;
}

#endif  // LEARNSMART_RECOMMENDER_H
