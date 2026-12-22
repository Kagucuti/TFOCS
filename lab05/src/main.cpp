#include "benchmarks/HeapBenchmark.h"
#include "benchmarks/TreeBenchmark.h"
#include "binomial_heap/BinomialHeap.h"
#include "bplus_tree/BPlusTree.h"

#include <iostream>
#include <string>
#include <vector>

using std::cout;
using std::string;
using std::vector;

static char toChar(int k) { return static_cast<char>(k); }

static void printKeys(const vector<BPlusTree::Key>& keys)
{
    for (size_t i = 0; i < keys.size(); ++i)
    {
        if (i) cout << ' ';
        cout << toChar(keys[i]);
    }
    cout << '\n';
}

static void demoBPlus()
{
    cout << "=== B+ Tree manual (variant 22, m=6) ===\n";
    BPlusTree tree(BPlusTree::manualConfig());
    const string keys = "FSQKCLHTVWMRNPABXYDZE";
    for (size_t i = 0; i < keys.size(); ++i)
    {
        tree.insert(static_cast<int>(keys[i]), static_cast<int>(i + 1));
        cout << "Insert " << keys[i] << " | size=" << tree.size() << " height=" << tree.height() << "\n";
        cout << tree.toString() << "\n";
    }
    cout << "Inorder: "; printKeys(tree.keysInOrder()); cout << "\n";

    const string del = "TCSP";
    for (char c : del)
    {
        bool ok = tree.remove(static_cast<int>(c));
        cout << "Delete " << c << " ok=" << (ok ? "yes" : "no") << " | size=" << tree.size() << " height=" << tree.height() << "\n";
        cout << tree.toString() << "\n";
        cout << "Inorder: "; printKeys(tree.keysInOrder()); cout << "\n";
    }
}

static void demoHeap()
{
    cout << "=== Binomial Heap manual ===\n";
    BinomialHeap h;
    const int vals[] = {30,40,50,24,8,58,48,26,11,13};
    for (int v : vals)
    {
        h.insert(v);
        cout << "Insert " << v << "\n";
    }
    for (int i = 1; i <= 3; ++i)
    {
        int out = 0;
        bool ok = h.extractMin(out);
        cout << "ExtractMin #" << i << ": " << (ok ? std::to_string(out) : string("none")) << "\n";
    }
    cout << "\n";
}

int main(int argc, char* argv[])
{
    string mode = "demo";
    if (argc > 1) mode = argv[1];

    if (mode == "demo" || mode == "all")
    {
        demoBPlus();
        demoHeap();
    }

    if (mode == "bench" || mode == "all")
    {
        const auto tree = runTreeBenchmark(1000000, 200000, 10, 22);
        saveTreeBenchmarkCsv(tree, "lab05_tree_benchmark.csv");
        cout << "=== B+ Tree benchmark (1,000,000 initial, 200,000 ops, 10 runs) ===\n";
        cout << "Search:  ms=" << tree.avgSearchMs << " visited=" << tree.avgSearchVisited << " reads=" << tree.avgSearchReads << " writes=" << tree.avgSearchWrites << "\n";
        cout << "Insert:  ms=" << tree.avgInsertMs << " visited=" << tree.avgInsertVisited << " reads=" << tree.avgInsertReads << " writes=" << tree.avgInsertWrites << "\n";
        cout << "Delete:  ms=" << tree.avgDeleteMs << " visited=" << tree.avgDeleteVisited << " reads=" << tree.avgDeleteReads << " writes=" << tree.avgDeleteWrites << "\n";
        cout << "Avg height (levels): " << tree.avgHeight << "\n\n";

        const auto heap = runHeapBenchmark(1000000, 200000, 10, 22);
        saveHeapBenchmarkCsv(heap, "lab05_heap_benchmark.csv");
        cout << "=== Binomial Heap benchmark (1,000,000 initial, 200,000 ops, 10 runs) ===\n";
        cout << "Insert:     ms=" << heap.avgInsertMs << " links=" << heap.avgInsertLinks << "\n";
        cout << "ExtractMin: ms=" << heap.avgExtractMinMs << " links=" << heap.avgExtractMinLinks << "\n";
    }

    return 0;
}
