#include "benchmark/benchmark.h"

#include <string_view>

using std::string_view;

namespace
{
    constexpr string_view kPrintFlag = "--print";
}

int main(int argc, char* argv[])
{
    bool printArrays = false;
    for (int i = 1; i < argc; ++i)
        if (string_view(argv[i]) == kPrintFlag)
            printArrays = true;

    benchmark::runSorting(printArrays);
    benchmark::runSearching();
    return 0;
}
