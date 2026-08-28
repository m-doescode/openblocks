#pragma once

#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "types/enummeta.h"

class TypeId;

class Vector3;
class CFrame;
class Color3;
class SignalRef;
class SignalConnectionRef;
class Enum;
class EnumItem;

class Instance;
class InstanceType;
class _EnumData;
class Value;

template <typename _Type> struct ExactType {};

struct InstancePtrType {
    const InstanceType* type;
};

struct EnumItemType {
    const Enum* type;
};

struct ArrayType {
    std::shared_ptr<const TypeId> type;
};

struct OptionalType {
    std::shared_ptr<const TypeId> type;
};

template <typename _Type>
bool operator==(ExactType<_Type> const& lhs, ExactType<_Type> const& rhs) {
    return true;
}

bool operator==(InstancePtrType const& lhs, InstancePtrType const& rhs);
bool operator==(EnumItemType const& lhs, EnumItemType const& rhs);
bool operator==(ArrayType const& lhs, ArrayType const& rhs);
bool operator==(OptionalType const& lhs, OptionalType const& rhs);

namespace __detail::typeid_ {

template <typename _Type> struct Dummy {
    bool operator==(const Dummy&) { return true; }
};

/* clang-format off */
using TypeIdVariantType = std::variant<
    ExactType<std::nullptr_t>,
    ExactType<int>,
    ExactType<float>,
    ExactType<bool>,
    ExactType<std::string>,

    ExactType<Vector3>,
    ExactType<CFrame>,
    ExactType<Color3>,
    ExactType<SignalRef>,
    ExactType<SignalConnectionRef>,
    ExactType<Enum>,

    InstancePtrType,
    EnumItemType,
    ArrayType,
    OptionalType
>;

TypeId choose(Dummy<std::nullptr_t>);
TypeId choose(Dummy<int>);
TypeId choose(Dummy<float>);
TypeId choose(Dummy<bool>);
TypeId choose(Dummy<std::string>);

TypeId choose(Dummy<Vector3>);
TypeId choose(Dummy<CFrame>);
TypeId choose(Dummy<Color3>);
TypeId choose(Dummy<SignalRef>);
TypeId choose(Dummy<SignalConnectionRef>);
TypeId choose(Dummy<Enum>);
TypeId choose(Dummy<EnumItem>);
TypeId choose(Dummy<std::vector<Value>>);

// Special

template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
TypeId choose(Dummy<std::shared_ptr<_Type>>);

template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
TypeId choose(Dummy<std::weak_ptr<_Type>>);

template <typename _Type>
    // TODO: Check that the enum type is also registered
    requires std::is_enum_v<_Type>
TypeId choose(Dummy<_Type>);

template <typename _Type>
    requires requires(Dummy<_Type> t) { choose(t); }
TypeId choose(Dummy<std::vector<_Type>>);

template <typename _Type>
    requires requires(Dummy<_Type> t) { choose(t); }
TypeId choose(Dummy<std::optional<_Type>>);

/* clang-format on */
} // namespace __detail::typeid_

struct TypeId : public __detail::typeid_::TypeIdVariantType {
    template <typename _Type> static TypeId of() {
        return __detail::typeid_::choose(__detail::typeid_::Dummy<_Type>());
    }
};

// Implementations

namespace __detail::typeid_ {
template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
TypeId choose(Dummy<std::shared_ptr<_Type>>) {
    return TypeId(InstancePtrType{ &_Type::Type() });
}

template <typename _Type>
    requires std::is_base_of_v<Instance, _Type>
TypeId choose(Dummy<std::weak_ptr<_Type>>) {
    return TypeId(InstancePtrType{ &_Type::Type() });
}

template <typename _Type>
// TODO: Check that the enum type is also registered
    requires std::is_enum_v<_Type>
TypeId choose(Dummy<_Type>) {
    return TypeId(EnumItemType{ &enum_type_of_t<_Type>().value });
}

template <typename _Type>
    requires requires(Dummy<_Type> t) { choose(t); }
TypeId choose(Dummy<std::vector<_Type>>) {
    return TypeId(
        ArrayType{ std::make_shared<TypeId>(choose(Dummy<_Type>())) });
}

template <typename _Type>
    requires requires(Dummy<_Type> t) { choose(t); }
TypeId choose(Dummy<std::optional<_Type>>) {
    return TypeId(OptionalType{ make_shared<TypeId>(choose(Dummy<_Type>())) });
}
} // namespace __detail::typeid_