#pragma once

#include <cstddef>
#include <cstdint>

struct Counters
{
    std::size_t visitedNodes = 0;
    std::size_t diskReads = 0;
    std::size_t diskWrites = 0;
    std::size_t rotationsOrLinks = 0; // links/unions for heap; unused for tree
};

struct OpTotals
{
    double searchTimeMs = 0.0;
    double insertTimeMs = 0.0;
    double deleteTimeMs = 0.0;

    std::size_t searchOps = 0;
    std::size_t insertOps = 0;
    std::size_t deleteOps = 0;

    std::size_t searchVisited = 0;
    std::size_t insertVisited = 0;
    std::size_t deleteVisited = 0;

    std::size_t searchReads = 0;
    std::size_t searchWrites = 0;
    std::size_t insertReads = 0;
    std::size_t insertWrites = 0;
    std::size_t deleteReads = 0;
    std::size_t deleteWrites = 0;

    std::size_t height = 0;
};
