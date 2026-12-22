#include "benchmark/benchmark.h"

#include "data/array_generator.h"
#include "searching/binary_search.h"
#include "searching/interpolation_search.h"
#include "sorting/bucket_sort.h"
#include "sorting/quick_sort.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <malloc.h>
#include <new>
#include <string>
#include <vector>

using std::array;
using std::bad_alloc;
using std::chrono::duration;
using std::chrono::steady_clock;
using std::cout;
using std::defaultfloat;
using std::fixed;
using std::free;
using std::lower_bound;
using std::malloc;
using std::ptrdiff_t;
using std::setprecision;
using std::setw;
using std::size_t;
using std::sort;
using std::string;
using std::uint64_t;
using std::vector;

namespace
{
    ptrdiff_t g_allocated = 0;
    ptrdiff_t g_peakAllocated = 0;
    bool g_countMemory = false;

    void trackMemory(ptrdiff_t delta)
    {
        if (!g_countMemory)
            return;

        g_allocated += delta;
        if (g_allocated < 0)
            g_allocated = 0;
        if (g_allocated > g_peakAllocated)
            g_peakAllocated = g_allocated;
    }
}

void* operator new(size_t size)
{
    void* p = malloc(size == 0 ? 1 : size);
    if (p == nullptr)
        throw bad_alloc();

    trackMemory(static_cast<ptrdiff_t>(size));
    return p;
}

void* operator new[](size_t size)
{
    return ::operator new(size);
}

void operator delete(void* p) noexcept
{
    if (p == nullptr)
        return;

    trackMemory(-static_cast<ptrdiff_t>(_msize(p)));
    free(p);
}

void operator delete(void* p, size_t) noexcept
{
    ::operator delete(p);
}

void operator delete[](void* p) noexcept
{
    ::operator delete(p);
}

void operator delete[](void* p, size_t) noexcept
{
    ::operator delete(p);
}

namespace benchmark
{
namespace
{
    using Clock = steady_clock;
    using SortFunction = void (*)(vector<int>&, size_t);
    using SearchFunction = SearchResult (*)(const vector<int>&, size_t, int);

    constexpr size_t kVariant = 22;
    constexpr int kIndividualKey = 10 * static_cast<int>(kVariant);

    constexpr array<size_t, 5> kSortSizes{10000, 30000, 90000, 270000, 810000};
    constexpr array<size_t, 4> kSearchSizes{100, 1000, 10000, 100000};

    constexpr uint64_t kKeyRepetitions = 1000;
    constexpr size_t kPrintLimit = 10000;

    volatile uint64_t g_solid = 0;

    void consume(uint64_t value)
    {
        g_solid += value;
    }

    uint64_t checksum(const vector<int>& a, size_t n)
    {
        uint64_t sum = 0;
        for (size_t i = 0; i < n; ++i)
            sum += static_cast<uint64_t>(a[i]) * static_cast<uint64_t>(i + 1);
        return sum;
    }

    bool isSorted(const vector<int>& a, size_t n)
    {
        for (size_t i = 1; i < n; ++i)
            if (a[i - 1] > a[i])
                return false;
        return true;
    }

    bool sameMultiset(const vector<int>& source, const vector<int>& sorted, size_t n)
    {
        constexpr int kValueCount = 65536;
        vector<int> sourceCount(kValueCount, 0);
        vector<int> sortedCount(kValueCount, 0);

        for (size_t i = 0; i < n; ++i)
        {
            ++sourceCount[source[i]];
            ++sortedCount[sorted[i]];
        }

        for (int i = 0; i < kValueCount; ++i)
            if (sourceCount[i] != sortedCount[i])
                return false;

        return true;
    }

    double measureSort(SortFunction sortFn, const vector<int>& source, size_t n,
                       vector<int>& sorted)
    {
        double totalSeconds = 0.0;
        uint64_t repetitions = 0;

        do
        {
            sorted = source;
            const auto start = Clock::now();
            sortFn(sorted, n);
            const auto finish = Clock::now();

            totalSeconds += duration<double>(finish - start).count();
            ++repetitions;
        } while (totalSeconds <= 0.0);

        consume(checksum(sorted, n));
        return totalSeconds / static_cast<double>(repetitions);
    }

    uint64_t measureMemory(SortFunction sortFn, const vector<int>& source, size_t n,
                           vector<int>& sorted)
    {
        sorted = source;

        g_allocated = 0;
        g_peakAllocated = 0;
        g_countMemory = true;

        sortFn(sorted, n);

        g_countMemory = false;
        consume(checksum(sorted, n));
        return static_cast<uint64_t>(g_peakAllocated);
    }

