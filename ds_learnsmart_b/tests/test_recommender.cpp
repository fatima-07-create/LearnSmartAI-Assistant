#include <cstdio>
#include <fstream>
#include "catalogue_loader.cpp"
#include "recommender.cpp"
#include "test_framework.h"

// Loads the real sample data. Run from the project root.
struct Fixture {
    AVLTree catalogue;
    Graph graph;
    LoadReport topicReport;
    LoadReport edgeReport;
    Fixture() {
        topicReport = loadTopicsCsv("data/topics.csv", catalogue);
        edgeReport = loadPrerequisitesCsv("data/prerequisites.csv", catalogue, graph);
    }
};

static Attempt att(int id, const std::string& topic, int score, int total) {
    return Attempt{id, topic, score, total, "2026-11-01"};
}

static std::vector<std::string> topicIdsOf(const AVLTree& catalogue) {
    std::vector<std::string> ids;
    for (const Topic& t : catalogue.inorder()) ids.push_back(t.id);
    return ids;
}

static std::vector<std::string> idsOfRecs(const std::vector<Recommendation>& recs) {
    std::vector<std::string> ids;
    for (const Recommendation& r : recs) ids.push_back(r.topicId);
    return ids;
}

int main() {
    Fixture f;
    {  // sample data loads cleanly
        CHECK_EQ(f.topicReport.loaded, 9);
        CHECK_EQ(f.topicReport.skipped, 0);
        CHECK_EQ(f.edgeReport.loaded, 9);
        CHECK_EQ(f.edgeReport.skipped, 0);
        CHECK_EQ(f.graph.vertexCount(), 9);
        Topic t;
        CHECK(f.catalogue.search("avl_trees", t));
        CHECK_EQ(t.name, std::string("AVL Trees"));
    }
    {  // bad rows are skipped and reported, not fatal
        const char* path = "tmp_bad_topics.csv";
        {
            std::ofstream out(path);
            out << "topic_id,topic_name,difficulty,short_description\n";
            out << "t1,Topic One,easy,Has, a comma in description\n";
            out << "only,two\n";
            out << "t1,Duplicate,easy,dup\n";
        }
        AVLTree tree;
        LoadReport r = loadTopicsCsv(path, tree);
        CHECK_EQ(r.loaded, 1);
        CHECK_EQ(r.skipped, 2);
        Topic t;
        CHECK(tree.search("t1", t));
        CHECK_EQ(t.description, std::string("Has, a comma in description"));
        std::remove(path);
    }
    {  // performance band boundaries
        CHECK(bandForAverage(80.0) == Band::Strong);
        CHECK(bandForAverage(79.9) == Band::Good);
        CHECK(bandForAverage(60.0) == Band::Good);
        CHECK(bandForAverage(59.9) == Band::NeedsImprovement);
        CHECK(bandForAverage(40.0) == Band::NeedsImprovement);
        CHECK(bandForAverage(39.9) == Band::Weak);
    }
    {  // average uses total marks, not the mean of percentages
        std::vector<Attempt> attempts = {att(1, "arrays", 9, 10), att(2, "arrays", 5, 20)};
        double avg = 0.0;
        CHECK(topicAverage(attempts, "arrays", avg));
        CHECK(avg > 46.6 && avg < 46.7);   // 14 / 30 = 46.7% (a plain mean of percents would give 57.5%)
    }
    {  // scoring a quiz
        std::vector<char> key = {'A', 'B', 'C', 'D'};
        std::vector<char> answers = {'A', 'b', 'X', 'D'};
        QuizResult r = scoreQuiz(key, answers);
        CHECK_EQ(r.score, 3);
        CHECK_EQ(r.totalMarks, 4);
        CHECK_EQ(r.percent, 75.0);
    }
    {  // trends
        std::vector<Attempt> one = {att(1, "arrays", 5, 10)};
        CHECK(summarizePerformance(one, {"arrays"})[0].trend == Trend::NotEnoughAttempts);
        std::vector<Attempt> up = {att(1, "arrays", 3, 10), att(2, "arrays", 5, 10)};
        CHECK(summarizePerformance(up, {"arrays"})[0].trend == Trend::Improving);
        std::vector<Attempt> down = {att(1, "arrays", 5, 10), att(2, "arrays", 3, 10)};
        CHECK(summarizePerformance(down, {"arrays"})[0].trend == Trend::Declining);
        std::vector<Attempt> same = {att(1, "arrays", 5, 10), att(2, "arrays", 5, 10)};
        CHECK(summarizePerformance(same, {"arrays"})[0].trend == Trend::Stable);
    }
    {  // BST score index supports range queries
        std::vector<Attempt> attempts = {att(1, "arrays", 35, 100), att(2, "stacks", 55, 100), att(3, "queues", 90, 100)};
        BST index;
        indexAttempts(attempts, index);
        CHECK_EQ(index.size(), 3);
        CHECK_EQ(index.rangeQuery(30, 60).size(), static_cast<size_t>(2));
    }
    {  // no attempts: no recommendations (UI shows the empty state)
        Recommender rec(f.graph, f.catalogue);
        CHECK(rec.recommend({}, 5).empty());
    }
    {  // the heap puts the weakest attempted topic on top
        Recommender rec(f.graph, f.catalogue);
        std::vector<Attempt> attempts = {
            att(1, "arrays", 90, 100), att(2, "linked_lists", 35, 100),
            att(3, "binary_search_trees", 85, 100), att(4, "avl_trees", 30, 100)};
        std::vector<TopicPerformance> perf = summarizePerformance(attempts, topicIdsOf(f.catalogue));
        MaxHeap heap(20);
        rec.buildPriorityHeap(perf, heap);
        HeapEntry top;
        CHECK(heap.peekMax(top));
        CHECK_EQ(top.topicId, std::string("avl_trees"));
        CHECK_EQ(top.priority, 70.0);
    }
    {  // weak topic whose prerequisites are strong: recommend the topic directly
        Recommender rec(f.graph, f.catalogue);
        std::vector<Attempt> attempts = {
            att(1, "arrays", 90, 100), att(2, "linked_lists", 35, 100),
            att(3, "binary_search_trees", 85, 100), att(4, "avl_trees", 30, 100)};
        std::vector<Recommendation> recs = rec.recommend(attempts, 2);
        CHECK_EQ(joinIds(idsOfRecs(recs)), std::string("avl_trees,linked_lists"));
        CHECK(!recs.empty() && !recs[0].isPrerequisite);
        CHECK(recs[0].reason.find("30%") != std::string::npos);
        CHECK(recs[1].reason.find("35%") != std::string::npos);
    }
    {  // weak prerequisite comes before the advanced topic
        Recommender rec(f.graph, f.catalogue);
        std::vector<Attempt> attempts = {att(1, "arrays", 35, 100), att(2, "stacks", 20, 100)};
        std::vector<Recommendation> recs = rec.recommend(attempts, 3);
        CHECK_EQ(joinIds(idsOfRecs(recs)), std::string("arrays,linked_lists,stacks"));
        CHECK(recs.size() == 3 && recs[0].isPrerequisite && recs[1].isPrerequisite);
        CHECK(recs.size() == 3 && !recs[2].isPrerequisite);
        CHECK(recs.size() == 3 && recs[2].reason.find("need work first") != std::string::npos);
    }
    {  // prerequisites mastered: an unattempted advanced topic is ready to start
        Recommender rec(f.graph, f.catalogue);
        std::vector<Attempt> attempts = {att(1, "arrays", 90, 100), att(2, "binary_search_trees", 85, 100)};
        std::vector<Recommendation> recs = rec.recommend(attempts, 1);
        CHECK_EQ(joinIds(idsOfRecs(recs)), std::string("avl_trees"));
        CHECK(recs.size() == 1 && recs[0].reason.find("ready to start") != std::string::npos);
    }
    {  // prerequisitesToStudyFirst ignores mastered prerequisites
        Recommender rec(f.graph, f.catalogue);
        std::vector<Attempt> attempts = {att(1, "arrays", 90, 100), att(2, "binary_search_trees", 85, 100)};
        std::vector<TopicPerformance> perf = summarizePerformance(attempts, topicIdsOf(f.catalogue));
        CHECK(rec.prerequisitesToStudyFirst("avl_trees", perf).empty());
    }
    return finishTests("Recommender");
}
