#pragma once

// Make sure value.h comes first, always
/* clang-format off */
#include "value.h"
/* clang-format on */

#include "ref.h"
#include "typehelpers/specialized.h"
#include "types/enummeta.h"

template <typename _Type> _Type Value::to() {
    if constexpr (std::is_same_v<InstanceRef, _Type>) { // TEMPORARY
        return InstanceRef(get<std::shared_ptr<Instance>>());
    } else

        if constexpr (std::is_constructible_v<ValueVariantType,
                                              _Type>) { // Try converting
                                                        // directly
        return get<_Type>();

    } else if constexpr (is_specialized<std::shared_ptr, _Type> ||
                         is_specialized<std::weak_ptr, _Type>) { // Instances
        if constexpr (std::is_base_of_v<Instance,
                                        typename _Type::element_type>) {
            return is_direct<std::nullptr_t>()
                       ? nullptr
                       : std::dynamic_pointer_cast<
                             typename _Type::element_type>(
                             std::get<std::shared_ptr<Instance>>(*this));

            // TODO: Add one for optional pointers
        } else {
            static_assert(false, "No known conversion to this type");
        }

    } else if constexpr (is_specialized<std::optional, _Type>) { // Optionals
        return is_direct<std::nullptr_t>()
                   ? std::nullopt
                   : std::make_optional(to<typename _Type::value_type>());

    } else if constexpr (is_specialized<std::vector, _Type>) { // Arrays/vectors
        using _ItemType = typename _Type::value_type;

        auto& srcVec = get<std::vector<Value>>();
        std::vector<_ItemType> vec;
        vec.reserve(srcVec.size());
        std::transform(srcVec.begin(), srcVec.end(), [&vec](Value& item) {
            vec.push_back(item.to<_ItemType>());
        });
        return vec;

    } else if constexpr (requires { enum_type_of_t<_Type>().value; }) { // Enums
        const Enum& type = enum_type_of_t<_Type>().value;
        EnumItem& innerEnumItem = get<EnumItem>();

        // TODO: Use a proper error for this
        if (innerEnumItem.EnumType().InternalType() != type.InternalType())
            throw "mismatched enum type";

        return static_cast<_Type>(innerEnumItem.Value());
    } else {
        static_assert(false, "No known conversion to this type");
    }
}

template <typename _Type> std::optional<_Type> Value::try_to() {
    return is<_Type>() ? std::make_optional(to<_Type>()) : std::nullopt;
}

template <typename _Type> Value Value::from(const _Type& inVal) {
    if constexpr (std::is_same_v<InstanceRef, _Type>) { // TEMPORARY
        return Value(
            (std::shared_ptr<Instance>)const_cast<InstanceRef&>(inVal));
    } else

        if constexpr (std::is_constructible_v<ValueVariantType,
                                              _Type>) { // Try converting
                                                        // directly
        return Value(inVal);

    } else if constexpr (is_specialized<std::shared_ptr, _Type>) { // Instances
        if constexpr (std::is_base_of_v<Instance,
                                        typename _Type::element_type>) {

            return inVal == nullptr ? Value(nullptr)
                                    : Value(std::shared_ptr<Instance>(inVal));
        }
    } else if constexpr (is_specialized<std::weak_ptr, _Type>) {
        if constexpr (std::is_base_of_v<
                          Instance,
                          typename _Type::element_type>) { // Instances
            return inVal.expired()
                       ? Value(nullptr)
                       : Value(std::shared_ptr<Instance>(inVal.lock()));

            // TODO: Add one for optional pointers
        } else {
            static_assert(false, "No known conversion to this type");
        }
    } else if constexpr (is_specialized<std::optional, _Type>) { // Optionals
        return inVal.has_value() ? from(inVal.value()) : Value(nullptr);
    } else if constexpr (is_specialized<std::vector, _Type>) { // Arrays/vectors
        std::vector<Value> vec;
        vec.reserve(inVal.size());
        std::transform(inVal.begin(), inVal.end(), vec.begin(),
                       [](auto& item) { return from(item); });
        return vec;
    } else if constexpr (requires { enum_type_of_t<_Type>().value; }) { // Enums
        const Enum& type = enum_type_of_t<_Type>().value;
        int enumValue = static_cast<int>(inVal);

        return type.FromValue(enumValue).value();
    } else {
        static_assert(false, "No known conversion to this type");
    }
}

template <typename _Type> bool Value::is() {
    if constexpr (std::is_constructible_v<ValueVariantType,
                                          _Type>) { // Try converting directly
        return is_direct<_Type>();

    } else if constexpr (is_specialized<std::shared_ptr, _Type> ||
                         is_specialized<std::weak_ptr, _Type>) { // Instances
        if constexpr (std::is_base_of_v<Instance,
                                        typename _Type::element_type>) {
            // Make sure it's either null or instance ptr, and if so, that it
            // casts to the right type
            if (!(is_direct<std::nullptr_t>() ||
                  is_direct<std::shared_ptr<Instance>>()))
                return false;
            std::shared_ptr<Instance>& inst = get<std::shared_ptr<Instance>>();
            return std::dynamic_pointer_cast<typename _Type::element_type>(
                       inst) != nullptr;

            // TODO: Add one for optional pointers
        } else {
            static_assert(false, "No known conversion to this type");
        }
    } else if constexpr (is_specialized<std::optional, _Type>) { // Optionals
        return is_direct<std::nullptr_t>() || is<typename _Type::value_type>();

    } else if constexpr (is_specialized<std::vector, _Type>) { // Arrays/vectors
        using _ItemType = typename _Type::value_type;

        if (!is_direct<std::vector<Value>>())
            return false;

        // Ensure all types match
        auto& srcVec = get<std::vector<Value>>();
        return std::all_of(srcVec.begin(), srcVec.end(),
                           [](Value& item) { return item.is<_ItemType>(); });

    } else if constexpr (requires { enum_type_of_t<_Type>().value; }) { // Enums
        const Enum& type = enum_type_of_t<_Type>().value;

        if (!is_direct<EnumItem>())
            return false;
        EnumItem& innerEnumItem = get<EnumItem>();
        return innerEnumItem.EnumType().InternalType() == type.InternalType();
    } else {
        static_assert(false, "No known conversion to this type");
    }
}

// TEMPOORARY!!!
// TODO: Remove
#include "types/typeid.h"

template <typename T, typename R, typename... Args>
std::function<R(Value, Args...)> toVariantFunction(R (T::*f)(Args...)) {
    return [f](Value var, Args... args) { return (var.to<T>().*f)(args...); };
}

template <typename T, typename R, typename... Args>
std::function<R(Value, Args...)> toVariantFunction(R (T::*f)(Args...) const) {
    return [f](Value var, Args... args) { return (var.to<T>().*f)(args...); };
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
            return Value::from(result.success().value());
        return result.error().value();
    };
}

template <typename T, typename... Args, typename... E>
std::function<result<Value, E...>(Args..., const TypeId)>
toVariantGeneratorNoMeta(result<T, E...>(f)(Args...)) {
    return [f](Args... args, const TypeId) -> result<Value, E...> {
        auto result = f(args...);
        if (result.isSuccess())
            return Value::from(result.success().value());
        return result.error().value();
    };
}