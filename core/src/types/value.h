#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "cframe.h"
#include "color3.h"
#include "enum.h"
#include "logger.h"
#include "signal.h"
#include "types/enummeta.h"
#include "types/ref.h"
#include "types/typeid.h"
#include "vector.h"

class Instance;
class Value;

// TODO: Add optional support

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
    SignalRef,
    SignalConnectionRef,
    Enum,

    std::shared_ptr<Instance>,
    EnumItem,
    std::vector<Value>
>;
/* clang-format on */

namespace __detail::value {
template <typename _Type> struct Dummy {};

std::nullptr_t extract(Value, Dummy<std::nullptr_t>);
int extract(Value, Dummy<int>);
float extract(Value, Dummy<float>);
bool extract(Value, Dummy<bool>);
std::string extract(Value, Dummy<std::string>);
Vector3 extract(Value, Dummy<Vector3>);
CFrame extract(Value, Dummy<CFrame>);
Color3 extract(Value, Dummy<Color3>);
SignalRef extract(Value, Dummy<SignalRef>);
SignalConnectionRef extract(Value, Dummy<SignalConnectionRef>);
Enum extract(Value, Dummy<Enum>);
EnumItem extract(Value, Dummy<EnumItem>);
std::vector<Value> extract(Value, Dummy<std::vector<Value>>);
InstanceRef extract(Value, Dummy<InstanceRef>);

// Special

template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
std::shared_ptr<_Type> extract(Value, Dummy<std::shared_ptr<_Type>>);

template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
std::weak_ptr<_Type> extract(Value, Dummy<std::weak_ptr<_Type>>);

template <typename _Type>
// TODO: Check that the enum type is also registered
    requires std::is_enum_v<_Type>
_Type extract(Value, Dummy<_Type>);

template <typename _Type>
    requires requires(Value v, Dummy<_Type> t) { extract(v, t); }
_Type extract(Value, Dummy<std::vector<_Type>>);

// Misc

template <typename _Type>
std::vector<Value> from_vec(const std::vector<_Type>& vec);

} // namespace __detail::value

struct Value : ValueVariantType {
    inline Value() : variant(nullptr) {}

    inline Value(const std::nullptr_t&) : variant(nullptr) {}
    inline Value(const int& value) : variant(value) {}
    inline Value(const float& value) : variant(value) {}
    inline Value(const bool& value) : variant(value) {}
    inline Value(const std::string& value) : variant(value) {}
    inline Value(const char* const& value) : variant(std::string(value)) {}

    inline Value(const Vector3& value) : variant(value) {}
    inline Value(const CFrame& value) : variant(value) {}
    inline Value(const Color3& value) : variant(value) {}

    inline Value(const SignalRef& value) : variant(value) {}
    inline Value(const SignalConnectionRef& value) : variant(value) {}
    inline Value(const Enum& value) : variant(value) {}
    inline Value(const EnumItem& value) : variant(value) {}
    inline Value(const InstanceRef& value) : variant(InstanceRef(value)) {}

    // Special-cases
    template <typename _Type>
        requires(std::is_base_of_v<Instance, _Type>)
    Value(const std::shared_ptr<_Type>& value) : variant(value) {}

    template <typename _Type>
        requires(std::is_base_of_v<Instance, _Type>)
    Value(const std::weak_ptr<_Type>& value) : variant(value.lock()) {}

    template <typename _Type>
    // TODO: Verify that type is not only an enum, but a registered one too
        requires(std::is_enum_v<_Type>)
    Value(const _Type& value)
        : variant(enum_type_of_t<_Type>()
                      .value.FromValue(static_cast<int>(value))
                      .value()) {}

    template <typename _Type>
        requires requires(_Type t) { Value(t); }
    Value(const std::vector<_Type>& value)
        : variant(__detail::value::from_vec(value)) {}

    template <typename _Type> _Type get() {
        return __detail::value::extract(*this, __detail::value::Dummy<_Type>());
    }

    bool is(const TypeId& id);
    template <typename _Type> bool is() { return is(TypeId::of<_Type>()); }

    std::string ToString() const;

    void PushLuaValue(lua_State* state) const;

    template <typename _Type>
    // [[deprecated("use Value() instead")]]
    _Type to() {
        return get<_Type>();
    }

    template <typename _Type>
    // [[deprecated("use Value() instead")]]
    static Value from(const _Type& value) {
        return Value(value);
    };
};

// Implementation

namespace __detail::value {
template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
std::shared_ptr<_Type> extract(Value v, Dummy<std::shared_ptr<_Type>>) {
    return std::dynamic_pointer_cast<_Type>(
        std::get<std::shared_ptr<Instance>>(v));
}

template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
std::weak_ptr<_Type> extract(Value v, Dummy<std::weak_ptr<_Type>>) {
    return std::dynamic_pointer_cast<_Type>(
        std::get<std::shared_ptr<Instance>>(v));
}

template <typename _Type>
// TODO: Check that the enum type is also registered
    requires std::is_enum_v<_Type>
_Type extract(Value v, Dummy<_Type>) {
    auto& item = std::get<EnumItem>(v);
    if (item.EnumType() != enum_type_of_t<_Type>().value) {
        Logger::fatalError("Cannot convert enum of type {} to {}",
                           item.EnumType().ToString(),
                           enum_type_of_t<_Type>().value.ToString());
        panic();
    }
    return static_cast<_Type>(item.Value());
}

template <typename _Type>
    requires requires(Value v, Dummy<_Type> t) { extract(v, t); }
_Type extract(Value v, Dummy<std::vector<_Type>>) {
    auto& vec = std::get<std::vector<Value>>(v);
    std::vector<_Type> outvec;

    for (auto& item : vec) {
        if (!item.is<_Type>()) {
            Logger::fatalError("Item in array is of wrong type");
            panic();
        }
        outvec.push_back(item.get<_Type>());
    }

    return outvec;
}

template <typename _Type>
std::vector<Value> from_vec(const std::vector<_Type>& vec) {
    std::vector<Value> outvec;

    for (auto& item : vec) {
        outvec.push_back(Value(item));
    }

    return outvec;
}
} // namespace __detail::value