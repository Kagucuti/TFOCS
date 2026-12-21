#include "searching/interpolation_search.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <vector>

using std::int64_t;
using std::size_t;
using std::strong_ordering;
using std::vector;

SearchResult interpolationSearch(
    const vector<int>& a, 
    size_t n, 
    int key)
{
    size_t lo = 0;
    size_t hi = n;
    size_t iterations = 0;
    size_t comparisons = 0;

    while (lo < hi)
    {
        ++iterations;

        const int first = a[lo];
        ++comparisons;
        const strong_ordering firstOrder = key <=> first;
        if (firstOrder <= 0)
            return {lo, iterations, comparisons, firstOrder == 0};

        const int last = a[hi - 1];
        ++comparisons;
        if ((key <=> last) > 0)
        {
            lo = hi;
            break;
        }

        const int64_t valueRange = static_cast<int64_t>(last) - first;
        const int64_t keyOffset = static_cast<int64_t>(key) - first;
        const int64_t indexRange = static_cast<int64_t>(hi - lo - 1);

        size_t pos = lo + static_cast<size_t>(indexRange * keyOffset / valueRange);
        if (pos >= hi)
            pos = hi - 1;

        ++comparisons;
        if ((a[pos] <=> key) < 0)
            lo = pos + 1;
        else
            hi = pos;
    }

    bool found;
    if (lo < n)
    {
        ++comparisons;
        found = (a[lo] == key);
    }

    return {lo, iterations, comparisons, found};
}
