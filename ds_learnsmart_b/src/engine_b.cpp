// Command-line JSON bridge for Member B's C++ engine.
// Supports single-shot commands (`./bin/engine_b <COMMAND> [args...]`)
// as well as interactive line-by-line JSON protocol on stdin.
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include "avl_tree.cpp"
#include "bst.cpp"
#include "catalogue_loader.cpp"
#include "graph.cpp"
#include "max_heap.cpp"
#include "performance.cpp"
#include "recommender.cpp"

namespace {

std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

// Parse CSV line handling quoted fields with commas
std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> cols;
    std::string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cur += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                cur += c;
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                cols.push_back(cur);
                cur.clear();
            } else if (c != '\r' && c != '\n') {
                cur += c;
            }
        }
    }
    cols.push_back(cur);
    return cols;
}

std::vector<Attempt> loadStudentAttempts(const std::string& path, const std::string& studentId) {
    std::vector<Attempt> out;
    std::ifstream in(path);
    if (!in) return out;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto cols = parseCsvLine(line);
        if (first) {
            first = false;
            if (!cols.empty() && cols[0] == "attempt_id") continue;
        }
        if (cols.size() < 6) continue;
        if (!studentId.empty() && cols[1] != studentId) continue;
        try {
            Attempt a;
            a.attemptId = std::stoi(cols[0]);
            a.topicId = cols[2];
            a.score = std::stoi(cols[3]);
            a.totalMarks = std::stoi(cols[4]);
            a.date = cols[5];
            out.push_back(a);
        } catch (...) {
            // skip malformed row
        }
    }
    return out;
}

std::vector<char> splitChars(const std::string& csvChars) {
    std::vector<char> out;
    std::stringstream ss(csvChars);
    std::string item;
    while (std::getline(ss, item, ',')) {
        for (char c : item) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                out.push_back(c);
                break;
            }
        }
    }
    return out;
}

std::vector<std::string> splitStrings(const std::string& csv) {
    std::vector<std::string> out;
    std::stringstream ss(csv);
    std::string item;
    while (std::getline(ss, item, ',')) {
        std::string t = trim(item);
        if (!t.empty()) out.push_back(t);
    }
    return out;
}

