#include "avl_tree.cpp"
#include "test_framework.h"

static Topic topic(const std::string& id) {
    return Topic{id, id, "beginner", "description"};
}

static std::string idsOf(const AVLTree& t) {
    std::vector<std::string> ids;
    for (const Topic& x : t.inorder()) ids.push_back(x.id);
    return joinIds(ids);
}

// True if every node in the tree has balance factor -1, 0 or 1.
static bool isBalanced(const AVLTree& t) {
    for (const Topic& x : t.inorder()) {
        int bf = t.balanceFactor(x.id);
        if (bf < -1 || bf > 1) return false;
    }
    return true;
}

int main() {
    {  // empty tree
        AVLTree t;
        CHECK(t.isEmpty());
        CHECK_EQ(t.height(), 0);
        CHECK_EQ(t.balanceFactor("x"), 0);
        Topic out;
        CHECK(!t.search("x", out));
        CHECK(!t.remove("x"));
    }
    {  // 7 ascending inserts stay perfectly balanced at height 3
        AVLTree t;
        for (const char* id : {"a", "b", "c", "d", "e", "f", "g"}) CHECK(t.insert(topic(id)));
        CHECK_EQ(t.size(), 7);
        CHECK_EQ(t.height(), 3);
        CHECK_EQ(idsOf(t), std::string("a,b,c,d,e,f,g"));
        CHECK(isBalanced(t));
    }
    {  // LL case: insert c, b, a
        AVLTree t;
        t.insert(topic("c"));
        t.insert(topic("b"));
        t.insert(topic("a"));
        CHECK_EQ(joinIds(t.lastRotations()), std::string("LL"));
        CHECK_EQ(t.height(), 2);
        CHECK_EQ(t.balanceFactor("b"), 0);
    }
    {  // RR case: insert a, b, c
        AVLTree t;
        t.insert(topic("a"));
        t.insert(topic("b"));
        t.insert(topic("c"));
        CHECK_EQ(joinIds(t.lastRotations()), std::string("RR"));
        CHECK_EQ(t.balanceFactor("b"), 0);
    }
    {  // LR case: insert c, a, b
        AVLTree t;
        t.insert(topic("c"));
        t.insert(topic("a"));
        t.insert(topic("b"));
        CHECK_EQ(joinIds(t.lastRotations()), std::string("LR"));
        CHECK_EQ(t.balanceFactor("b"), 0);
    }
    {  // RL case: insert a, c, b
        AVLTree t;
        t.insert(topic("a"));
        t.insert(topic("c"));
        t.insert(topic("b"));
        CHECK_EQ(joinIds(t.lastRotations()), std::string("RL"));
        CHECK_EQ(t.balanceFactor("b"), 0);
    }
    {  // duplicate ids are rejected
        AVLTree t;
        CHECK(t.insert(topic("arrays")));
        CHECK(!t.insert(topic("arrays")));
        CHECK_EQ(t.size(), 1);
    }
    {  // search and contains
        AVLTree t;
        t.insert(Topic{"avl_trees", "AVL Trees", "advanced", "self-balancing"});
        Topic out;
        CHECK(t.search("avl_trees", out));
        CHECK_EQ(out.name, std::string("AVL Trees"));
        CHECK(t.contains("avl_trees"));
        CHECK(!t.contains("heaps"));
    }
    {  // deletion keeps the tree balanced
        AVLTree t;
        for (const char* id : {"a", "b", "c", "d", "e", "f", "g"}) t.insert(topic(id));
        CHECK(t.remove("a"));
        CHECK(t.remove("b"));
        CHECK(t.remove("c"));
        CHECK_EQ(idsOf(t), std::string("d,e,f,g"));
        CHECK(isBalanced(t));
        CHECK(!t.remove("zzz"));
    }
    {  // deletion that forces a rotation: after a,b,c,d the RR rotation has happened
        AVLTree t;
        t.insert(topic("a"));
        t.insert(topic("b"));
        t.insert(topic("c"));
        t.insert(topic("d"));
        CHECK(t.remove("a"));
        CHECK_EQ(joinIds(t.lastRotations()), std::string("RR"));
        CHECK_EQ(t.balanceFactor("c"), 0);
        CHECK_EQ(idsOf(t), std::string("b,c,d"));
    }
    {  // many inserts stay balanced
        AVLTree t;
        for (int i = 0; i < 100; ++i) t.insert(topic("t" + std::string(i < 10 ? "0" : "") + std::to_string(i)));
        CHECK_EQ(t.size(), 100);
        CHECK(t.height() <= 8);   // log2(100) is about 6.6
        CHECK(isBalanced(t));
    }
    return finishTests("AVL");
}
