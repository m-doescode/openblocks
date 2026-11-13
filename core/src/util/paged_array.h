#pragma once

#include <array>
#include <cstddef>
#include <memory>

namespace util {

template <typename _Type, std::size_t _PageSize, std::size_t _PageCount>
class paged_array {
    std::array<std::unique_ptr<std::array<_Type, _PageSize>>, _PageCount> pages;

public:
    paged_array() {}

    _Type& operator[](size_t index) {
        size_t pageIndex = index / _PageSize;

        if (pages[pageIndex] == nullptr) {
            pages[pageIndex] = std::make_unique<std::array<_Type, _PageSize>>();
        }
        return (*pages[pageIndex])[index];
    }

    bool has_page(size_t pageIndex) { return pages[pageIndex] != nullptr; }

    void evict_page(size_t pageIndex) { pages[pageIndex] = nullptr; }
};

} // namespace util