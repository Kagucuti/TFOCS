#pragma once

#include <cstddef>

struct OperationStats
{
    double visitedPerOp = 0.0;
    double rotationsPerOp = 0.0;
};

struct TreeStats
{
    OperationStats search;
    OperationStats insert;
    OperationStats remove;
    double height = 0.0;
};

struct BenchmarkResult
{
    TreeStats bst;
    TreeStats avl;
};

BenchmarkResult runBenchmark(std::size_t initialSize,
                             std::size_t operations,
                             std::size_t runs,
                             unsigned seed);

void saveBenchmarkCsv(const BenchmarkResult& result, const char* path);
