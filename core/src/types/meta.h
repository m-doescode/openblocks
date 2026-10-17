#pragma once

#include <map>
#include <memory>
#include <typeindex>

#include <type_traits>

#include "base.h"
#include "util/specialized.h"
#include "util/nullable.h"

class Instance;

namespace detail {
template <typename _Type>
concept is_instance_ptr_v =
            (is_specialized<std::shared_ptr, _Type> ||
             is_specialized<std::weak_ptr, _Type> ||
             is_specialized<nn, _Type>) &&
            std::is_base_of_v<Instance, typename _Type::element_type>;

template <typename _Type>
concept is_specialized_vector_v =
            is_specialized<std::vector, _Type> &&
            !std::is_same_v<typename _Type::value_type, Value>;
}; // namespace detail

extern std::map<std::type_index, const Enum*> ENUM_TYPE;
extern std::map<std::type_index, TypeMeta> INTEGRAL_TYPE_META;
// Map of all data types to their type names
extern std::map<std::string, const TypeDesc*> TYPE_BY_NAME;

// TODO: This *really* needs to go. Because of how it does not check that T_ is
// valid, it's common that an invalid type is passed in and it just crashes
template <typename T_> TypeMeta type_meta_of() {
    using T = std::decay_t<T_>;
    if constexpr (detail::is_instance_ptr_v<T>) {
        // Is instance
        return &T::element_type::Type();
    } else if constexpr (std::is_enum_v<T>) {
        // Is enum
        return ENUM_TYPE.at(std::type_index(typeid(T)));
    } else if constexpr (detail::is_specialized_vector_v<T>) {
        return std::shared_ptr<const TypeMeta>(new TypeMeta(
                    type_meta_of<typename std::decay_t<T>::value_type>()));
    } else {
        // Is integral type
        auto x = typeid(T).name();
        return INTEGRAL_TYPE_META.at(std::type_index(typeid(T)));
    }
}