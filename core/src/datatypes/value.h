#pragma once

#include <map>
#include <memory>
#include <variant>
#include <vector>

#include <type_traits>

#include "base.h"
#include "cframe.h"
#include "datatypes/color3.h"
#include "datatypes/enum.h"
#include "datatypes/enummeta.h"
#include "datatypes/ref.h"
#include "datatypes/signal.h"
#include "error/data.h"
#include "vector.h"

using __VARIANT_TYPE =
    std::variant<std::monostate, bool, int, float, std::string, Vector3, CFrame,
                 Color3, InstanceRef, SignalRef, SignalConnectionRef, Enum,
                 EnumItem, std::vector<Value>>;

// Is this a valid generic type
template <typename T>
using __is_simple_variant_type =
    std::enable_if<std::is_constructible_v<__VARIANT_TYPE, T>>;
template <typename T, typename R>
using __is_simple_variant_type_t =
    std::enable_if_t<std::is_constructible_v<__VARIANT_TYPE, T>, R>;

// Convert any type to a generic type (T -> T, EnumItem, InstanceRef)
template <typename T> __is_simple_variant_type_t<T, T> __to_variant(T& t) {
    return t;
}
template <typename T> InstanceRef __to_variant(std::shared_ptr<T>& t) {
    return InstanceRef(t);
}
template <typename T> InstanceRef __to_variant(std::weak_ptr<T>& t) {
    return InstanceRef(t);
}
template <typename T>
std::enable_if_t<std::is_enum_v<T>, EnumItem> __to_variant(T& t) {
    return enum_type_of_t<T>().value.FromValueInternal((int)t);
}

// Convert generic type into specialized type (* -> _enum_,
// std::shared_ptr<_instance_>)
template <typename T>
__is_simple_variant_type_t<T, T> __from_variant(__VARIANT_TYPE& wrapped) {
    return std::get<T>(wrapped);
}
template <typename T>
std::enable_if_t<std::is_enum_v<T>, T> __from_variant(__VARIANT_TYPE& wrapped) {
    return (T)std::get<EnumItem>(wrapped).Value();
}
template <typename T, typename U = typename T::element_type>
T __from_variant(__VARIANT_TYPE& wrapped) {
    return std::dynamic_pointer_cast<U>(
        (std::shared_ptr<Instance>)std::get<InstanceRef>(wrapped));
}

template <typename T> struct is_vector_type_t : std::bool_constant<false> {};
template <typename T>
struct is_vector_type_t<std::vector<T>> : std::bool_constant<true> {};
template <typename T>
inline constexpr bool is_vector_type = is_vector_type_t<T>::value;

template <typename T>
std::enable_if_t<is_vector_type<T>, std::vector<Value>>
__to_variant(T& invec);
template <typename T>
std::enable_if_t<is_vector_type<T> && !std::is_same_v<T, std::vector<Value>>,
                 T>
__from_variant(__VARIANT_TYPE& wrapped);

class Value {
    __VARIANT_TYPE wrapped;

public:
    template <typename T> Value(T obj) : wrapped(__to_variant(obj)) {}
    template <typename T> T get() { return __from_variant<T>(wrapped); }
    std::string ToString() const;

    const TypeMeta GetTypeMeta() const;
    const TypeDesc* GetType() const;

    void Serialize(pugi::xml_node node) const;
    void PushLuaValue(lua_State* state) const;
    static result<Value, DataParseError> Deserialize(pugi::xml_node node,
                                                       const TypeMeta);
};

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

template <typename T>
std::enable_if_t<is_vector_type<T>, std::vector<Value>>
__to_variant(T& invec) {
    std::vector<Value> outvec;

    for (auto&& elem : invec) {
        outvec.push_back(Value(elem));
    }

    return outvec;
}

template <typename T>
std::enable_if_t<is_vector_type<T> && !std::is_same_v<T, std::vector<Value>>,
                 T>
__from_variant(__VARIANT_TYPE& wrapped) {
    using U = T::element_type;
    std::vector<Value>& invec = std::get<std::vector<Value>>(wrapped);
    std::vector<U> outvec;

    for (auto&& elem : invec) {
        outvec.push_back(std::get<U>(elem));
    }

    return outvec;
}
