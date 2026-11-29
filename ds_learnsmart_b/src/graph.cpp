#ifndef LEARNSMART_GRAPH_H
#define LEARNSMART_GRAPH_H

#include <string>
#include <vector>

// Directed graph of topic prerequisites, stored as adjacency lists.
// Edge A -> B means "A is a prerequisite for B".
// Each vertex keeps out-edges (dependents) and in-edges (prerequisites)
// so both directions are cheap to walk.
class Graph {
public:
    Graph();
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    bool addTopic(const std::string& id);                      // false if already present
    bool hasTopic(const std::string& id) const;
    // Adds prerequisite -> topic. Rejects unknown topics, self-loops,
    // duplicates and cycles.
    bool addPrerequisite(const std::string& prerequisiteId,
                         const std::string& topicId, std::string& error);
    bool hasPrerequisite(const std::string& prerequisiteId,
                         const std::string& topicId) const;

    std::vector<std::string> prerequisitesOf(const std::string& id) const;
    std::vector<std::string> dependentsOf(const std::string& id) const;

    // All prerequisites (direct + indirect) in study order.
    // The topic itself is not included.
    std::vector<std::string> prerequisiteChain(const std::string& id) const;

    // Traversals follow out-edges (from a topic toward its dependents).
    std::vector<std::string> bfs(const std::string& start) const;
    std::vector<std::string> dfs(const std::string& start) const;

    int vertexCount() const;
    int edgeCount() const;
    std::string adjacencyListText() const;

private:
    struct EdgeNode {
        int target;
        EdgeNode* next;
    };
    struct Vertex {
        std::string id;
        EdgeNode* out;   // dependents
        EdgeNode* in;    // prerequisites
        Vertex() : out(nullptr), in(nullptr) {}
    };

    Vertex* vertices_;
    int vertexCount_;
    int capacity_;
    int edgeCount_;

    int indexOf(const std::string& id) const;
    bool hasEdgeIndex(int from, int to) const;
    bool reachFrom(int v, int target, std::vector<bool>& visited) const;
    void dfsFrom(int v, std::vector<bool>& visited, std::vector<std::string>& order) const;
    void postOrderPrereqs(int v, std::vector<bool>& visited, std::vector<std::string>& order) const;
    void grow();
    static void appendEdge(EdgeNode*& head, int target);
    static void freeEdges(EdgeNode* head);
};

// ---------- implementation ----------

Graph::Graph() : vertices_(nullptr), vertexCount_(0), capacity_(8), edgeCount_(0) {
    vertices_ = new Vertex[capacity_];
}

Graph::~Graph() {
    for (int i = 0; i < vertexCount_; ++i) {
        freeEdges(vertices_[i].out);
        freeEdges(vertices_[i].in);
    }
    delete[] vertices_;
}

void Graph::freeEdges(EdgeNode* head) {
    while (head) {
        EdgeNode* next = head->next;
        delete head;
        head = next;
    }
}

void Graph::grow() {
    if (vertexCount_ < capacity_) return;
    int newCapacity = capacity_ * 2;
    Vertex* bigger = new Vertex[newCapacity];
    for (int i = 0; i < vertexCount_; ++i) bigger[i] = vertices_[i];
    delete[] vertices_;
    vertices_ = bigger;
    capacity_ = newCapacity;
}

// Append at the tail so neighbours are visited in insertion order.
void Graph::appendEdge(EdgeNode*& head, int target) {
    EdgeNode* node = new EdgeNode{target, nullptr};
    if (!head) {
        head = node;
        return;
    }
    EdgeNode* cur = head;
    while (cur->next) cur = cur->next;
    cur->next = node;
}

int Graph::indexOf(const std::string& id) const {
    for (int i = 0; i < vertexCount_; ++i) {
        if (vertices_[i].id == id) return i;
    }
    return -1;
}

bool Graph::addTopic(const std::string& id) {
    if (indexOf(id) >= 0) return false;
    grow();
    vertices_[vertexCount_].id = id;
    ++vertexCount_;
    return true;
}

bool Graph::hasTopic(const std::string& id) const { return indexOf(id) >= 0; }

bool Graph::hasEdgeIndex(int from, int to) const {
    for (EdgeNode* e = vertices_[from].out; e; e = e->next) {
        if (e->target == to) return true;
    }
    return false;
}

// True if target is reachable from v by following out-edges.
bool Graph::reachFrom(int v, int target, std::vector<bool>& visited) const {
    if (v == target) return true;
    visited[v] = true;
    for (EdgeNode* e = vertices_[v].out; e; e = e->next) {
        if (!visited[e->target] && reachFrom(e->target, target, visited)) return true;
    }
    return false;
}

