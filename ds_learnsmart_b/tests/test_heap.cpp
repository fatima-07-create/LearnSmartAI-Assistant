#include "max_heap.cpp"
#include "test_framework.h"

static HeapEntry e(const std::string& id, double priority) {
    return HeapEntry{id, priority};
}

// Extracts everything and returns the topic ids in extraction order.
static std::string drain(MaxHeap& h) {
    std::string s;
    HeapEntry x;
    while (h.extractMax(x)) {
        if (!s.empty()) s += ",";
        s += x.topicId;
        CHECK(h.isValidHeap());
    }
    return s;
}

int main() {
    {  // empty heap
        MaxHeap h;
        HeapEntry x;
        CHECK(h.isEmpty());
        CHECK(!h.peekMax(x));
        CHECK(!h.extractMax(x));
    }
    {  // insert then peek and extract in priority order
        MaxHeap h;
        h.insert(e("a", 30));
        h.insert(e("b", 80));
        h.insert(e("c", 50));
        h.insert(e("d", 10));
        h.insert(e("e", 65));
        HeapEntry x;
        CHECK(h.peekMax(x));
        CHECK_EQ(x.topicId, std::string("b"));
        CHECK_EQ(h.size(), 5);
        CHECK(h.isValidHeap());
        CHECK_EQ(drain(h), std::string("b,e,c,a,d"));
        CHECK(h.isEmpty());
    }
    {  // equal priorities: smaller topic id goes first
        MaxHeap h;
        h.insert(e("zeta", 50));
        h.insert(e("alpha", 50));
        h.insert(e("mid", 50));
        CHECK_EQ(drain(h), std::string("alpha,mid,zeta"));
    }
    {  // bottom-up build (heapify)
        HeapEntry items[] = {e("a", 5), e("b", 9), e("c", 1), e("d", 7), e("e", 3), e("f", 8)};
        MaxHeap h(2);
        h.buildHeap(items, 6);
        CHECK_EQ(h.size(), 6);
        CHECK(h.isValidHeap());
        CHECK_EQ(drain(h), std::string("b,f,d,a,e,c"));
    }
    {  // growing past the initial capacity keeps the heap valid
        MaxHeap h(2);
        for (int i = 0; i < 10; ++i) h.insert(e("t" + std::to_string(i), i * 10));
        CHECK_EQ(h.size(), 10);
        CHECK(h.capacity() >= 10);
        CHECK(h.isValidHeap());
        HeapEntry x;
        h.peekMax(x);
        CHECK_EQ(x.priority, 90.0);
        CHECK_EQ(drain(h), std::string("t9,t8,t7,t6,t5,t4,t3,t2,t1,t0"));
    }
    {  // array view for the Inspector: root is the maximum
        MaxHeap h;
        h.insert(e("low", 1));
        h.insert(e("high", 9));
        CHECK_EQ(h.at(0).topicId, std::string("high"));
    }
    return finishTests("Heap");
}
