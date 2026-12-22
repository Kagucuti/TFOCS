#include "benchmarks/TreeBenchmark.h"
#include "bplus_tree/BPlusTree.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <random>
#include <vector>

using std::size_t;
using std::vector;

namespace {
struct Presence {
    std::vector<unsigned char> mark;
    std::vector<int> items;
    explicit Presence(size_t maxValue) : mark(maxValue + 1, 0) { items.reserve(maxValue + 1); }
    bool has(int v) const { return mark[(size_t)v] != 0; }
    void add(int v) { if (has(v)) return; mark[(size_t)v] = 1; items.push_back(v); }
    void erase(int v) {
        if (!has(v)) return;
        mark[(size_t)v] = 0;
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i] == v) { items[i] = items.back(); items.pop_back(); return; }
        }
    }
    int randomPresent(std::mt19937& rng) const {
        std::uniform_int_distribution<size_t> d(0, items.size() - 1);
        return items[d(rng)];
    }
    int randomMissing(std::mt19937& rng, int maxValue) const {
        std::uniform_int_distribution<int> d(0, maxValue);
        int v = d(rng);
        while (has(v)) v = d(rng);
        return v;
    }
};
}

TreeBenchResult runTreeBenchmark(size_t initialSize, size_t operations, size_t runs, unsigned seed)
{
    TreeBenchResult avg;
    for (size_t run = 0; run < runs; ++run)
    {
        std::mt19937 rng(seed + static_cast<unsigned>(run * 101));
        const int maxValue = static_cast<int>(initialSize * 10);
        std::uniform_int_distribution<int> valueDist(0, maxValue);
        std::uniform_int_distribution<int> opDist(0, 2);

        Presence presence((size_t)maxValue);
        BPlusTree tree(BPlusTree::benchmarkConfig());

        while (presence.items.size() < initialSize)
        {
            int v = valueDist(rng);
            if (presence.has(v)) continue;
            presence.add(v);
            tree.insert(v, static_cast<std::int64_t>(v) * 10);
        }

        double sMs=0, iMs=0, dMs=0;
        size_t sOps=0,iOps=0,dOps=0;
        size_t sVis=0,iVis=0,dVis=0;
        size_t sR=0,sW=0,iR=0,iW=0,dR=0,dW=0;
        volatile std::int64_t sink = 0;

        for (size_t i = 0; i < operations; ++i)
        {
            int op = opDist(rng);
            if (op == 2 && presence.items.empty()) op = 1;
            if (op == 1 && presence.items.size() >= (size_t)maxValue) op = 0;

            if (op == 0)
            {
                int key = (!presence.items.empty() && (rng() % 2 == 0)) ? presence.randomPresent(rng) : presence.randomMissing(rng, maxValue);
                BPlusTree::Value out = 0;
                tree.resetCounters();
                auto t1 = std::chrono::high_resolution_clock::now();
                bool found = tree.search(key, out);
                auto t2 = std::chrono::high_resolution_clock::now();
                sMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
                const auto c = tree.counters();
                sVis += c.visitedNodes; sR += c.diskReads; sW += c.diskWrites; ++sOps;
                if (found) sink += out;
            }
            else if (op == 1)
            {
                int key = presence.randomMissing(rng, maxValue);
                tree.resetCounters();
                auto t1 = std::chrono::high_resolution_clock::now();
                tree.insert(key, static_cast<std::int64_t>(key) * 10);
                auto t2 = std::chrono::high_resolution_clock::now();
                iMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
                const auto c = tree.counters();
                iVis += c.visitedNodes; iR += c.diskReads; iW += c.diskWrites; ++iOps;
                presence.add(key);
            }
            else
            {
                int key = presence.randomPresent(rng);
                tree.resetCounters();
                auto t1 = std::chrono::high_resolution_clock::now();
                bool ok = tree.remove(key);
                auto t2 = std::chrono::high_resolution_clock::now();
                dMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
                const auto c = tree.counters();
                dVis += c.visitedNodes; dR += c.diskReads; dW += c.diskWrites; ++dOps;
                if (ok) presence.erase(key);
            }
        }

        if (sOps) { avg.avgSearchMs += sMs / sOps; avg.avgSearchVisited += (double)sVis / sOps; avg.avgSearchReads += (double)sR / sOps; avg.avgSearchWrites += (double)sW / sOps; }
        if (iOps) { avg.avgInsertMs += iMs / iOps; avg.avgInsertVisited += (double)iVis / iOps; avg.avgInsertReads += (double)iR / iOps; avg.avgInsertWrites += (double)iW / iOps; }
        if (dOps) { avg.avgDeleteMs += dMs / dOps; avg.avgDeleteVisited += (double)dVis / dOps; avg.avgDeleteReads += (double)dR / dOps; avg.avgDeleteWrites += (double)dW / dOps; }
        avg.avgHeight += (double)tree.height();
        (void)sink;
    }

    const double den = (double)runs;
    avg.avgSearchMs /= den; avg.avgInsertMs /= den; avg.avgDeleteMs /= den;
    avg.avgSearchVisited /= den; avg.avgInsertVisited /= den; avg.avgDeleteVisited /= den;
    avg.avgSearchReads /= den; avg.avgSearchWrites /= den;
    avg.avgInsertReads /= den; avg.avgInsertWrites /= den;
    avg.avgDeleteReads /= den; avg.avgDeleteWrites /= den;
    avg.avgHeight /= den;
    return avg;
}

void saveTreeBenchmarkCsv(const TreeBenchResult& r, const char* path)
{
    std::ofstream out(path);
    out << "operation,avg_time_ms,avg_visited_nodes,avg_disk_reads,avg_disk_writes,avg_height\n";
    out << "search," << r.avgSearchMs << ',' << r.avgSearchVisited << ',' << r.avgSearchReads << ',' << r.avgSearchWrites << ',' << r.avgHeight << "\n";
    out << "insert," << r.avgInsertMs << ',' << r.avgInsertVisited << ',' << r.avgInsertReads << ',' << r.avgInsertWrites << ',' << r.avgHeight << "\n";
    out << "delete," << r.avgDeleteMs << ',' << r.avgDeleteVisited << ',' << r.avgDeleteReads << ',' << r.avgDeleteWrites << ',' << r.avgHeight << "\n";
}
