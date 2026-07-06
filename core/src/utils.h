#pragma once

#include <exception>
#include <memory>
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