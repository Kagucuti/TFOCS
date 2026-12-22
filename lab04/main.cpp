#include "AVL.h"
#include "BST.h"
#include "Benchmark.h"

#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using std::cout;
using std::size_t;
using std::string;
using std::vector;

namespace
{
    void printVector(const vector<int>& values)
    {
        for (size_t i = 0; i < values.size(); ++i)
        {
            if (i > 0)
                cout << ", ";
            cout << values[i];
        }
        cout << '\n';
    }

    void demonstrateVariant()
    {
        const vector<int> keys = {30, 40, 50, 24, 8, 58, 48, 26, 11, 13};
        AVL avl;

        cout << "=== Task 1: AVL build (variant 22) ===\n";
        cout << "Insert sequence: ";
        printVector(keys);
        cout << '\n';

        for (size_t i = 0; i < keys.size(); ++i)
        {
            avl.resetCounters();
            avl.insert(keys[i]);
            cout << "After inserting " << keys[i]
                 << " (visited=" << avl.lastVisited()
                 << ", rotations=" << avl.lastRotations() << ")\n";
            cout << avl.toAscii() << '\n';
        }

        cout << "=== Task 2: Range search [12; 45] ===\n";
        vector<int> found;
        vector<int> visited;
        avl.resetCounters();
        avl.rangeSearch(12, 45, found, visited);
        cout << "Visited nodes in order: ";
        printVector(visited);
        cout << "Keys in range [12;45]: ";
        printVector(found);
        cout << "Visited count: " << visited.size() << "\n\n";

        cout << "=== Task 3: Deletions 48, 40, 24 ===\n";
        const vector<int> toDelete = {48, 40, 24};
        for (size_t i = 0; i < toDelete.size(); ++i)
        {
            cout << "Before delete " << toDelete[i] << ":\n";
            cout << avl.toAscii();
            avl.resetCounters();
            const AVLDeleteResult result = avl.remove(toDelete[i]);
            cout << "Delete " << toDelete[i]
                 << ": removed=" << (result.removed ? "yes" : "no")
                 << ", visited=" << avl.lastVisited()
                 << ", rotations=" << result.rotations << '\n';
            cout << "After delete " << toDelete[i] << ":\n";
            cout << avl.toAscii() << '\n';
        }

        cout << "Inorder after deletions: ";
        vector<int> inorder;
        avl.inorderWalk(inorder);
        printVector(inorder);
        cout << "Height: " << avl.height() << "\n\n";
    }

    void demonstrateBst()
    {
        const vector<int> keys = {30, 40, 50, 24, 8, 58, 48, 26, 11, 13};
        BST bst;

        cout << "=== BST demo (same keys) ===\n";
        for (int key : keys)
            bst.insert(key);

        cout << bst.toAscii();
        vector<int> inorder;
        bst.inorderWalk(inorder);
        cout << "Inorder: ";
        printVector(inorder);

        bst.resetVisited();
        BSTNode* node = bst.search(26);
        cout << "Search(26): " << (node ? "found" : "not found")
             << ", visited=" << bst.lastVisited() << '\n';

        bst.resetVisited();
        BSTNode* succ = bst.successorByKey(26);
        cout << "Successor(26): " << (succ ? std::to_string(succ->key) : "none")
             << ", visited=" << bst.lastVisited() << '\n';

        bst.resetVisited();
        BSTNode* pred = bst.predecessorByKey(26);
        cout << "Predecessor(26): " << (pred ? std::to_string(pred->key) : "none")
             << ", visited=" << bst.lastVisited() << "\n\n";
    }

    void printBenchmark(const BenchmarkResult& result)
    {
        cout << "=== Benchmark (real run) ===\n";
        cout << "BST search avg visited: " << result.bst.search.visitedPerOp << '\n';
        cout << "BST insert avg visited: " << result.bst.insert.visitedPerOp << '\n';
        cout << "BST delete avg visited: " << result.bst.remove.visitedPerOp << '\n';
        cout << "BST height: " << result.bst.height << "\n\n";

        cout << "AVL search avg visited: " << result.avl.search.visitedPerOp << '\n';
        cout << "AVL insert avg visited: " << result.avl.insert.visitedPerOp << '\n';
        cout << "AVL delete avg visited: " << result.avl.remove.visitedPerOp << '\n';
        cout << "AVL insert avg rotations: " << result.avl.insert.rotationsPerOp << '\n';
        cout << "AVL delete avg rotations: " << result.avl.remove.rotationsPerOp << '\n';
        cout << "AVL height: " << result.avl.height << '\n';
    }
}

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    string mode = "all";
    if (argc > 1)
        mode = argv[1];

    if (mode == "all" || mode == "demo")
    {
        demonstrateVariant();
        demonstrateBst();
    }

    if (mode == "all" || mode == "bench")
    {
        const BenchmarkResult result = runBenchmark(1000000, 200000, 10, 22);
        saveBenchmarkCsv(result, "lab04_benchmark.csv");
        printBenchmark(result);
        cout << "CSV: lab04_benchmark.csv\n";
    }

    return 0;
}