    bool matchesLowerBound(const vector<int>& a, size_t n, const SearchResult& result, int key)
    {
        const auto it = lower_bound(a.begin(), a.begin() + static_cast<ptrdiff_t>(n), key);
        const size_t expected = static_cast<size_t>(it - a.begin());
        const bool expectedFound = (expected < n && a[expected] == key);
        return result.position == expected && result.found == expectedFound;
    }

    struct SearchStats
    {
        double iterations;
        double comparisons;
        double seconds;
    };

    SearchStats measureAllSearches(SearchFunction searchFn, const vector<int>& a, size_t n)
    {
        uint64_t totalIterations = 0;
        uint64_t totalComparisons = 0;
        uint64_t localSink = 0;
        uint64_t repetitions = 0;
        double totalSeconds = 0.0;

        do
        {
            ++repetitions;
            const auto start = Clock::now();
            for (size_t i = 0; i < n; ++i)
            {
                const SearchResult result = searchFn(a, n, a[i]);
                totalIterations += result.iterations;
                totalComparisons += result.comparisons;
                localSink += result.position + (result.found ? 1u : 0u);
            }
            const auto finish = Clock::now();
            totalSeconds += duration<double>(finish - start).count();
        } while (totalSeconds <= 0.0);

        consume(localSink);

        const double divisor = static_cast<double>(n) * static_cast<double>(repetitions);
        
        return {
            static_cast<double>(totalIterations) / divisor,
            static_cast<double>(totalComparisons) / divisor,
            totalSeconds / divisor
        };
    }

    struct KeySearchInfo
    {
        size_t position;
        size_t iterations;
        size_t comparisons;
        double seconds;
        bool found;
    };

    KeySearchInfo measureKeySearch(SearchFunction searchFn, const vector<int>& a, size_t n, int key)
    {
        SearchResult result{0, 0, 0, false};
        double totalSeconds = 0.0;
        uint64_t repetitions = 0;

        do
        {
            for (uint64_t repetition = 0; repetition < kKeyRepetitions; ++repetition)
            {
                const auto start = Clock::now();
                result = searchFn(a, n, key);
                const auto finish = Clock::now();
                totalSeconds += duration<double>(finish - start).count();
                ++repetitions;
            }
        } 
        while (totalSeconds <= 0.0);

        consume(result.position + result.iterations + result.comparisons + (result.found ? 1u : 0u));

        return {result.position,
                result.iterations,
                result.comparisons,
                totalSeconds / static_cast<double>(repetitions),
                result.found};
    }

