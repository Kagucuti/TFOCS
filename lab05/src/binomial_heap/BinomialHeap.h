#pragma once
#include "common/Statistics.h"
#include <cstddef>
#include <cstdint>

struct HeapNode
{
    std::int32_t key = 0;
    std::size_t degree = 0;
    HeapNode* parent = nullptr;
    HeapNode* child = nullptr;
    HeapNode* sibling = nullptr;
    explicit HeapNode(std::int32_t k): key(k) {}
};

class BinomialHeap
{
public:
    BinomialHeap() = default;
    ~BinomialHeap();
    BinomialHeap(const BinomialHeap&) = delete;
    BinomialHeap& operator=(const BinomialHeap&) = delete;

    HeapNode* insert(std::int32_t key);
    bool getMin(std::int32_t& out) const;
    bool extractMin(std::int32_t& out);
    void decreaseKey(HeapNode* node, std::int32_t newKey);
    bool remove(HeapNode* node, std::int32_t& out);
    bool empty() const;
    void resetCounters() const;
    Counters counters() const;

private:
    HeapNode* head = nullptr;
    mutable Counters stats;
    static HeapNode* mergeRoots(HeapNode* a, HeapNode* b);
    static void linkTrees(HeapNode* y, HeapNode* z);
    HeapNode* unionHeaps(HeapNode* a, HeapNode* b);
    void clear(HeapNode* node);
};
