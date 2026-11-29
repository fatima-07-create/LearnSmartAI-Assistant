#include "bst.cpp"
#include "test_framework.h"

static ScoreRecord rec(int attemptId, const char* topic, double percent) {
    return ScoreRecord{attemptId, topic, percent};
}

// Whole-number percents joined with commas, e.g. "40,50,60".
static std::string keys(const std::vector<ScoreRecord>& records) {
    std::string s;
    for (size_t i = 0; i < records.size(); ++i) {
        if (i) s += ",";
        s += std::to_string(static_cast<int>(records[i].percent));
    }
    return s;
}

int main() {
    {  // empty tree
        BST t;
        CHECK(t.isEmpty());
        CHECK_EQ(t.size(), 0);
        CHECK_EQ(t.height(), 0);
        CHECK(!t.search(50));
        CHECK(!t.remove(50));
        ScoreRecord r;
        CHECK(!t.findMin(r));
        CHECK(!t.findMax(r));
        CHECK_EQ(keys(t.inorder()), std::string(""));
        CHECK_EQ(keys(t.rangeQuery(0, 100)), std::string(""));
    }
    {  // insert, search, ordering, min/max, range query
        BST t;
        for (int s : {50, 30, 70, 20, 40, 60, 80}) t.insert(rec(s, "arrays", s));
        CHECK_EQ(t.size(), 7);
        CHECK_EQ(t.height(), 3);
        CHECK_EQ(keys(t.inorder()), std::string("20,30,40,50,60,70,80"));
        CHECK(t.search(60));
        CHECK(!t.search(65));
        ScoreRecord mn, mx;
        CHECK(t.findMin(mn) && mn.percent == 20.0);
        CHECK(t.findMax(mx) && mx.percent == 80.0);
        CHECK_EQ(keys(t.rangeQuery(35, 65)), std::string("40,50,60"));
        CHECK_EQ(keys(t.rangeQuery(90, 100)), std::string(""));
    }
    {  // duplicate scores are kept, each removal drops one record
        BST t;
        t.insert(rec(1, "arrays", 60));
        t.insert(rec(2, "stacks", 60));
        t.insert(rec(3, "queues", 40));
        CHECK_EQ(t.size(), 3);
        CHECK_EQ(keys(t.inorder()), std::string("40,60,60"));
        CHECK(t.search(60));
        CHECK(t.remove(60));
        CHECK_EQ(t.size(), 2);
        CHECK_EQ(keys(t.inorder()), std::string("40,60"));
    }
    {  // all deletion cases
        BST t;
        for (int s : {50, 30, 70, 20, 40, 60, 80}) t.insert(rec(s, "x", s));
        CHECK(t.remove(20));                                   // leaf
        CHECK_EQ(keys(t.inorder()), std::string("30,40,50,60,70,80"));
        CHECK(t.remove(30));                                   // one child
        CHECK_EQ(keys(t.inorder()), std::string("40,50,60,70,80"));
        CHECK(t.remove(70));                                   // two children
        CHECK_EQ(keys(t.inorder()), std::string("40,50,60,80"));
        CHECK(t.remove(50));                                   // root with two children
        CHECK_EQ(keys(t.inorder()), std::string("40,60,80"));
        CHECK(!t.remove(99));                                  // missing key
        CHECK_EQ(t.size(), 3);
    }
    {  // sorted input degenerates into a list
        BST t;
        for (int s : {10, 20, 30, 40, 50}) t.insert(rec(s, "x", s));
        CHECK_EQ(t.height(), 5);
    }
    {  // removing the only node empties the tree
        BST t;
        t.insert(rec(1, "x", 40));
        CHECK(t.remove(40));
        CHECK(t.isEmpty());
        CHECK_EQ(t.height(), 0);
    }
    return finishTests("BST");
}
