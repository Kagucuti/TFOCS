#include "benchmarks/HeapBenchmark.h"
#include "binomial_heap/BinomialHeap.h"

#include <chrono>
#include <fstream>
#include <random>

using std::size_t;

HeapBenchResult runHeapBenchmark(size_t initialSize, size_t operations, size_t runs, unsigned seed)
{
    HeapBenchResult avg;
    for (size_t run = 0; run < runs; ++run)
    {
        std::mt19937 rng(seed + static_cast<unsigned>(run * 101));
        std::uniform_int_distribution<int> valueDist(0, static_cast<int>(initialSize * 10));
        std::uniform_int_distribution<int> opDist(0, 1);

        BinomialHeap heap;
        for (size_t i = 0; i < initialSize; ++i)
            heap.insert(valueDist(rng));

        double insMs = 0.0, exMs = 0.0;
        size_t insOps = 0, exOps = 0;
        size_t insLinks = 0, exLinks = 0;
        volatile int sink = 0;

        for (size_t i = 0; i < operations; ++i)
        {
            int op = opDist(rng);
            if (op == 1 && heap.empty()) 
                op = 0;

            if (op == 0)
            {
                const int key = valueDist(rng);
                heap.resetCounters();
                auto t1 = std::chrono::high_resolution_clock::now();
                heap.insert(key);
                auto t2 = std::chrono::high_resolution_clock::now();
                insMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
                insLinks += heap.counters().rotationsOrLinks;
                ++insOps;
            }
            else
            {
                int out = 0;
                heap.resetCounters();
                auto t1 = std::chrono::high_resolution_clock::now();
                bool ok = heap.extractMin(out);
                auto t2 = std::chrono::high_resolution_clock::now();
                exMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
                exLinks += heap.counters().rotationsOrLinks;
                ++exOps;
                if (ok) sink += out;
            }
        }

        if (insOps) 
        { 
            avg.avgInsertMs += insMs / insOps; 
            avg.avgInsertLinks += (double)insLinks / insOps; 
        }
        if (exOps) 
        { 
            avg.avgExtractMinMs += exMs / exOps; 
            avg.avgExtractMinLinks += (double)exLinks / exOps; 
        }
        
        (void)sink;
    }

    const double den = (double)runs;
    avg.avgInsertMs /= den; avg.avgExtractMinMs /= den;
    avg.avgInsertLinks /= den; avg.avgExtractMinLinks /= den;
    return avg;
}

void saveHeapBenchmarkCsv(const HeapBenchResult& r, const char* path)
{
    std::ofstream out(path);
    out << "operation,avg_time_ms,avg_root_links\n";
    out << "insert," << r.avgInsertMs << ',' << r.avgInsertLinks << "\n";
    out << "extractMin," << r.avgExtractMinMs << ',' << r.avgExtractMinLinks << "\n";
}
