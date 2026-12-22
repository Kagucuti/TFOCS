#include "sorting/bucket_sort.h"

#include <array>
#include <cstddef>
#include <vector>

using std::array;
using std::size_t;
using std::swap;
using std::vector;

namespace
{
    constexpr int kBucketCount = 10;
    constexpr int kValueCount = 65536;

    int partition(vector<int>& a, int lo, int hi)
    {
        const int pivot = a[lo + (hi - lo) / 2];
        int i = lo - 1;
        int j = hi + 1;

        while (true)
        {
            do
            {
                ++i;
            } while (a[i] < pivot);

            do
            {
                --j;
            } while (a[j] > pivot);

            if (i >= j)
                return j;

            swap(a[i], a[j]);
        }
    }

    void sortBucket(vector<int>& a, int lo, int hi)
    {
        if (lo >= hi)
            return;

        const int p = partition(a, lo, hi);
        sortBucket(a, lo, p);
        sortBucket(a, p + 1, hi);
    }
}

void bucketSort10(vector<int>& a, size_t n)
{
    if (n < 2)
        return;

    array<vector<int>, kBucketCount> buckets;
    for (auto& bucket : buckets)
        bucket.reserve(n / kBucketCount + 1);

    for (size_t i = 0; i < n; ++i)
    {
        const int value = a[i];
        const size_t index = static_cast<size_t>(value) * kBucketCount / kValueCount;
        buckets[index].push_back(value);
    }

    for (auto& bucket : buckets)
        if (bucket.size() > 1)
            sortBucket(bucket, 0, static_cast<int>(bucket.size() - 1));

    size_t k = 0;
    for (const auto& bucket : buckets)
        for (int value : bucket)
            a[k++] = value;
}