void printError(const std::string& msg) {
    std::cout << "{\"ok\":false,\"error\":\"" << jsonEscape(msg) << "\"}\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printError("Usage: engine_b <COMMAND> [args...]");
        return 1;
    }

    std::string cmd = argv[1];

    AVLTree catalogue;
    Graph graph;
    LoadReport topicRep = loadTopicsCsv("data/topics.csv", catalogue);
    LoadReport edgeRep = loadPrerequisitesCsv("data/prerequisites.csv", catalogue, graph);

    std::vector<std::string> allTopicIds;
    for (const Topic& t : catalogue.inorder()) {
        allTopicIds.push_back(t.id);
    }

    if (cmd == "PING") {
        std::cout << "{\"ok\":true,\"engine\":\"learnsmart_member_b\",\"topics_loaded\":"
                  << topicRep.loaded << ",\"edges_loaded\":" << edgeRep.loaded << "}\n";
        return 0;
    }

    if (cmd == "GET_TOPICS") {
        std::cout << "{\"ok\":true,\"height\":" << catalogue.height()
                  << ",\"size\":" << catalogue.size() << ",\"topics\":[";
        auto list = catalogue.inorder();
        for (size_t i = 0; i < list.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "{\"topic_id\":\"" << jsonEscape(list[i].id)
                      << "\",\"topic_name\":\"" << jsonEscape(list[i].name)
                      << "\",\"difficulty\":\"" << jsonEscape(list[i].difficulty)
                      << "\",\"short_description\":\"" << jsonEscape(list[i].description)
                      << "\",\"balance_factor\":" << catalogue.balanceFactor(list[i].id) << "}";
        }
        std::cout << "]}\n";
        return 0;
    }

    if (cmd == "GET_PERFORMANCE") {
        std::string studentId = argc >= 3 ? argv[2] : "";
        auto attempts = loadStudentAttempts("data/quiz_results.csv", studentId);
        auto perf = summarizePerformance(attempts, allTopicIds);

        long long totalObtained = 0;
        long long totalMax = 0;
        for (const auto& a : attempts) {
            totalObtained += a.score;
            totalMax += a.totalMarks;
        }
        double overallAvg = totalMax > 0 ? (100.0 * totalObtained / totalMax) : 0.0;

        std::cout << "{\"ok\":true,\"student_id\":\"" << jsonEscape(studentId)
                  << "\",\"quiz_count\":" << attempts.size()
                  << ",\"overall_average\":" << overallAvg
                  << ",\"topics\":[";
        for (size_t i = 0; i < perf.size(); ++i) {
            if (i) std::cout << ",";
            Topic t;
            catalogue.search(perf[i].topicId, t);
            std::cout << "{\"topic_id\":\"" << jsonEscape(perf[i].topicId)
                      << "\",\"topic_name\":\"" << jsonEscape(t.name)
                      << "\",\"attempted\":" << (perf[i].attempted ? "true" : "false")
                      << ",\"attempt_count\":" << perf[i].attemptCount
                      << ",\"average\":" << perf[i].average
                      << ",\"latest_percent\":" << perf[i].latestPercent
                      << ",\"band\":\"" << jsonEscape(bandName(perf[i].band))
                      << "\",\"trend\":\"" << jsonEscape(trendName(perf[i].trend)) << "\"}";
        }
        std::cout << "],\"attempts\":[";
        for (size_t i = 0; i < attempts.size(); ++i) {
            if (i) std::cout << ",";
            double pct = attempts[i].totalMarks > 0
                             ? (100.0 * attempts[i].score / attempts[i].totalMarks)
                             : 0.0;
            std::cout << "{\"attempt_id\":" << attempts[i].attemptId
                      << ",\"topic_id\":\"" << jsonEscape(attempts[i].topicId)
                      << "\",\"score\":" << attempts[i].score
                      << ",\"total_marks\":" << attempts[i].totalMarks
                      << ",\"percent\":" << pct
                      << ",\"date\":\"" << jsonEscape(attempts[i].date) << "\"}";
        }
        std::cout << "]}\n";
        return 0;
    }

    if (cmd == "SCORE_QUIZ") {
        if (argc < 4) {
            printError("SCORE_QUIZ requires <answer_key_csv> <user_answers_csv>");
            return 1;
        }
        auto key = splitChars(argv[2]);
        auto ans = splitChars(argv[3]);
        QuizResult res = scoreQuiz(key, ans);
        Band band = bandForAverage(res.percent);
        std::cout << "{\"ok\":true,\"score\":" << res.score
                  << ",\"total_marks\":" << res.totalMarks
                  << ",\"percent\":" << res.percent
                  << ",\"band\":\"" << jsonEscape(bandName(band)) << "\"}\n";
        return 0;
    }

    if (cmd == "GET_RECOMMENDATIONS") {
        std::string studentId = argc >= 3 ? argv[2] : "";
        int limit = argc >= 4 ? std::stoi(argv[3]) : 5;
        auto attempts = loadStudentAttempts("data/quiz_results.csv", studentId);
        auto perf = summarizePerformance(attempts, allTopicIds);

        Recommender rec(graph, catalogue);
        auto recs = rec.recommend(attempts, limit);

        MaxHeap heap(static_cast<int>(allTopicIds.size()) + 1);
        rec.buildPriorityHeap(perf, heap);

        std::cout << "{\"ok\":true,\"recommendations\":[";
        for (size_t i = 0; i < recs.size(); ++i) {
            if (i) std::cout << ",";
            auto prereqs = graph.prerequisiteChain(recs[i].topicId);
            std::cout << "{\"topic_id\":\"" << jsonEscape(recs[i].topicId)
                      << "\",\"topic_name\":\"" << jsonEscape(recs[i].topicName)
                      << "\",\"reason\":\"" << jsonEscape(recs[i].reason)
                      << "\",\"is_prerequisite\":" << (recs[i].isPrerequisite ? "true" : "false")
                      << ",\"prerequisites\":[";
            for (size_t j = 0; j < prereqs.size(); ++j) {
                if (j) std::cout << ",";
                std::cout << "\"" << jsonEscape(prereqs[j]) << "\"";
            }
            std::cout << "]}";
        }
        std::cout << "],\"heap_order\":[";
        HeapEntry he;
        bool first = true;
        while (heap.extractMax(he)) {
            if (!first) std::cout << ",";
            first = false;
            std::cout << "{\"topic_id\":\"" << jsonEscape(he.topicId)
                      << "\",\"priority\":" << he.priority << "}";
        }
        std::cout << "]}\n";
        return 0;
    }

    if (cmd == "INSPECT_BST") {
        std::string studentId = argc >= 3 ? argv[2] : "";
        double low = argc >= 4 ? std::stod(argv[3]) : 0.0;
        double high = argc >= 5 ? std::stod(argv[4]) : 100.0;
        auto attempts = loadStudentAttempts("data/quiz_results.csv", studentId);
        BST bst;
        indexAttempts(attempts, bst);

        ScoreRecord mn{0, "", 0.0}, mx{0, "", 0.0};
        bool hasMin = bst.findMin(mn);
        bool hasMax = bst.findMax(mx);
        auto inorder = bst.inorder();
        auto range = bst.rangeQuery(low, high);

        std::cout << "{\"ok\":true,\"size\":" << bst.size()
                  << ",\"height\":" << bst.height()
                  << ",\"has_min\":" << (hasMin ? "true" : "false")
                  << ",\"min_percent\":" << mn.percent
                  << ",\"min_topic\":\"" << jsonEscape(mn.topicId)
                  << "\",\"has_max\":" << (hasMax ? "true" : "false")
                  << ",\"max_percent\":" << mx.percent
                  << ",\"max_topic\":\"" << jsonEscape(mx.topicId)
                  << "\",\"inorder\":[";
        for (size_t i = 0; i < inorder.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "{\"attempt_id\":" << inorder[i].attemptId
                      << ",\"topic_id\":\"" << jsonEscape(inorder[i].topicId)
                      << "\",\"percent\":" << inorder[i].percent << "}";
        }
        std::cout << "],\"range_query\":[";
        for (size_t i = 0; i < range.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "{\"attempt_id\":" << range[i].attemptId
                      << ",\"topic_id\":\"" << jsonEscape(range[i].topicId)
                      << "\",\"percent\":" << range[i].percent << "}";
        }
        std::cout << "]}\n";
        return 0;
    }

    if (cmd == "INSPECT_AVL") {
        // Optional comma-separated sequence of keys to insert into a fresh AVL demo tree
        // and inspect rotations step-by-step. If omitted, inspects the live topic catalogue.
        if (argc >= 3 && std::string(argv[2]) != "--catalogue") {
            auto keys = splitStrings(argv[2]);
            AVLTree demoTree;
            std::cout << "{\"ok\":true,\"mode\":\"custom\",\"steps\":[";
            for (size_t i = 0; i < keys.size(); ++i) {
                bool ok = demoTree.insert(Topic{keys[i], keys[i], "demo", "demo"});
                if (i) std::cout << ",";
                std::cout << "{\"key\":\"" << jsonEscape(keys[i])
                          << "\",\"inserted\":" << (ok ? "true" : "false")
                          << ",\"height\":" << demoTree.height()
                          << ",\"rotations\":[";
                const auto& rots = demoTree.lastRotations();
                for (size_t r = 0; r < rots.size(); ++r) {
                    if (r) std::cout << ",";
                    std::cout << "\"" << jsonEscape(rots[r]) << "\"";
                }
                std::cout << "]}";
            }
            std::cout << "],\"inorder\":[";
            auto in = demoTree.inorder();
            for (size_t i = 0; i < in.size(); ++i) {
                if (i) std::cout << ",";
                std::cout << "{\"id\":\"" << jsonEscape(in[i].id)
                          << "\",\"balance_factor\":" << demoTree.balanceFactor(in[i].id) << "}";
            }
            std::cout << "],\"height\":" << demoTree.height() << "}\n";
            return 0;
        }

        std::cout << "{\"ok\":true,\"mode\":\"catalogue\",\"size\":" << catalogue.size()
                  << ",\"height\":" << catalogue.height() << ",\"inorder\":[";
        auto in = catalogue.inorder();
        for (size_t i = 0; i < in.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "{\"id\":\"" << jsonEscape(in[i].id)
                      << "\",\"name\":\"" << jsonEscape(in[i].name)
                      << "\",\"difficulty\":\"" << jsonEscape(in[i].difficulty)
                      << "\",\"balance_factor\":" << catalogue.balanceFactor(in[i].id) << "}";
        }
        std::cout << "]}\n";
        return 0;
    }

    if (cmd == "INSPECT_HEAP") {
        std::string studentId = argc >= 3 ? argv[2] : "";
        int extractCount = argc >= 4 ? std::stoi(argv[3]) : 0;
        auto attempts = loadStudentAttempts("data/quiz_results.csv", studentId);
        auto perf = summarizePerformance(attempts, allTopicIds);
        Recommender rec(graph, catalogue);

        MaxHeap heap(static_cast<int>(allTopicIds.size()) + 1);
        rec.buildPriorityHeap(perf, heap);

        std::cout << "{\"ok\":true,\"initial_array\":[";
        for (int i = 0; i < heap.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "{\"index\":" << i
                      << ",\"topic_id\":\"" << jsonEscape(heap.at(i).topicId)
                      << "\",\"priority\":" << heap.at(i).priority << "}";
        }
        std::cout << "],\"extracted\":[";
        for (int k = 0; k < extractCount; ++k) {
            HeapEntry top;
            if (!heap.extractMax(top)) break;
            if (k) std::cout << ",";
            std::cout << "{\"topic_id\":\"" << jsonEscape(top.topicId)
                      << "\",\"priority\":" << top.priority << "}";
        }
        std::cout << "],\"remaining_array\":[";
        for (int i = 0; i < heap.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "{\"index\":" << i
                      << ",\"topic_id\":\"" << jsonEscape(heap.at(i).topicId)
                      << "\",\"priority\":" << heap.at(i).priority << "}";
        }
        std::cout << "],\"is_valid\":" << (heap.isValidHeap() ? "true" : "false") << "}\n";
        return 0;
    }

    if (cmd == "INSPECT_GRAPH") {
        std::string startNode = argc >= 3 ? argv[2] : "arrays";
        std::string targetNode = argc >= 4 ? argv[3] : "avl_trees";
        auto bfsOrder = graph.bfs(startNode);
        auto dfsOrder = graph.dfs(startNode);
        auto chain = graph.prerequisiteChain(targetNode);

        std::cout << "{\"ok\":true,\"vertex_count\":" << graph.vertexCount()
                  << ",\"edge_count\":" << graph.edgeCount()
                  << ",\"adjacency_text\":\"" << jsonEscape(graph.adjacencyListText())
                  << "\",\"start_node\":\"" << jsonEscape(startNode)
                  << "\",\"target_node\":\"" << jsonEscape(targetNode)
                  << "\",\"bfs\":[";
        for (size_t i = 0; i < bfsOrder.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "\"" << jsonEscape(bfsOrder[i]) << "\"";
        }
        std::cout << "],\"dfs\":[";
        for (size_t i = 0; i < dfsOrder.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "\"" << jsonEscape(dfsOrder[i]) << "\"";
        }
        std::cout << "],\"prerequisite_chain\":[";
        for (size_t i = 0; i < chain.size(); ++i) {
            if (i) std::cout << ",";
            std::cout << "\"" << jsonEscape(chain[i]) << "\"";
        }
        std::cout << "],\"edges\":[";
        bool firstEdge = true;
        for (const auto& u : allTopicIds) {
            for (const auto& v : graph.dependentsOf(u)) {
                if (!firstEdge) std::cout << ",";
                firstEdge = false;
                std::cout << "{\"from\":\"" << jsonEscape(u)
                          << "\",\"to\":\"" << jsonEscape(v) << "\"}";
            }
        }
        std::cout << "]}\n";
        return 0;
    }

    printError("Unknown command: " + cmd);
    return 1;
}
