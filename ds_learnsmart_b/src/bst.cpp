#ifndef LEARNSMART_BST_H
#define LEARNSMART_BST_H

#include <string>
#include <vector>

// One saved quiz attempt, keyed by its percentage score.
struct ScoreRecord {
    int attemptId;
    std::string topicId;
    double percent;
};

// Binary Search Tree ordered by quiz percentage.
// Equal scores go into the right subtree so left side is always strictly smaller.
class BST {
public:
    BST();
    ~BST();
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    void insert(const ScoreRecord& record);
    bool search(double percent) const;          // true if any record has this score
    bool remove(double percent);                // removes one matching record
    bool findMin(ScoreRecord& out) const;
    bool findMax(ScoreRecord& out) const;
    std::vector<ScoreRecord> inorder() const;   // sorted by percent
    std::vector<ScoreRecord> rangeQuery(double low, double high) const;  // inclusive
    int size() const;
    int height() const;                         // empty tree height = 0
    bool isEmpty() const;
    void clear();

private:
    struct Node {
        ScoreRecord data;
        Node* left;
        Node* right;
        explicit Node(const ScoreRecord& record)
            : data(record), left(nullptr), right(nullptr) {}
    };

    Node* root_;
    int size_;

    static void destroy(Node* node);
    static Node* insertNode(Node* node, const ScoreRecord& record);
    static Node* removeNode(Node* node, double percent, bool& removed);
    static Node* removeMinNode(Node* node);
    static Node* minNode(Node* node);
    static int heightOf(const Node* node);
    static void collectInorder(const Node* node, std::vector<ScoreRecord>& out);
    static void collectRange(const Node* node, double low, double high,
                             std::vector<ScoreRecord>& out);
};

// ---------- implementation ----------

BST::BST() : root_(nullptr), size_(0) {}

BST::~BST() { destroy(root_); }

void BST::destroy(Node* node) {
    if (!node) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void BST::clear() {
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}

// Equal keys go right, so every left-subtree key is strictly smaller.
BST::Node* BST::insertNode(Node* node, const ScoreRecord& record) {
    if (!node) return new Node(record);
    if (record.percent < node->data.percent)
        node->left = insertNode(node->left, record);
    else
        node->right = insertNode(node->right, record);
    return node;
}

void BST::insert(const ScoreRecord& record) {
    root_ = insertNode(root_, record);
    ++size_;
}

bool BST::search(double percent) const {
    const Node* cur = root_;
    while (cur) {
        if (percent == cur->data.percent) return true;
        cur = (percent < cur->data.percent) ? cur->left : cur->right;
    }
    return false;
}

BST::Node* BST::minNode(Node* node) {
    while (node->left) node = node->left;
    return node;
}

// Deletes the leftmost node and returns the new subtree root.
BST::Node* BST::removeMinNode(Node* node) {
    if (!node->left) {
        Node* right = node->right;
        delete node;
        return right;
    }
    node->left = removeMinNode(node->left);
    return node;
}

BST::Node* BST::removeNode(Node* node, double percent, bool& removed) {
    if (!node) return nullptr;
    if (percent < node->data.percent) {
        node->left = removeNode(node->left, percent, removed);
    } else if (percent > node->data.percent) {
        node->right = removeNode(node->right, percent, removed);
    } else {
        removed = true;
        if (!node->left) {                  // leaf or only right child
            Node* right = node->right;
            delete node;
            return right;
        }
        if (!node->right) {                 // only left child
            Node* left = node->left;
            delete node;
            return left;
        }
        // Two children: copy successor data, then delete the successor.
        node->data = minNode(node->right)->data;
        node->right = removeMinNode(node->right);
    }
    return node;
}

bool BST::remove(double percent) {
    bool removed = false;
    root_ = removeNode(root_, percent, removed);
    if (removed) --size_;
    return removed;
}

bool BST::findMin(ScoreRecord& out) const {
    if (!root_) return false;
    const Node* n = root_;
    while (n->left) n = n->left;
    out = n->data;
    return true;
}

bool BST::findMax(ScoreRecord& out) const {
    if (!root_) return false;
    const Node* n = root_;
    while (n->right) n = n->right;
    out = n->data;
    return true;
}

void BST::collectInorder(const Node* node, std::vector<ScoreRecord>& out) {
    if (!node) return;
    collectInorder(node->left, out);
    out.push_back(node->data);
    collectInorder(node->right, out);
}

std::vector<ScoreRecord> BST::inorder() const {
    std::vector<ScoreRecord> out;
    collectInorder(root_, out);
    return out;
}

// Skip subtrees that cannot contain values in [low, high].
void BST::collectRange(const Node* node, double low, double high,
                       std::vector<ScoreRecord>& out) {
    if (!node) return;
    if (low < node->data.percent) collectRange(node->left, low, high, out);
    if (node->data.percent >= low && node->data.percent <= high)
        out.push_back(node->data);
    if (high >= node->data.percent) collectRange(node->right, low, high, out);
}

std::vector<ScoreRecord> BST::rangeQuery(double low, double high) const {
    std::vector<ScoreRecord> out;
    collectRange(root_, low, high, out);
    return out;
}

int BST::heightOf(const Node* node) {
    if (!node) return 0;
    int l = heightOf(node->left);
    int r = heightOf(node->right);
    return 1 + (l > r ? l : r);
}

int BST::height() const { return heightOf(root_); }
int BST::size() const { return size_; }
bool BST::isEmpty() const { return size_ == 0; }

#endif  // LEARNSMART_BST_H
