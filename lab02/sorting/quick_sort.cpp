#include "sorting/quick_sort.h"

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

using std::mt19937;
using std::size_t;
using std::swap;
using std::uniform_int_distribution;
using std::vector;

namespace
{
    constexpr int kVariant = 22;
    constexpr unsigned kSeed = kVariant;

    size_t medianOfThreeIndex(
        const vector<int>& a,
        size_t lo,
        size_t hi)
    {
        const size_t mid = lo + (hi - lo) / 2;
        const int first = a[lo];
        const int middle = a[mid];
        const int last = a[hi];

        if (first < middle)
        {
            if (middle < last)
                return mid;

            return (first < last) ? hi : lo;
        }

        if (first < last)
            return lo;

        return (middle < last) ? hi : mid;
    }

    size_t partition(
        vector<int>& a,
        size_t lo,
        size_t hi,
        size_t pivotIndex)
    {
        swap(a[pivotIndex], a[hi]);
        const int pivot = a[hi];

        size_t store = lo;
        for (size_t i = lo; i < hi; ++i)
        {
            if (a[i] < pivot)
            {
                swap(a[i], a[store]);
                ++store;
            }
        }

        swap(a[store], a[hi]);
        return store;
    }

    void quickSortImpl(
        vector<int>& a,
        size_t lo,
        size_t hi,
        bool randomPivot)
    {
        if (lo >= hi)
            return;

        size_t pivotIndex = lo;
        if (randomPivot)
        {
            static mt19937 rng(kSeed);
            uniform_int_distribution<size_t> dist(lo, hi);
            pivotIndex = dist(rng);
        }
        else 
        {
            pivotIndex = medianOfThreeIndex(a, lo, hi);
        }
            
        const size_t p = partition(a, lo, hi, pivotIndex);

        if (p > lo)
            quickSortImpl(a, lo, p - 1, randomPivot);
        if (p < hi)
            quickSortImpl(a, p + 1, hi, randomPivot);
    }
}

void quickSortRnd(vector<int>& a, size_t n)
{
    if (n > 1)
        quickSortImpl(a, 0, n - 1, true);
}

void quickSortMo3(vector<int>& a, size_t n)
{
    if (n > 1)
        quickSortImpl(a, 0, n - 1, false);
}