bool Graph::addPrerequisite(const std::string& prerequisiteId,
                            const std::string& topicId, std::string& error) {
    int from = indexOf(prerequisiteId);
    int to = indexOf(topicId);
    if (from < 0 || to < 0) {
        error = "unknown topic: " + (from < 0 ? prerequisiteId : topicId);
        return false;
    }
    if (from == to) {
        error = "a topic cannot be its own prerequisite";
        return false;
    }
    if (hasEdgeIndex(from, to)) {
        error = "this prerequisite link already exists";
        return false;
    }
    // Adding from -> to would close a cycle if to can already reach from.
    std::vector<bool> visited(vertexCount_, false);
    if (reachFrom(to, from, visited)) {
        error = "this link would create a circular prerequisite";
        return false;
    }
    appendEdge(vertices_[from].out, to);
    appendEdge(vertices_[to].in, from);
    ++edgeCount_;
    return true;
}

bool Graph::hasPrerequisite(const std::string& prerequisiteId,
                            const std::string& topicId) const {
    int from = indexOf(prerequisiteId);
    int to = indexOf(topicId);
    if (from < 0 || to < 0) return false;
    return hasEdgeIndex(from, to);
}

std::vector<std::string> Graph::prerequisitesOf(const std::string& id) const {
    std::vector<std::string> out;
    int v = indexOf(id);
    if (v < 0) return out;
    for (EdgeNode* e = vertices_[v].in; e; e = e->next)
        out.push_back(vertices_[e->target].id);
    return out;
}

std::vector<std::string> Graph::dependentsOf(const std::string& id) const {
    std::vector<std::string> out;
    int v = indexOf(id);
    if (v < 0) return out;
    for (EdgeNode* e = vertices_[v].out; e; e = e->next)
        out.push_back(vertices_[e->target].id);
    return out;
}

// Post-order over in-edges: emit a vertex only after all its prerequisites.
void Graph::postOrderPrereqs(int v, std::vector<bool>& visited,
                             std::vector<std::string>& order) const {
    visited[v] = true;
    for (EdgeNode* e = vertices_[v].in; e; e = e->next) {
        if (!visited[e->target]) postOrderPrereqs(e->target, visited, order);
    }
    order.push_back(vertices_[v].id);
}

std::vector<std::string> Graph::prerequisiteChain(const std::string& id) const {
    std::vector<std::string> order;
    int start = indexOf(id);
    if (start < 0) return order;
    std::vector<bool> visited(vertexCount_, false);
    postOrderPrereqs(start, visited, order);
    order.pop_back();   // start vertex is last; drop it
    return order;
}

std::vector<std::string> Graph::bfs(const std::string& start) const {
    std::vector<std::string> order;
    int s = indexOf(start);
    if (s < 0) return order;
    int* queue = new int[vertexCount_];
    std::vector<bool> visited(vertexCount_, false);
    int head = 0;
    int tail = 0;
    queue[tail++] = s;
    visited[s] = true;
    while (head < tail) {
        int v = queue[head++];
        order.push_back(vertices_[v].id);
        for (EdgeNode* e = vertices_[v].out; e; e = e->next) {
            if (!visited[e->target]) {
                visited[e->target] = true;
                queue[tail++] = e->target;
            }
        }
    }
    delete[] queue;
    return order;
}

void Graph::dfsFrom(int v, std::vector<bool>& visited,
                    std::vector<std::string>& order) const {
    visited[v] = true;
    order.push_back(vertices_[v].id);
    for (EdgeNode* e = vertices_[v].out; e; e = e->next) {
        if (!visited[e->target]) dfsFrom(e->target, visited, order);
    }
}

std::vector<std::string> Graph::dfs(const std::string& start) const {
    std::vector<std::string> order;
    int s = indexOf(start);
    if (s < 0) return order;
    std::vector<bool> visited(vertexCount_, false);
    dfsFrom(s, visited, order);
    return order;
}

int Graph::vertexCount() const { return vertexCount_; }
int Graph::edgeCount() const { return edgeCount_; }

std::string Graph::adjacencyListText() const {
    std::string text;
    for (int i = 0; i < vertexCount_; ++i) {
        text += vertices_[i].id + " -> ";
        if (!vertices_[i].out) {
            text += "(none)";
        } else {
            bool first = true;
            for (EdgeNode* e = vertices_[i].out; e; e = e->next) {
                if (!first) text += ", ";
                text += vertices_[e->target].id;
                first = false;
            }
        }
        text += "\n";
    }
    return text;
}

#endif  // LEARNSMART_GRAPH_H
