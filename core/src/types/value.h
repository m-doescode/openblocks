#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <variant>

#include "cframe.h"
#include "color3.h"
#include "enum.h"
#include "signal.h"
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
    std::shared_ptr<Instance>,
    SignalRef,
    SignalConnectionRef,
    Enum,
    EnumItem,
    std::vector<Value>
>;
/* clang-format on */

struct Value : ValueVariantType {
    inline Value() : variant(nullptr) {}
    template <typename _Type> Value(const _Type& value) : variant(value) {}

    // Direct methods (act on real values stored within variant)
    template <typename _Type> bool is_direct() {
        return std::holds_alternative<_Type>(*this);
    }
    template <typename _Type> _Type& get() { return std::get<_Type>(*this); }
    template <typename _Type> std::optional<_Type> try_get() {
        return is_direct<_Type>() ? std::make_optional(get<_Type>())
                                  : std::nullopt;
    }

    // Indirect methods (conversion from/to real types)
    template <typename _Type> bool is();
    template <typename _Type> _Type to();
    template <typename _Type> std::optional<_Type> try_to();
    template <typename _Type> static Value from(const _Type& value);
};
