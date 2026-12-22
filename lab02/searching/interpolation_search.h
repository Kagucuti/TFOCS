#pragma once

#include <cstddef>
#include <vector>

#include "searching/search_result.h"

SearchResult interpolationSearch(const std::vector<int>& a, std::size_t n, int key);
