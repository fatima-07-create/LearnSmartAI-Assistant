#include "graph.cpp"
#include "test_framework.h"

int main() {
    {  // empty graph
        Graph g;
        CHECK_EQ(g.vertexCount(), 0);
        CHECK(g.bfs("x").empty());
        CHECK(g.dfs("x").empty());
        CHECK(g.prerequisiteChain("x").empty());
        CHECK(g.prerequisitesOf("x").empty());
    }
    {  // vertices
        Graph g;
        CHECK(g.addTopic("a"));
        CHECK(!g.addTopic("a"));
        CHECK(g.hasTopic("a"));
        CHECK(!g.hasTopic("b"));
        CHECK_EQ(g.vertexCount(), 1);
    }
    {  // isolated topic
        Graph g;
        g.addTopic("solo");
        CHECK(g.prerequisiteChain("solo").empty());
        CHECK_EQ(joinIds(g.bfs("solo")), std::string("solo"));
        CHECK(g.dependentsOf("solo").empty());
    }
    {  // edge validation
        Graph g;
        std::string err;
        g.addTopic("a");
        g.addTopic("b");
        g.addTopic("c");
        CHECK(!g.addPrerequisite("zzz", "b", err));          // unknown topic
        CHECK(!err.empty());
        CHECK(!g.addPrerequisite("b", "b", err));            // self loop
        CHECK(g.addPrerequisite("a", "b", err));
        CHECK(!g.addPrerequisite("a", "b", err));            // duplicate
        CHECK(g.addPrerequisite("b", "c", err));             // chain a -> b -> c
        CHECK(!g.addPrerequisite("c", "a", err));            // would create a cycle
        CHECK(g.hasPrerequisite("a", "b"));
        CHECK(!g.hasPrerequisite("b", "a"));
        CHECK_EQ(g.edgeCount(), 2);
    }
    {  // direct prerequisites and dependents
        Graph g;
        std::string err;
        for (const char* id : {"a", "b", "c"}) g.addTopic(id);
        g.addPrerequisite("a", "b", err);
        g.addPrerequisite("b", "c", err);
        CHECK_EQ(joinIds(g.prerequisitesOf("c")), std::string("b"));
        CHECK_EQ(joinIds(g.dependentsOf("a")), std::string("b"));
    }
    {  // multi-level prerequisite chain in study order
        Graph g;
        std::string err;
        for (const char* id : {"arrays", "linked_lists", "stacks", "graphs"}) g.addTopic(id);
        g.addPrerequisite("arrays", "linked_lists", err);
        g.addPrerequisite("linked_lists", "stacks", err);
        g.addPrerequisite("stacks", "graphs", err);
        CHECK_EQ(joinIds(g.prerequisiteChain("graphs")), std::string("arrays,linked_lists,stacks"));
        CHECK(g.prerequisiteChain("arrays").empty());
    }
    {  // diamond: a -> b, a -> c, b -> d, c -> d
        Graph g;
        std::string err;
        for (const char* id : {"a", "b", "c", "d"}) g.addTopic(id);
        g.addPrerequisite("a", "b", err);
        g.addPrerequisite("a", "c", err);
        g.addPrerequisite("b", "d", err);
        g.addPrerequisite("c", "d", err);
        CHECK_EQ(g.edgeCount(), 4);
        CHECK_EQ(joinIds(g.prerequisiteChain("d")), std::string("a,b,c"));
        CHECK_EQ(joinIds(g.bfs("a")), std::string("a,b,c,d"));
        CHECK_EQ(joinIds(g.dfs("a")), std::string("a,b,d,c"));
        CHECK_EQ(joinIds(g.bfs("b")), std::string("b,d"));
    }
    {  // adjacency list text
        Graph g;
        std::string err;
        for (const char* id : {"a", "b", "c", "d"}) g.addTopic(id);
        g.addPrerequisite("a", "b", err);
        g.addPrerequisite("a", "c", err);
        std::string text = g.adjacencyListText();
        CHECK(text.find("a -> b, c\n") != std::string::npos);
        CHECK(text.find("d -> (none)\n") != std::string::npos);
    }
    {  // growing past the initial capacity
        Graph g;
        std::string err;
        for (int i = 0; i < 20; ++i) g.addTopic("t" + std::to_string(i));
        for (int i = 0; i + 1 < 20; ++i) g.addPrerequisite("t" + std::to_string(i), "t" + std::to_string(i + 1), err);
        CHECK_EQ(g.vertexCount(), 20);
        CHECK_EQ(g.prerequisiteChain("t19").size(), static_cast<size_t>(19));
    }
    return finishTests("Graph");
}
