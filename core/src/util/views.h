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
enumerated(_ContainerType&) -> enumerated<decltype(_ContainerType().begin())>;

template <typename _ElementType, auto _Count>
enumerated(_ElementType (&)[_Count]) -> enumerated<_ElementType*>;

template <typename _Container, typename _Key, typename _Value>
void erase_pair(_Container& container, const _Key& key, const _Value& value) {
    using iterator = _Container::iterator;

    auto [begin, end] = container.equal_range(key);

    for (iterator it = begin; it != end; ++it) {
        if (it->second == value) {
            container.erase(it);
            break;
        }
    }
}

template <typename _Container, typename _Key>
struct iterate_key {
    struct iterator {
    private:
        _Container::iterator _inner;

    public:
        iterator(_Container::iterator inner) : _inner(inner) {}

        bool operator!=(const iterator& other) {
            return _inner != other._inner;
        }

        void operator++() { _inner++; }

        decltype(_inner->second) operator*() { return _inner->second; }
    };

private:
    _Container::iterator _begin, _end;

public:
    iterate_key(_Container& container, const _Key& key) {
        auto pair = container.equal_range(key);
        _begin = pair.first;
        _end = pair.second;
    }

    iterator begin() { return _begin; }
    iterator end() { return _end; }
};

template <typename _InnerIterable>
struct locking_iter {
    struct iterator {
    private:
        _InnerIterable::iterator _inner;

    public:
        iterator(_InnerIterable::iterator inner) : _inner(inner) {}

        bool operator!=(const iterator& other) {
            return _inner != other._inner;
        }

        void operator++() { ++_inner; }

        decltype((*_inner).lock()) operator*() { return (*_inner).lock(); }
    };

private:
    _InnerIterable::iterator _begin, _end;

public:
    locking_iter(_InnerIterable& iterable)
        : _begin(iterable.begin()), _end(iterable.end()) {}

    iterator begin() { return _begin; }
    iterator end() { return _end; }
};

struct {
} inline locking_iter_view;

} // namespace util

template <typename _Iterable>
util::locking_iter<_Iterable> operator|(_Iterable iterable,
                                        decltype(util::locking_iter_view)) {
    return { iterable };
}