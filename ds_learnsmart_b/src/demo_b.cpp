// Terminal demo for Member B's structures. Run from the project root:
//   ./bin/demo_b
#include <iostream>
#include "avl_tree.cpp"
#include "bst.cpp"
#include "catalogue_loader.cpp"
#include "graph.cpp"
#include "max_heap.cpp"
#include "performance.cpp"
#include "recommender.cpp"

namespace {
std::string joinNames(const std::vector<std::string>& v) {
    std::string out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) out += ", ";
        out += v[i];
    }
    return out.empty() ? "(none)" : out;
}
}  // namespace

int main() {
    AVLTree catalogue;
    Graph graph;
    LoadReport topics = loadTopicsCsv("data/topics.csv", catalogue);
    LoadReport edges = loadPrerequisitesCsv("data/prerequisites.csv", catalogue, graph);

    std::cout << "== Topic catalogue (AVL Tree) ==\n";
    std::cout << "Loaded " << topics.loaded << " topics, tree height " << catalogue.height() << "\n";
    for (const Topic& t : catalogue.inorder()) {
        std::cout << "  " << t.id << " - " << t.name << " (" << t.difficulty << ")\n";
    }
    for (const std::string& w : topics.warnings) std::cout << "  warning: " << w << "\n";

    std::cout << "\n== Prerequisite graph ==\n";
    std::cout << "Loaded " << edges.loaded << " prerequisite links\n";
    std::cout << graph.adjacencyListText();
    std::cout << "Study order before AVL Trees: "
              << joinNames(graph.prerequisiteChain("avl_trees")) << "\n";
    std::cout << "BFS from arrays: " << joinNames(graph.bfs("arrays")) << "\n";
    std::cout << "DFS from arrays: " << joinNames(graph.dfs("arrays")) << "\n";
    for (const std::string& w : edges.warnings) std::cout << "  warning: " << w << "\n";

    std::vector<Attempt> attempts = {
        {1, "arrays", 9, 10, "2026-11-01"},
        {2, "linked_lists", 35, 100, "2026-11-03"},
        {3, "binary_search_trees", 85, 100, "2026-11-05"},
        {4, "avl_trees", 30, 100, "2026-11-08"},
        {5, "stacks", 20, 100, "2026-11-10"},
    };

    BST index;
    indexAttempts(attempts, index);
    std::cout << "\n== Score index (BST) ==\n";
    std::cout << "Attempts scoring 30% to 60%: ";
    for (const ScoreRecord& r : index.rangeQuery(30, 60)) {
        std::cout << r.topicId << " (" << r.percent << "%)  ";
    }
    std::cout << "\nTree height: " << index.height() << "\n";

    std::vector<std::string> ids;
    for (const Topic& t : catalogue.inorder()) ids.push_back(t.id);
    std::vector<TopicPerformance> perf = summarizePerformance(attempts, ids);

    std::cout << "\n== Performance ==\n";
    for (const TopicPerformance& p : perf) {
        std::cout << "  " << p.topicId << ": " << bandName(p.band);
        if (p.attempted) std::cout << ", average " << p.average << "%";
        std::cout << ", trend: " << trendName(p.trend) << "\n";
    }

    Recommender recommender(graph, catalogue);
    MaxHeap heap(static_cast<int>(ids.size()));
    recommender.buildPriorityHeap(perf, heap);
    HeapEntry top;
    if (heap.peekMax(top)) {
        std::cout << "\n== Revision priority (Max Heap) ==\n";
        std::cout << "Highest priority: " << top.topicId << " (" << top.priority << ")\n";
    }

    std::cout << "\n== Recommendations ==\n";
    for (const Recommendation& r : recommender.recommend(attempts, 5)) {
        std::cout << "  " << r.topicName << (r.isPrerequisite ? " [prerequisite]" : "") << "\n";
        std::cout << "      " << r.reason << "\n";
    }
    return 0;
}
