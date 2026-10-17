#pragma once

#define LAZY(_Expr)                                                            \
    []() -> auto& {                                                            \
        static auto _result = (_Expr);                                         \
        return _result;                                                        \
    }

template <typename _Type> using Lazy = _Type& (*)();
