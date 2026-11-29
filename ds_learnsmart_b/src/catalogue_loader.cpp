#ifndef LEARNSMART_CATALOGUE_LOADER_H
#define LEARNSMART_CATALOGUE_LOADER_H

#include <string>
#include <vector>
#include <fstream>
#include "avl_tree.cpp"
#include "graph.cpp"

// Result of loading a CSV. Bad rows are skipped and listed in warnings.
struct LoadReport {
    int loaded;
    int skipped;
    std::vector<std::string> warnings;
};

// topics.csv columns: topic_id,topic_name,difficulty,short_description
LoadReport loadTopicsCsv(const std::string& path, AVLTree& catalogue);

// prerequisites.csv columns: topic_id,prerequisite_topic_id (one edge per row).
// First adds every catalogue topic so topics without prerequisites still appear.
LoadReport loadPrerequisitesCsv(const std::string& path, const AVLTree& catalogue, Graph& graph);

// ---------- implementation ----------

namespace {

std::string trim(const std::string& s) {
    size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

// Split on commas into at most maxFields fields; the last field keeps extra commas.
// maxFields == 0 means no limit.
std::vector<std::string> splitFields(const std::string& line, size_t maxFields) {
    std::vector<std::string> fields;
    size_t start = 0;
    while (maxFields == 0 || fields.size() + 1 < maxFields) {
        size_t comma = line.find(',', start);
        if (comma == std::string::npos) break;
        fields.push_back(trim(line.substr(start, comma - start)));
        start = comma + 1;
    }
    fields.push_back(trim(line.substr(start)));
    return fields;
}

}  // namespace

LoadReport loadTopicsCsv(const std::string& path, AVLTree& catalogue) {
    LoadReport report{0, 0, {}};
    std::ifstream in(path);
    if (!in) {
        report.warnings.push_back("cannot open " + path);
        return report;
    }
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty()) continue;
        std::vector<std::string> f = splitFields(line, 4);
        if (f[0] == "topic_id") continue;   // skip header
        if (f.size() != 4 || f[0].empty() || f[1].empty()) {
            ++report.skipped;
            report.warnings.push_back(
                "line " + std::to_string(lineNo) +
                ": expected topic_id,topic_name,difficulty,short_description");
            continue;
        }
        Topic topic{f[0], f[1], f[2], f[3]};
        if (catalogue.insert(topic)) {
            ++report.loaded;
        } else {
            ++report.skipped;
            report.warnings.push_back(
                "line " + std::to_string(lineNo) + ": duplicate topic_id " + f[0]);
        }
    }
    return report;
}

LoadReport loadPrerequisitesCsv(const std::string& path, const AVLTree& catalogue, Graph& graph) {
    LoadReport report{0, 0, {}};
    for (const Topic& t : catalogue.inorder()) graph.addTopic(t.id);

    std::ifstream in(path);
    if (!in) {
        report.warnings.push_back("cannot open " + path);
        return report;
    }
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty()) continue;
        std::vector<std::string> f = splitFields(line, 0);
        if (f[0] == "topic_id") continue;   // skip header
        if (f.size() != 2 || f[0].empty() || f[1].empty()) {
            ++report.skipped;
            report.warnings.push_back(
                "line " + std::to_string(lineNo) +
                ": expected topic_id,prerequisite_topic_id");
            continue;
        }
        std::string error;
        // f[0] depends on f[1], so the edge runs prerequisite -> topic.
        if (graph.addPrerequisite(f[1], f[0], error)) {
            ++report.loaded;
        } else {
            ++report.skipped;
            report.warnings.push_back("line " + std::to_string(lineNo) + ": " + error);
        }
    }
    return report;
}

#endif  // LEARNSMART_CATALOGUE_LOADER_H
