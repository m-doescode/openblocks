#include <string>
#include <variant>

#include <pugixml.hpp>

#include "datatypes/base.h"
#include "datatypes/meta.h"
#include "error/data.h"
#include "logger.h"
#include "value.h"
#include "temporary/tovariant.h"

[[noreturn]] inline void unreachable() {
#if defined(_MSC_VER) && !defined(__clang__) // MSVC
    __assume(false);
#else // GCC, Clang
    __builtin_unreachable();
#endif
}

const TypeMeta Value::GetTypeMeta() const {
    return std::visit(
        [](auto&& value) { return type_meta_of<decltype(value)>(); }, wrapped);
}

const TypeDesc* Value::GetType() const { return GetTypeMeta().descriptor; }

std::string Value::ToString() const {
    if (!GetType()->pushLuaValue) {
        Logger::fatalErrorf("Data type %s does not implement toString",
                            GetType()->name.c_str());
    }
    return GetType()->toString(*this);
}

void Value::Serialize(pugi::xml_node node) const {
    if (!GetType()->pushLuaValue) {
        Logger::fatalErrorf("Data type %s does not implement serializer",
                            GetType()->name.c_str());
    }
    GetType()->serialize(*this, node);
}

void Value::PushLuaValue(lua_State* state) const {
    if (!GetType()->pushLuaValue) {
        Logger::fatalErrorf("Data type %s does not implement pushLuaValue",
                            GetType()->name.c_str());
    }
    GetType()->pushLuaValue(*this, state);
}

result<Value, DataParseError> Value::Deserialize(pugi::xml_node node,
                                                     const TypeMeta type) {
    if (!type.descriptor->deserialize) {
        Logger::fatalErrorf("Data type %s does not implement deserialize",
                            type.descriptor->name.c_str());
        return DataParseError(node.text().as_string(), type.descriptor->name);
    }
    return type.descriptor->deserialize(node, type);
}