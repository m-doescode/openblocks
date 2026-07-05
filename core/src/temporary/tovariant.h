#pragma once

#include "datatypes/value.h"

template <typename T, typename R, typename... Args>
std::function<R(Value, Args...)> toVariantFunction(R (T::*f)(Args...)) {
    return
        [f](Value var, Args... args) { return (var.get<T>().*f)(args...); };
}

template <typename T, typename R, typename... Args>
std::function<R(Value, Args...)> toVariantFunction(R (T::*f)(Args...) const) {
    return
        [f](Value var, Args... args) { return (var.get<T>().*f)(args...); };
}

template <typename T, typename... Args>
std::function<Value(Args...)> toVariantGenerator(T(f)(Args...)) {
    return [f](Args... args) { return (Value)f(args...); };
}

template <typename T, typename... Args, typename... E>
std::function<result<Value, E...>(Args...)>
toVariantGenerator(result<T, E...>(f)(Args...)) {
    return [f](Args... args) -> result<Value, E...> {
        auto result = f(args...);
        if (result.isSuccess())
            return (Value)(result.success().value());
        return result.error().value();
    };
}

template <typename T, typename... Args, typename... E>
std::function<result<Value, E...>(Args..., const TypeMeta)>
toVariantGeneratorNoMeta(result<T, E...>(f)(Args...)) {
    return [f](Args... args, const TypeMeta) -> result<Value, E...> {
        auto result = f(args...);
        if (result.isSuccess())
            return (Value)(result.success().value());
        return result.error().value();
    };
}