#include "bplus_tree/BPlusTree.h"
#include "binomial_heap/BinomialHeap.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using std::size_t;
using std::vector;

static void testBPlusManualVariant22()
{
    BPlusTree tree(BPlusTree::manualConfig());
    const std::string keys = "FSQKCLHTVWMRNPABXYDZE";
    for (size_t i = 0; i < keys.size(); ++i)
        tree.insert(static_cast<int32_t>(keys[i]), static_cast<int32_t>(i + 1));

    const vector<BPlusTree::Key> expectedBefore = {
        'A','B','C','D','E','F','H','K','L','M','N','P','Q','R','S','T','V','W','X','Y','Z'
    };
    assert(tree.keysInOrder() == expectedBefore);
    assert(tree.size() == 21);

    const std::string del = "TCSP";
    for (char c : del)
        assert(tree.remove(static_cast<int32_t>(c)));

    const vector<BPlusTree::Key> expectedAfter = {
        'A','B','D','E','F','H','K','L','M','N','Q','R','V','W','X','Y','Z'
    };
    assert(tree.keysInOrder() == expectedAfter);
    assert(tree.size() == 17);

    BPlusTree::Value v = 0;
    assert(!tree.search('T', v));
    assert(!tree.search('C', v));
    assert(!tree.search('S', v));
    assert(!tree.search('P', v));
    assert(tree.search('A', v));
    assert(tree.search('Z', v));
}

static void testBPlusRandom()
{
    BPlusTree tree(BPlusTree::benchmarkConfig());
    std::mt19937 rng(22);
    std::uniform_int_distribution<int> dist(0, 20000);

    vector<unsigned char> present(20001, 0);
    vector<int> keys;

    for (int i = 0; i < 5000; ++i)
    {
        int k = dist(rng);
        if (!present[k]) { present[k] = 1; keys.push_back(k); }
        tree.insert(k, k * 10);
    }

    std::sort(keys.begin(), keys.end());
    auto got = tree.keysInOrder();
    vector<BPlusTree::Key> expected(keys.begin(), keys.end());
    assert(got == expected);

    std::shuffle(keys.begin(), keys.end(), rng);
    for (size_t i = 0; i < keys.size() / 2; ++i)
    {
        assert(tree.remove(keys[i]));
        present[keys[i]] = 0;
    }

    vector<int> remain;
    for (int k = 0; k <= 20000; ++k)
        if (present[k]) remain.push_back(k);
    got = tree.keysInOrder();
    expected.assign(remain.begin(), remain.end());
    assert(got == expected);

    // search checks
    BPlusTree::Value v = 0;
    for (int k : remain) assert(tree.search(k, v) && v == k * 10);
}

static void testHeapManual()
{
    BinomialHeap h;
    const int vals[] = {30,40,50,24,8,58,48,26,11,13};
    for (int v : vals) h.insert(v);

    int out = 0;
    assert(h.extractMin(out) && out == 8);
    assert(h.extractMin(out) && out == 11);
    assert(h.extractMin(out) && out == 13);
    assert(h.extractMin(out) && out == 24);
}

static void testHeapRandom()
{
    BinomialHeap h;
    std::mt19937 rng(22);
    std::uniform_int_distribution<int> dist(0, 100000);
    vector<int> vals;
    for (int i = 0; i < 2000; ++i)
    {
        int v = dist(rng);
        vals.push_back(v);
        h.insert(v);
    }
    std::sort(vals.begin(), vals.end());
    for (int v : vals)
    {
        int out = 0;
        assert(h.extractMin(out));
        assert(out == v);
    }
    assert(h.empty());
}

int main()
{
    testBPlusManualVariant22();
    testBPlusRandom();
    testHeapManual();
    testHeapRandom();
    std::cout << "All tests passed\n";
    return 0;
}
