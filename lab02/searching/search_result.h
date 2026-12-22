#pragma once

#include <cstddef>

struct SearchResult
{
    std::size_t position;
    std::size_t iterations;
    std::size_t comparisons;
    bool found;
};