    void printSearchTable(const string& title,
                          const array<vector<double>, 2>& values,
                          int precision)
    {
        cout << '\n' << title << '\n';
        cout << setw(10) << "n"
             << setw(16) << "Binary"
             << setw(16) << "Interpolation" << '\n';

        cout << fixed << setprecision(precision);
        for (size_t i = 0; i < kSearchSizes.size(); ++i)
        {
            cout << setw(10) << kSearchSizes[i]
                 << setw(16) << values[0][i]
                 << setw(16) << values[1][i] << '\n';
        }
        cout << defaultfloat;
    }
}

void runSorting(bool printArrays)
{
    constexpr array<const char*, 3> kAlgorithmNames {
        "QuickSort(Rnd)", 
        "QuickSort(Mo3)", 
        "BucketSort(10)"
    };
    
    constexpr array<SortFunction, 3> kSortFunctions{
        quickSortRnd, 
        quickSortMo3, 
        bucketSort10
    };

    array<array<double, 3>, kSortSizes.size()> times{};
    array<array<uint64_t, 3>, kSortSizes.size()> memory{};
    array<array<bool, 3>, kSortSizes.size()> correct{};

    for (size_t s = 0; s < kSortSizes.size(); ++s)
    {
        const size_t n = kSortSizes[s];
        vector<int> source(n);
        generateArray(source, n);

        for (size_t algorithm = 0; algorithm < kSortFunctions.size(); ++algorithm)
        {
            vector<int> sorted;
            
            times[s][algorithm] = measureSort(
                kSortFunctions[algorithm], 
                source, 
                n, 
                sorted);

            memory[s][algorithm] = measureMemory(
                kSortFunctions[algorithm], 
                source, 
                n, 
                sorted);
            
            correct[s][algorithm] = isSorted(sorted, n) && sameMultiset(source, sorted, n);

            if (printArrays && n <= kPrintLimit)
            {
                cout << "\n" << kAlgorithmNames[algorithm] << ", n=" << n << ": ";
                printArray(sorted, n);
            }
        }
    }

    cout << "Sorting T(n), seconds\n";
    cout << setw(10) << "n"
         << setw(18) << "QuickSort(Rnd)"
         << setw(18) << "QuickSort(Mo3)"
         << setw(18) << "BucketSort(10)"
         << setw(12) << "check" << '\n';

    cout << fixed << setprecision(6);
    for (size_t s = 0; s < kSortSizes.size(); ++s)
    {
        cout << setw(10) << kSortSizes[s];
        for (size_t algorithm = 0; algorithm < kSortFunctions.size(); ++algorithm)
            cout << setw(18) << times[s][algorithm];
        cout << setw(12)
             << ((correct[s][0] && correct[s][1] && correct[s][2]) ? "OK" : "FAIL") << '\n';
    }
    cout << defaultfloat;

    cout << "\nMemory: peak dynamic allocations inside sort, bytes\n";
    cout << setw(10) << "n"
         << setw(18) << "QuickSort(Rnd)"
         << setw(18) << "QuickSort(Mo3)"
         << setw(18) << "BucketSort(10)" << '\n';

    for (size_t s = 0; s < kSortSizes.size(); ++s)
    {
        cout << setw(10) << kSortSizes[s];
        for (size_t algorithm = 0; algorithm < kSortFunctions.size(); ++algorithm)
            cout << setw(18) << memory[s][algorithm];
        cout << '\n';
    }
}

void runSearching()
{
    constexpr array<const char*, 2> kAlgorithmNames{"Binary", "Interpolation"};
    constexpr array<SearchFunction, 2> kSearchFunctions{binarySearch, interpolationSearch};

    array<vector<double>, 2> iterations;
    array<vector<double>, 2> comparisons;
    array<vector<double>, 2> seconds;
    array<array<KeySearchInfo, 2>, kSearchSizes.size()> individual{};
    array<array<bool, 2>, kSearchSizes.size()> individualOk{};

    for (size_t s = 0; s < kSearchSizes.size(); ++s)
    {
        const size_t n = kSearchSizes[s];
        vector<int> a(n);
        generateArray(a, n);
        sort(a.begin(), a.end());

        for (size_t algorithm = 0; algorithm < kSearchFunctions.size(); ++algorithm)
        {
            const SearchStats stats = measureAllSearches(kSearchFunctions[algorithm], a, n);
            iterations[algorithm].push_back(stats.iterations);
            comparisons[algorithm].push_back(stats.comparisons);
            seconds[algorithm].push_back(stats.seconds);

            individual[s][algorithm] = measureKeySearch(
                kSearchFunctions[algorithm], 
                a, 
                n, 
                kIndividualKey);
            
            individualOk[s][algorithm] = matchesLowerBound(
                a, n,
                {individual[s][algorithm].position,
                 individual[s][algorithm].iterations,
                 individual[s][algorithm].comparisons,
                 individual[s][algorithm].found},
                kIndividualKey);
        }
    }

    printSearchTable("Search I(n), average iterations", iterations, 3);
    printSearchTable("Search C(n), average comparisons", comparisons, 3);
    printSearchTable("Search T(n), average seconds", seconds, 9);

    cout << "\nIndividual key = " << kIndividualKey << '\n';
    cout << setw(10) << "n"
         << setw(14) << "algorithm"
         << setw(14) << "position"
         << setw(12) << "result"
         << setw(14) << "iterations"
         << setw(14) << "comparisons"
         << setw(16) << "time_s"
         << setw(10) << "check" << '\n';

    cout << fixed << setprecision(9);
    for (size_t s = 0; s < kSearchSizes.size(); ++s)
    {
        for (size_t algorithm = 0; algorithm < kSearchFunctions.size(); ++algorithm)
        {
            const KeySearchInfo& info = individual[s][algorithm];
            cout << setw(10) << kSearchSizes[s]
                 << setw(14) << kAlgorithmNames[algorithm]
                 << setw(14) << info.position
                 << setw(12) << (info.found ? "found" : "insert")
                 << setw(14) << info.iterations
                 << setw(14) << info.comparisons
                 << setw(16) << info.seconds
                 << setw(10) << (individualOk[s][algorithm] ? "OK" : "FAIL") << '\n';
        }
    }
    cout << defaultfloat;

    cout << "\nsolid = " << g_solid << '\n';
}
}
