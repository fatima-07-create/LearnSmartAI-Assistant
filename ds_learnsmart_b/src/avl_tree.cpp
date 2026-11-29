#ifndef LEARNSMART_AVL_TREE_H
#define LEARNSMART_AVL_TREE_H

#include <string>
#include <vector>
#include <algorithm>

// One entry in the topic catalogue.
struct Topic {
    std::string id;           // unique key, e.g. "avl_trees"
    std::string name;         // display name, e.g. "AVL Trees"
    std::string difficulty;   // beginner / intermediate / advanced
    std::string description;
};

// Self-balancing BST keyed by topic id.
// Balance factor = height(left) - height(right). Kept in {-1, 0, 1}.
class AVLTree {
public:
    AVLTree();
    ~AVLTree();
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(const Topic& topic);            // false if id already exists
    bool remove(const std::string& id);         // false if id does not exist
    bool search(const std::string& id, Topic& out) const;
    bool contains(const std::string& id) const;
    int balanceFactor(const std::string& id) const;  // 0 if missing
    int height() const;
    int size() const;
    bool isEmpty() const;
    std::vector<Topic> inorder() const;         // sorted by id
    // Rotations done by the most recent insert or remove: "LL", "RR", "LR", "RL"
    const std::vector<std::string>& lastRotations() const;
    void clear();

private:
    struct Node {
        Topic data;
        Node* left;
        Node* right;
        int height;
        explicit Node(const Topic& topic)
            : data(topic), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root_;
    int size_;
    std::vector<std::string> rotationLog_;

    static int heightOf(const Node* n);
    static int balanceOf(const Node* n);
    static void updateHeight(Node* n);
    static void destroy(Node* n);
    static Node* rotateRight(Node* y);
    static Node* rotateLeft(Node* x);
    static Node* minNode(Node* n);
    static const Node* findNode(const Node* n, const std::string& id);
    static void collectInorder(const Node* n, std::vector<Topic>& out);

    Node* rebalance(Node* n);
    Node* insertNode(Node* n, const Topic& topic, bool& inserted);
    Node* removeNode(Node* n, const std::string& id, bool& removed);
};

// ---------- implementation ----------

AVLTree::AVLTree() : root_(nullptr), size_(0) {}

AVLTree::~AVLTree() { destroy(root_); }

void AVLTree::destroy(Node* n) {
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

void AVLTree::clear() {
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
    rotationLog_.clear();
}

int AVLTree::heightOf(const Node* n) { return n ? n->height : 0; }

int AVLTree::balanceOf(const Node* n) {
    return n ? heightOf(n->left) - heightOf(n->right) : 0;
}

void AVLTree::updateHeight(Node* n) {
    n->height = 1 + std::max(heightOf(n->left), heightOf(n->right));
}

// Right rotation: x (y->left) becomes the new root of this subtree.
AVLTree::Node* AVLTree::rotateRight(Node* y) {
    Node* x = y->left;
    Node* b = x->right;
    x->right = y;
    y->left = b;
    updateHeight(y);
    updateHeight(x);
    return x;
}

// Left rotation: y (x->right) becomes the new root of this subtree.
AVLTree::Node* AVLTree::rotateLeft(Node* x) {
    Node* y = x->right;
    Node* b = y->left;
    y->left = x;
    x->right = b;
    updateHeight(x);
    updateHeight(y);
    return y;
}

// Fix AVL property at n after a change in one of its subtrees.
AVLTree::Node* AVLTree::rebalance(Node* n) {
    updateHeight(n);
    int bf = balanceOf(n);
    if (bf > 1) {                       // left-heavy
        if (balanceOf(n->left) >= 0) {
            rotationLog_.push_back("LL");
            return rotateRight(n);
        }
        rotationLog_.push_back("LR");
        n->left = rotateLeft(n->left);
        return rotateRight(n);
    }
    if (bf < -1) {                      // right-heavy
        if (balanceOf(n->right) <= 0) {
            rotationLog_.push_back("RR");
            return rotateLeft(n);
        }
        rotationLog_.push_back("RL");
        n->right = rotateRight(n->right);
        return rotateLeft(n);
    }
    return n;
}

AVLTree::Node* AVLTree::insertNode(Node* n, const Topic& topic, bool& inserted) {
    if (!n) {
        inserted = true;
        return new Node(topic);
    }
    if (topic.id < n->data.id) {
        n->left = insertNode(n->left, topic, inserted);
    } else if (topic.id > n->data.id) {
        n->right = insertNode(n->right, topic, inserted);
    } else {
        inserted = false;               // duplicate id: no change
        return n;
    }
    return rebalance(n);
}

bool AVLTree::insert(const Topic& topic) {
    rotationLog_.clear();
    bool inserted = false;
    root_ = insertNode(root_, topic, inserted);
    if (inserted) ++size_;
    return inserted;
}

AVLTree::Node* AVLTree::minNode(Node* n) {
    while (n->left) n = n->left;
    return n;
}

AVLTree::Node* AVLTree::removeNode(Node* n, const std::string& id, bool& removed) {
    if (!n) return nullptr;
    if (id < n->data.id) {
        n->left = removeNode(n->left, id, removed);
    } else if (id > n->data.id) {
        n->right = removeNode(n->right, id, removed);
    } else {
        removed = true;
        if (!n->left || !n->right) {    // zero or one child
            Node* child = n->left ? n->left : n->right;
            delete n;
            return child;
        }
        // Two children: copy successor, then delete the successor node.
        Node* successor = minNode(n->right);
        std::string key = successor->data.id;
        n->data = successor->data;
        bool ignored = false;
        n->right = removeNode(n->right, key, ignored);
    }
    return rebalance(n);
}

bool AVLTree::remove(const std::string& id) {
    rotationLog_.clear();
    bool removed = false;
    root_ = removeNode(root_, id, removed);
    if (removed) --size_;
    return removed;
}

const AVLTree::Node* AVLTree::findNode(const Node* n, const std::string& id) {
    while (n) {
        if (id == n->data.id) return n;
        n = (id < n->data.id) ? n->left : n->right;
    }
    return nullptr;
}

bool AVLTree::search(const std::string& id, Topic& out) const {
    const Node* n = findNode(root_, id);
    if (!n) return false;
    out = n->data;
    return true;
}

bool AVLTree::contains(const std::string& id) const {
    return findNode(root_, id) != nullptr;
}

int AVLTree::balanceFactor(const std::string& id) const {
    const Node* n = findNode(root_, id);
    return n ? balanceOf(n) : 0;
}

void AVLTree::collectInorder(const Node* n, std::vector<Topic>& out) {
    if (!n) return;
    collectInorder(n->left, out);
    out.push_back(n->data);
    collectInorder(n->right, out);
}

std::vector<Topic> AVLTree::inorder() const {
    std::vector<Topic> out;
    collectInorder(root_, out);
    return out;
}

int AVLTree::height() const { return heightOf(root_); }
int AVLTree::size() const { return size_; }
bool AVLTree::isEmpty() const { return size_ == 0; }
const std::vector<std::string>& AVLTree::lastRotations() const { return rotationLog_; }

#endif  // LEARNSMART_AVL_TREE_H
