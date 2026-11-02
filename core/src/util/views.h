#pragma once

#include <cstddef>
#include <iterator>
#include <utility>

namespace util {

template <typename _InnerIterator> struct enumerated {
    struct Iterator {
        _InnerIterator inner;
        std::size_t i;

        bool operator!=(const Iterator& other) { return inner != other.inner; }

        void operator++() {
            inner++;
            i++;
        }

        std::pair<std::size_t, decltype(*inner)> operator*() {
            return { i, *inner };
        }
    };

private:
    Iterator _begin;
    Iterator _end;

public:
    template <typename _ContainerType>
    enumerated(_ContainerType& container) {
        auto length = static_cast<std::size_t>(
            std::distance(container.begin(), container.end()));
        _begin = { container.begin(), 0 };
        _end = { container.end(), length };
    }

    template <typename _ElementType, auto _Count>
    enumerated(_ElementType (&array)[_Count]) {
        _begin = { array, 0 };
        _end = { array + _Count - 1, _Count - 1 };
    }

    Iterator begin() { return _begin; }
    Iterator end() { return _end; }
};

template <typename _ContainerType>
enumerated(_ContainerType&)
    -> enumerated<decltype(_ContainerType().begin())>;

template <typename _ElementType, auto _Count>
enumerated(_ElementType (&)[_Count]) -> enumerated<_ElementType*>;

} // namespace util