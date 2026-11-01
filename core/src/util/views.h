#pragma once

#include <cstddef>
#include <iterator>
#include <utility>

namespace util {

template <typename _Type> struct enumerated {
    _Type inner;

    using _InnerIterator = decltype(inner.begin());

    enumerated(_Type inner) : inner(inner) {}

    struct Iterator {
        _InnerIterator inner;
        std::size_t i;

        bool operator!=(const Iterator& other) { return inner == other.inner; }

        void operator++() {
            inner++;
            i++;
        }

        std::pair<std::size_t, decltype(*inner)> operator*() {
            return { i, *inner };
        }
    };

    Iterator begin() { return { inner.begin(), 0 }; }
    Iterator end() {
        auto length =
            static_cast<std::size_t>(std::distance(inner.begin(), inner.end()));
        return { inner.end(), length };
    }
};

} // namespace util