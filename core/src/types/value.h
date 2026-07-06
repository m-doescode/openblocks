#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <variant>

#include <type_traits>

#include "cframe.h"
#include "color3.h"
#include "enum.h"
#include "signal.h"
#include "utils.h"
#include "vector.h"

class Instance;
class Value;

/* clang-format off */
using ValueVariantType = std::variant<
    std::nullptr_t,
    int,
    float,
    bool,
    std::string,

    Vector3,
    CFrame,
    Color3,
    nn<std::shared_ptr<Instance>>,
    SignalRef,
    SignalConnectionRef,
    Enum,
    EnumItem,
    std::vector<Value>
>;
/* clang-format on */

template <typename _Type, typename _Variant>
struct VariantContainsType : std::false_type {};

template <typename _Type, typename... _Types>
struct VariantContainsType<_Type, std::variant<_Types...>>
    : std::bool_constant<(std::disjunction_v<std::is_same<_Type, _Types>...>)> {
};

struct Value : ValueVariantType {
    inline Value() : variant(nullptr) {}
    // TODO: Make passing a null shared_ptr here an error
    template <typename _Type>
    explicit Value(const _Type& value)
        requires(VariantContainsType<_Type, ValueVariantType>::value)
        : variant(value) {}

    // Direct methods (act on real values stored within variant)
    template <typename _Type> bool is_direct() {
        return std::holds_alternative<_Type>(*this);
    }
    template <typename _Type>
    _Type& get()
        requires VariantContainsType<_Type, ValueVariantType>::value
    {
        return std::get<_Type>(*this);
    }
    template <typename _Type> std::optional<_Type> try_get() {
        return is_direct<_Type>() ? std::make_optional(get<_Type>())
                                  : std::nullopt;
    }

    // Indirect methods (conversion from/to real types)
    template <typename _Type> bool is();
    template <typename _Type> _Type to();
    template <typename _Type> std::optional<_Type> try_to();
    template <typename _Type> static Value from(const _Type& value);

    std::string ToString() const;

    // TODO: (tgr) TEMPORARY
    void Serialize(pugi::xml_node node) const;
    static result<Value, DataParseError> Deserialize(pugi::xml_node node,
                                                     const TypeMeta);
    void PushLuaValue(lua_State* state) const;
};

#include "value_impl.h" // IWYU pragma: export