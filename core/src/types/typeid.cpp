#include <cstddef>
#include "typeid.h"

bool operator==(InstancePtrType const& lhs, InstancePtrType const& rhs) {
    return lhs.type == rhs.type;
}

bool operator==(EnumItemType const& lhs, EnumItemType const& rhs) {
    return lhs.type == rhs.type; // Note: Does this actually work?
}

bool operator==(ArrayType const& lhs, ArrayType const& rhs) {
    return *lhs.type == *rhs.type;
}

bool operator==(OptionalType const& lhs, OptionalType const& rhs) {
    return *lhs.type == *rhs.type;
}

namespace __detail::typeid_ {

TypeId choose(Dummy<std::nullptr_t>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<int>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<float>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<bool>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<std::string>) { return TypeId(ExactType<std::nullptr_t>()); }

TypeId choose(Dummy<Vector3>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<CFrame>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<Color3>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<SignalRef>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<SignalConnectionRef>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<Enum>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<EnumItem>) { return TypeId(ExactType<std::nullptr_t>()); }
TypeId choose(Dummy<std::vector<Value>>) { return TypeId(ExactType<std::nullptr_t>()); }

/* clang-format on */
} // namespace __detail::typeid_