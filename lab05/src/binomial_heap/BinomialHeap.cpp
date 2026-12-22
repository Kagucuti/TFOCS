#include "binomial_heap/BinomialHeap.h"
#include <limits>

BinomialHeap::~BinomialHeap() { clear(head); }

void BinomialHeap::clear(HeapNode* node)
{
    while (node != nullptr)
    {
        clear(node->child);
        HeapNode* next = node->sibling;
        delete node;
        node = next;
    }
}

void BinomialHeap::resetCounters() const { stats = Counters{}; }
Counters BinomialHeap::counters() const { return stats; }
bool BinomialHeap::empty() const { return head == nullptr; }

void BinomialHeap::linkTrees(HeapNode* y, HeapNode* z)
{
    // make y child of z
    y->parent = z;
    y->sibling = z->child;
    z->child = y;
    ++z->degree;
}

HeapNode* BinomialHeap::mergeRoots(HeapNode* a, HeapNode* b)
{
    if (a == nullptr) return b;
    if (b == nullptr) return a;

    HeapNode* newHead = nullptr;
    HeapNode* tail = nullptr;

    while (a != nullptr && b != nullptr)
    {
        HeapNode* next = nullptr;
        if (a->degree <= b->degree) { next = a; a = a->sibling; }
        else { next = b; b = b->sibling; }
        if (newHead == nullptr) { newHead = next; tail = next; }
        else { tail->sibling = next; tail = next; }
    }
    if (tail != nullptr) tail->sibling = (a != nullptr ? a : b);
    return newHead;
}

HeapNode* BinomialHeap::unionHeaps(HeapNode* a, HeapNode* b)
{
    HeapNode* newHead = mergeRoots(a, b);
    if (newHead == nullptr) return nullptr;

    HeapNode* prev = nullptr;
    HeapNode* curr = newHead;
    HeapNode* next = curr->sibling;

    while (next != nullptr)
    {
        if ((curr->degree != next->degree) || 
            (next->sibling != nullptr && next->sibling->degree == curr->degree))
        {
            prev = curr;
            curr = next;
        }
        else
        {
            if (curr->key <= next->key)
            {
                curr->sibling = next->sibling;
                linkTrees(next, curr);
                ++stats.rotationsOrLinks;
            }
            else
            {
                if (prev == nullptr) newHead = next;
                else prev->sibling = next;
                linkTrees(curr, next);
                ++stats.rotationsOrLinks;
                curr = next;
            }
        }
        next = curr->sibling;
    }
    return newHead;
}

HeapNode* BinomialHeap::insert(std::int32_t key)
{
    HeapNode* node = new HeapNode(key);
    head = unionHeaps(head, node);
    return node;
}

bool BinomialHeap::getMin(std::int32_t& out) const
{
    if (head == nullptr) return false;
    const HeapNode* minNode = head;
    const HeapNode* cur = head->sibling;
    while (cur != nullptr)
    {
        if (cur->key < minNode->key) minNode = cur;
        cur = cur->sibling;
    }
    out = minNode->key;
    return true;
}

bool BinomialHeap::extractMin(std::int32_t& out)
{
    if (head == nullptr) return false;

    HeapNode* minPrev = nullptr;
    HeapNode* minNode = head;
    HeapNode* prev = head;
    HeapNode* cur = head->sibling;
    while (cur != nullptr)
    {
        if (cur->key < minNode->key)
        {
            minNode = cur;
            minPrev = prev;
        }
        prev = cur;
        cur = cur->sibling;
    }

    out = minNode->key;

    if (minPrev == nullptr) head = minNode->sibling;
    else minPrev->sibling = minNode->sibling;

    // reverse minNode children
    HeapNode* child = minNode->child;
    HeapNode* rev = nullptr;
    while (child != nullptr)
    {
        HeapNode* next = child->sibling;
        child->sibling = rev;
        child->parent = nullptr;
        rev = child;
        child = next;
    }

    head = unionHeaps(head, rev);
    delete minNode;
    return true;
}

void BinomialHeap::decreaseKey(HeapNode* node, std::int32_t newKey)
{
    if (node == nullptr || newKey > node->key) return;
    node->key = newKey;
    HeapNode* y = node;
    HeapNode* z = y->parent;
    while (z != nullptr && y->key < z->key)
    {
        std::int32_t tmp = y->key;
        y->key = z->key;
        z->key = tmp;
        y = z;
        z = y->parent;
    }
}

bool BinomialHeap::remove(HeapNode* node, std::int32_t& out)
{
    if (node == nullptr) return false;
    decreaseKey(node, std::numeric_limits<std::int32_t>::min());
    std::int32_t minVal = 0;
    const bool ok = extractMin(minVal);
    if (ok) out = minVal;
    return ok;
}
