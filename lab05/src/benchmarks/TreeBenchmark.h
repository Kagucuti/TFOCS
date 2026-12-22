#pragma once
#include <cstddef>

struct TreeBenchResult
{
    double avgSearchMs = 0.0;
    double avgInsertMs = 0.0;
    double avgDeleteMs = 0.0;
    double avgSearchVisited = 0.0;
    double avgInsertVisited = 0.0;
    double avgDeleteVisited = 0.0;
    double avgSearchReads = 0.0;
    double avgSearchWrites = 0.0;
    double avgInsertReads = 0.0;
    double avgInsertWrites = 0.0;
    double avgDeleteReads = 0.0;
    double avgDeleteWrites = 0.0;
    double avgHeight = 0.0;
};

TreeBenchResult runTreeBenchmark(std::size_t initialSize, std::size_t operations, std::size_t runs, unsigned seed);
void saveTreeBenchmarkCsv(const TreeBenchResult& r, const char* path);
