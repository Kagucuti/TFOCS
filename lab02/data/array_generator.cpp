#include "data/array_generator.h"

#include <iostream>
#include <random>

using std::cout;
using std::mt19937;
using std::size_t;
using std::uniform_int_distribution;
using std::vector;

namespace
{
    constexpr int kMinValue = 0;
    constexpr int kMaxValue = 65535;
    constexpr unsigned kSeed = 22;
}

void generateArray(vector<int>& a, size_t n)
{
    static mt19937 rng(kSeed);
    uniform_int_distribution<int> dist(kMinValue, kMaxValue);

    a.resize(n);
    for (size_t i = 0; i < n; ++i)
        a[i] = dist(rng);
}

void printArray(const vector<int>& a, size_t n)
{
    for (size_t i = 0; i < n && i < a.size(); ++i)
        cout << a[i] << ' ';

    cout << '\n';
}
