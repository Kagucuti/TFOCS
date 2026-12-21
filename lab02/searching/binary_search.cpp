#include "searching/binary_search.h"

#include <cstddef>
#include <vector>

using std::size_t;
using std::vector;

SearchResult binarySearch(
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
        const size_t mid = lo + (hi - lo) / 2;

        ++comparisons;
        if (a[mid] < key)
            lo = mid + 1;
        else
            hi = mid;
    }

    bool found;
    if (lo < n)
    {
        ++comparisons;
        found = (a[lo] == key);
    }

    return {lo, iterations, comparisons, found};
}
