#ifndef LEARNSMART_MAX_HEAP_H
#define LEARNSMART_MAX_HEAP_H

#include <string>

// One revision candidate. Higher priority is revised first.
struct HeapEntry {
    std::string topicId;
    double priority;
};

// Array-backed max heap.
// Ties are broken by smaller topicId so the order stays deterministic.
class MaxHeap {
public:
    explicit MaxHeap(int initialCapacity = 8);
    ~MaxHeap();
    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;

    void insert(const HeapEntry& entry);
    bool peekMax(HeapEntry& out) const;
    bool extractMax(HeapEntry& out);
    void buildHeap(const HeapEntry* items, int count);   // bottom-up heapify
    bool isEmpty() const;
    int size() const;
    int capacity() const;
    const HeapEntry& at(int index) const;                // raw access for Inspector
    bool isValidHeap() const;
    void clear();

    // true if a should come out before b.
    static bool higherPriority(const HeapEntry& a, const HeapEntry& b);

private:
    HeapEntry* data_;
    int size_;
    int capacity_;

    void grow();
    void heapifyUp(int index);
    void heapifyDown(int index);
};

// ---------- implementation ----------

MaxHeap::MaxHeap(int initialCapacity)
    : data_(nullptr), size_(0), capacity_(initialCapacity > 0 ? initialCapacity : 8) {
    data_ = new HeapEntry[capacity_];
}

MaxHeap::~MaxHeap() { delete[] data_; }

bool MaxHeap::higherPriority(const HeapEntry& a, const HeapEntry& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    return a.topicId < b.topicId;
}

void MaxHeap::grow() {
    int newCapacity = capacity_ * 2;
    HeapEntry* bigger = new HeapEntry[newCapacity];
    for (int i = 0; i < size_; ++i) bigger[i] = data_[i];
    delete[] data_;
    data_ = bigger;
    capacity_ = newCapacity;
}

// New item goes at the end and bubbles up while it beats its parent.
void MaxHeap::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!higherPriority(data_[index], data_[parent])) break;
        HeapEntry tmp = data_[index];
        data_[index] = data_[parent];
        data_[parent] = tmp;
        index = parent;
    }
}

// Root is replaced; sink it, always swapping with the stronger child.
void MaxHeap::heapifyDown(int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;
        if (left < size_ && higherPriority(data_[left], data_[best])) best = left;
        if (right < size_ && higherPriority(data_[right], data_[best])) best = right;
        if (best == index) break;
        HeapEntry tmp = data_[index];
        data_[index] = data_[best];
        data_[best] = tmp;
        index = best;
    }
}

void MaxHeap::insert(const HeapEntry& entry) {
    if (size_ == capacity_) grow();
    data_[size_] = entry;
    heapifyUp(size_);
    ++size_;
}

bool MaxHeap::peekMax(HeapEntry& out) const {
    if (size_ == 0) return false;
    out = data_[0];
    return true;
}

bool MaxHeap::extractMax(HeapEntry& out) {
    if (size_ == 0) return false;
    out = data_[0];
    data_[0] = data_[size_ - 1];
    --size_;
    if (size_ > 0) heapifyDown(0);
    return true;
}

void MaxHeap::buildHeap(const HeapEntry* items, int count) {
    clear();
    while (capacity_ < count) grow();
    for (int i = 0; i < count; ++i) data_[i] = items[i];
    size_ = count;
    for (int i = size_ / 2 - 1; i >= 0; --i) heapifyDown(i);
}

bool MaxHeap::isEmpty() const { return size_ == 0; }
int MaxHeap::size() const { return size_; }
int MaxHeap::capacity() const { return capacity_; }
const HeapEntry& MaxHeap::at(int index) const { return data_[index]; }

bool MaxHeap::isValidHeap() const {
    for (int i = 1; i < size_; ++i) {
        int parent = (i - 1) / 2;
        if (higherPriority(data_[i], data_[parent])) return false;
    }
    return true;
}

void MaxHeap::clear() { size_ = 0; }

#endif  // LEARNSMART_MAX_HEAP_H
