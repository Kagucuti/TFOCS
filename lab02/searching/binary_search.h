#pragma once

#include <cstddef>
#include <vector>

#include "searching/search_result.h"

SearchResult binarySearch(const std::vector<int>& a, std::size_t n, int key);
