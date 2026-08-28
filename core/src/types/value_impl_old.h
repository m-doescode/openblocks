#pragma once

#ifdef _CLANGD_
// Make sure value.h comes first, always
#include "value.h"
#endif

#include <algorithm>

#include <type_traits>

#include "ref.h"
#include "typehelpers/specialized.h"
#include "types/enummeta.h"

template <typename _Type> _Type Value::to() {
    if constexpr (std::is_same_v<InstanceRef, _Type>) { // TEMPORARY
        return InstanceRef(get<nn<std::shared_ptr<Instance>>>().value());
    } else if constexpr (std::is_constructible_v<std::string, _Type>) {
        return get<std::string>().c_str();
    } else if constexpr (std::is_constructible_v<ValueVariantType,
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
                                             std::get<nn<std::shared_ptr<
                                                         Instance>>>(*this)
                                                         .value());

            // TODO: Add one for optional pointers
        } else {
            static_assert(false, "No known conversion to this type");
        }

    } else if constexpr (is_specialized<std::optional, _Type>) { // Optionals
        return is_direct<std::nullptr_t>()
                           ? std::nullopt
                           : std::make_optional(
                                         to<typename _Type::value_type>());

    } else if constexpr (is_specialized<std::vector, _Type>) { // Arrays/vectors
        using _ItemType = typename _Type::value_type;

        auto& srcVec = get<std::vector<Value>>();
        std::vector<_ItemType> vec;
        vec.reserve(srcVec.size());
        std::transform(srcVec.begin(), srcVec.end(), std::back_inserter(vec),
                       [&vec](Value& item) { return item.to<_ItemType>(); });
        return vec;

    } else if constexpr (std::is_enum_v<_Type>) { // Enums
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
        return Value(nn(std::shared_ptr<Instance>(
                    const_cast<InstanceRef&>(inVal))));
    } else if constexpr (std::is_constructible_v<std::string, _Type>) {
        return Value(std::string(inVal));
    } else if constexpr (VariantContainsType<_Type, ValueVariantType>::
                                     value) { // Try converting
                                              // directly
        return Value(inVal);

    } else if constexpr (is_specialized<std::shared_ptr, _Type>) { // Instances
        if constexpr (std::is_base_of_v<Instance,
                                        typename _Type::element_type>) {

            return inVal == nullptr
                               ? Value(nullptr)
                               : Value(nn(std::shared_ptr<Instance>(inVal)));
        }
    } else if constexpr (is_specialized<std::weak_ptr, _Type>) {
        if constexpr (std::is_base_of_v<
                                  Instance,
                                  typename _Type::element_type>) { // Instances
            return inVal.expired() ? Value(nullptr)
                                   : Value(nn(std::shared_ptr<Instance>(
                                                 inVal.lock())));

            // TODO: Add one for optional pointers
        } else {
            static_assert(false, "No known conversion to this type");
        }
    } else if constexpr (is_specialized<std::optional, _Type>) { // Optionals
        return inVal.has_value() ? from(inVal.value()) : Value(nullptr);
    } else if constexpr (is_specialized<std::vector, _Type>) { // Arrays/vectors
        std::vector<Value> vec;
        vec.reserve(inVal.size());
        std::transform(inVal.begin(), inVal.end(), std::back_inserter(vec),
                       [](auto& item) { return from(item); });
        return Value(vec);
    } else if constexpr (std::is_enum_v<_Type>) { // Enums
        const Enum& type = enum_type_of_t<_Type>().value;
        int enumValue = static_cast<int>(inVal);

        return Value(type.FromValue(enumValue).value());
    } else {
        static_assert(false, "No known conversion to this type");
    }
}

template <typename _Type> bool Value::is() {
    if constexpr (std::is_constructible_v<std::string, _Type>) {
        return is_direct<std::string>();
    } else if constexpr (VariantContainsType<_Type, ValueVariantType>::
                                     value) { // Try converting directly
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
            std::shared_ptr<Instance>& inst =
                        get<nn<std::shared_ptr<Instance>>>();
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

        if (!is_direct<std::vector<Value>>()) return false;

        // Ensure all types match
        auto& srcVec = get<std::vector<Value>>();
        return std::all_of(srcVec.begin(), srcVec.end(),
                           [](Value& item) { return item.is<_ItemType>(); });

    } else if constexpr (std::is_enum_v<_Type>) { // Enums
        const Enum& type = enum_type_of_t<_Type>().value;

        if (!is_direct<EnumItem>()) return false;
        EnumItem& innerEnumItem = get<EnumItem>();
        return innerEnumItem.EnumType().InternalType() == type.InternalType();
    } else {
        static_assert(false, "No known conversion to this type");
    }
}