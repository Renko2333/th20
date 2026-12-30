#pragma once
#include <iterator>
#include <ranges>

// Both arguments can be evaluated more than once.
#define TAKE_RANGE(items, count)                                        \
    std::ranges::subrange{                                              \
        std::counted_iterator{std::ranges::begin(items),                \
                              (count) > int((items).size())             \
                                  ? int((items).size()) : (count)},     \
        std::default_sentinel}
