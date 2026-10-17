#include <memory>
#include <type_traits>
#include <variant>
#include <vector>

#include <pugixml.hpp>

#include "meta.h"
#include "objects/base/instance.h"
#include "types/signal.h"
#include "types/typeid.h"
#include "util/utils.h"
#include "value.h"

// TODO: (tgr) Replace these with overloaded visits

static TypeMeta getTypeMeta(const Value& val) {
    return std::visit(
        [](auto&& inVal) { return type_meta_of<decltype(inVal)>(); }, val);
}

std::string Value::ToString() const {
    if (!getTypeMeta(*this).descriptor->toString) {
        Logger::fatalError("Data type {} does not implement toString",
                           getTypeMeta(*this).descriptor->name);
    }

    return getTypeMeta(*this).descriptor->toString(*this);
}

void Value::PushLuaValue(lua_State* state) const {
    if (!getTypeMeta(*this).descriptor->pushLuaValue) {
        Logger::fatalError("Data type {} does not implement pushLuaValue",
                           getTypeMeta(*this).descriptor->name);
    }

    getTypeMeta(*this).descriptor->pushLuaValue(*this, state);
}

namespace __detail::value {
std::nullptr_t extract(Value v, Dummy<std::nullptr_t>) { return nullptr; }
int extract(Value v, Dummy<int>) { return std::get<int>(v); }
float extract(Value v, Dummy<float>) { return std::get<float>(v); }
bool extract(Value v, Dummy<bool>) { return std::get<bool>(v); }
std::string extract(Value v, Dummy<std::string>) {
    return std::get<std::string>(v);
}
Vector3 extract(Value v, Dummy<Vector3>) { return std::get<Vector3>(v); }
CFrame extract(Value v, Dummy<CFrame>) { return std::get<CFrame>(v); }
Color3 extract(Value v, Dummy<Color3>) { return std::get<Color3>(v); }
SignalRef extract(Value v, Dummy<SignalRef>) { return std::get<SignalRef>(v); }
SignalConnectionRef extract(Value v, Dummy<SignalConnectionRef>) {
    return std::get<SignalConnectionRef>(v);
}
Enum extract(Value v, Dummy<Enum>) { return std::get<Enum>(v); }
EnumItem extract(Value v, Dummy<EnumItem>) { return std::get<EnumItem>(v); }
std::vector<Value> extract(Value v, Dummy<std::vector<Value>>) {
    return std::get<std::vector<Value>>(v);
}
InstanceRef extract(Value v, Dummy<InstanceRef>) {
    return InstanceRef(std::get<std::shared_ptr<Instance>>(v));
}
} // namespace __detail::value

bool Value::is(const TypeId& id) {
    // clang-format off
    return std::visit(util::match {
        [&](auto& x) {
            auto a = typeid(decltype(x)).name();
            auto b = id.index();
            return std::holds_alternative<
                ExactType<std::remove_reference_t<decltype(x)>>>(id);
        },
        [&](std::shared_ptr<Instance>& inst) {
            return inst->IsA(std::get<InstancePtrType>(id).type->className);
        },
        [&](EnumItem& item) {
            return item.EnumType() == *std::get<EnumItemType>(id).type;
        },
        [&](std::vector<Value>& vec) {
            auto& type = std::get<ArrayType>(id).type;
            for (auto& item : vec) {
                if (!item.is(*type)) return false;
            }
            return true;
        },
    }, *this);
    // clang-format on
}