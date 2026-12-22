#include "Benchmark.h"

#include "AVL.h"
#include "BST.h"
#include <stdexcept>
#include <algorithm>
#include <cstddef>
#include <fstream>
#include <random>
#include <vector>

using std::mt19937;
using std::ofstream;
using std::size_t;
using std::uniform_int_distribution;
using std::vector;

namespace
{
    struct Presence
    {
        vector<unsigned char> mark;
        vector<int> items;

        explicit Presence(size_t maxValue)
            : mark(maxValue + 1, 0)
        {
            items.reserve(maxValue + 1);
        }

        bool has(int value) const
        {
            return mark[static_cast<size_t>(value)] != 0;
        }

        void add(int value)
        {
            if (has(value))
                return;
            mark[static_cast<size_t>(value)] = 1;
            items.push_back(value);
        }

        void erase(int value)
        {
            if (!has(value))
                return;

            mark[static_cast<size_t>(value)] = 0;
            for (size_t i = 0; i < items.size(); ++i)
            {
                if (items[i] == value)
                {
                    items[i] = items.back();
                    items.pop_back();
                    return;
                }
            }
        }

        int randomPresent(mt19937& rng) const
        {
            uniform_int_distribution<size_t> dist(0, items.size() - 1);
            return items[dist(rng)];
        }

        int randomMissing(mt19937& rng, int maxValue) const
        {
            uniform_int_distribution<int> dist(0, maxValue);
            int value = dist(rng);
            while (has(value))
                value = dist(rng);
            return value;
        }
    };

    struct Totals
    {
        double searchVisited = 0.0;
        double insertVisited = 0.0;
        double removeVisited = 0.0;

        double insertRotations = 0.0;
        double removeRotations = 0.0;

        size_t searchOps = 0;
        size_t insertOps = 0;
        size_t removeOps = 0;

        double height = 0.0;
    };

    void addRun(const Totals& run, TreeStats& stats)
    {
        if (run.searchOps > 0)
            stats.search.visitedPerOp += run.searchVisited / static_cast<double>(run.searchOps);
        if (run.insertOps > 0)
        {
            stats.insert.visitedPerOp += run.insertVisited / static_cast<double>(run.insertOps);
            stats.insert.rotationsPerOp += run.insertRotations / static_cast<double>(run.insertOps);
        }
        if (run.removeOps > 0)
        {
            stats.remove.visitedPerOp += run.removeVisited / static_cast<double>(run.removeOps);
            stats.remove.rotationsPerOp += run.removeRotations / static_cast<double>(run.removeOps);
        }
        stats.height += run.height;
    }

    void average(TreeStats& stats, size_t runs)
    {
        const double d = static_cast<double>(runs);
        stats.search.visitedPerOp /= d;
        stats.insert.visitedPerOp /= d;
        stats.insert.rotationsPerOp /= d;
        stats.remove.visitedPerOp /= d;
        stats.remove.rotationsPerOp /= d;
        stats.height /= d;
    }
}

BenchmarkResult runBenchmark(size_t initialSize,
                             size_t operations,
                             size_t runs,
                             unsigned seed)
{
    BenchmarkResult result;

    for (size_t run = 0; run < runs; ++run)
    {
        mt19937 rng(seed + static_cast<unsigned>(run * 101));
        uniform_int_distribution<int> valueDist(0, static_cast<int>(initialSize * 10));
        uniform_int_distribution<int> opDist(0, 2);

        Presence presence(initialSize * 10);
        BST bst;
        AVL avl;

        while (presence.items.size() < initialSize)
        {
            const int value = valueDist(rng);
            if (presence.has(value))
                continue;

            presence.add(value);
            bst.resetVisited();
            avl.resetCounters();
            bst.insert(value);
            avl.insert(value);
        }

        Totals bstTotals;
        Totals avlTotals;

        for (size_t i = 0; i < operations; ++i)
        {
            int op = opDist(rng);

            if (op == 2 && presence.items.empty())
                op = 1;
            if (op == 1 && presence.items.size() >= static_cast<size_t>(initialSize * 10))
                op = 0;

            if (op == 0)
            {
                int key = 0;
                if (!presence.items.empty() && (rng() % 2 == 0))
                    key = presence.randomPresent(rng);
                else
                    key = presence.randomMissing(rng, static_cast<int>(initialSize * 10));

                bst.resetVisited();
                avl.resetCounters();

                const bool bstFound = bst.search(key);
                const bool avlFound = avl.search(key);

                if (bstFound != avlFound)
                    throw std::runtime_error(
                        "BST and AVL produced different search results."
                    );

                bstTotals.searchVisited += static_cast<double>(bst.lastVisited());
                avlTotals.searchVisited += static_cast<double>(avl.lastVisited());

                ++bstTotals.searchOps;
                ++avlTotals.searchOps;
            }
            else if (op == 1)
            {
                const int key = presence.randomMissing(rng, static_cast<int>(initialSize * 10));

                bst.resetVisited();
                avl.resetCounters();

                const bool bstInserted = bst.insert(key);
                const bool avlInserted = avl.insert(key);

                if (bstInserted != avlInserted)
                    throw std::runtime_error(
                        "BST and AVL produced different insertion results."
                    );

                if (bstInserted)
                {
                    presence.add(key);
                    bstTotals.insertVisited += static_cast<double>(bst.lastVisited());
                    avlTotals.insertVisited += static_cast<double>(avl.lastVisited());
                    avlTotals.insertRotations += static_cast<double>(avl.lastRotations());
                    ++bstTotals.insertOps;
                    ++avlTotals.insertOps;
                }
            }
            else
            {
                const int key = presence.randomPresent(rng);

                bst.resetVisited();
                avl.resetCounters();

                const bool bstRemoved = bst.remove(key);
                const AVLDeleteResult avlRemoved = avl.remove(key);

                if (bstRemoved != avlRemoved.removed)
                    throw std::runtime_error(
                        "BST and AVL produced different deletion results."
                    );

                if (bstRemoved)
                {
                    presence.erase(key);
                    bstTotals.removeVisited += static_cast<double>(bst.lastVisited());
                    avlTotals.removeVisited += static_cast<double>(avl.lastVisited());
                    avlTotals.removeRotations += static_cast<double>(avlRemoved.rotations);
                    ++bstTotals.removeOps;
                    ++avlTotals.removeOps;
                }
            }
        }

        bstTotals.height = static_cast<double>(bst.height());
        avlTotals.height = static_cast<double>(avl.height());

        addRun(bstTotals, result.bst);
        addRun(avlTotals, result.avl);
    }

    average(result.bst, runs);
    average(result.avl, runs);
    return result;
}

void saveBenchmarkCsv(const BenchmarkResult& result, const char* path)
{
    ofstream out(path);
    out << "tree,operation,avg_visited_nodes,avg_rotations,height\n";
    out << "BST,search," << result.bst.search.visitedPerOp << ",0," << result.bst.height << '\n';
    out << "BST,insert," << result.bst.insert.visitedPerOp << ",0," << result.bst.height << '\n';
    out << "BST,delete," << result.bst.remove.visitedPerOp << ",0," << result.bst.height << '\n';
    out << "AVL,search," << result.avl.search.visitedPerOp << ",0," << result.avl.height << '\n';
    out << "AVL,insert," << result.avl.insert.visitedPerOp << ',' << result.avl.insert.rotationsPerOp << ',' << result.avl.height << '\n';
    out << "AVL,delete," << result.avl.remove.visitedPerOp << ',' << result.avl.remove.rotationsPerOp << ',' << result.avl.height << '\n';
}