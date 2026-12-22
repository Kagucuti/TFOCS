#pragma once
#include <cstddef>

struct HeapBenchResult
{
    double avgInsertMs = 0.0;
    double avgExtractMinMs = 0.0;
    double avgInsertLinks = 0.0;
    double avgExtractMinLinks = 0.0;
};

HeapBenchResult runHeapBenchmark(std::size_t initialSize, std::size_t operations, std::size_t runs, unsigned seed);
void saveHeapBenchmarkCsv(const HeapBenchResult& r, const char* path);
