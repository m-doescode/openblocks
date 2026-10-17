#pragma once

#include <algorithm>
#include <exception>
#include <iterator>
#include <memory>
#include <set>
#include <vector>

#include "panic.h"
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wnullability-extension"
#define nullable _Nullable
#define notnull _Nonnull
#elif defined(__GNUC__)
#define nullable
#define notnull __attribute__((nonnull))
#else
#define nullable
#define notnull
#endif

#define LAZY(_Expr)                                                            \
    []() -> auto& {                                                            \
        static auto _result = (_Expr);                                         \
        return _result;                                                        \
    }

template <typename _Type> using Lazy = _Type& (*)();

struct nn_null_error : std::exception {
    const char* what() const noexcept override {
        return "constructed nn from null object";
    }
};

// Never-null
template <typename _Type> struct nn : public _Type {
    explicit nn(const _Type& obj) : _Type(obj) {
        if (obj == nullptr) {
            throw nn_null_error{};
        };
    }

    inline _Type value() { return _Type(*this); }
};

template <typename _ValueType>
using nn_shared_ptr = nn<std::shared_ptr<_ValueType>>;

// Algorithm

namespace util {
template <typename _Type>
concept has_begin_and_end = requires(_Type t) {
    t.begin();
    t.end();
};

template <typename _Type>
concept container_of_weak_ptrs = requires(_Type t) { t[0].expired(); };

template <typename _Container>
auto remove_if_expired(_Container& container)
    requires has_begin_and_end<_Container> && container_of_weak_ptrs<_Container>
{
    return std::remove_if(container.begin(), container.end(),
                          [](auto& item) { return item.expired(); });
}

template <typename _ContainerWeak, typename _ContainerShared>
auto transform_weak_vec_to_shared(_ContainerWeak& inContainer,
                                  _ContainerShared& outContainer)
    requires has_begin_and_end<_ContainerWeak> &&
             container_of_weak_ptrs<_ContainerWeak>
{
    return std::transform(inContainer.begin(), inContainer.end(),
                          std::back_inserter(outContainer),
                          [](auto& item) { return item.lock(); });
}

template <typename _Type> std::vector<_Type> set_to_vec(std::set<_Type> set) {
    std::vector<_Type> vec;
    vec.insert(vec.end(), set.begin(), set.end());
    return vec;
}

template <typename _Type> std::set<_Type> vec_to_set(std::vector<_Type> vec) {
    std::set<_Type> set;
    set.insert(vec.begin(), vec.end());
    return set;
}

// Other utils

[[noreturn]] inline void unreachable() { panic(); }

namespace __detail {
    auto lock(auto ptr) {
        if constexpr (requires { ptr.lock(); })
            return ptr.lock();
        else
            return ptr;
    }
} // namespace __detail

template <typename _Type1, typename _Type2>
bool ptr_equal(const _Type1& a, const _Type2& b) {
    return __detail::lock(a) == __detail::lock(b);
}

template <typename _Type> std::string_view view_to_string(const _Type& view) {
    return std::string_view(&*view.begin(), std::ranges::distance(view));
}

template<class... _Args>
struct match : _Args... { using _Args::operator()...; };

} // namespace util