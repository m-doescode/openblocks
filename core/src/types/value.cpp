#include <pugixml.hpp>

#include "meta.h"
#include "objects/base/instance.h"
#include "value.h"

// TODO: (tgr) Replace these with overloaded visits

static TypeMeta getTypeMeta(const Value& val) {
    return std::visit(
                [](auto&& inVal) { return type_meta_of<decltype(inVal)>(); },
                val);
}

std::string Value::ToString() const {
    if (!getTypeMeta(*this).descriptor->toString) {
        Logger::fatalError("Data type {} does not implement toString",
                           getTypeMeta(*this).descriptor->name);
    }

    return getTypeMeta(*this).descriptor->toString(*this);
}

void Value::Serialize(pugi::xml_node node) const {
    if (!getTypeMeta(*this).descriptor->serialize) {
        Logger::fatalError("Data type {} does not implement serializer",
                           getTypeMeta(*this).descriptor->name);
    }

    getTypeMeta(*this).descriptor->serialize(*this, node);
}

result<Value, DataParseError> Value::Deserialize(pugi::xml_node node,
                                                 const TypeMeta meta) {
    if (!meta.descriptor->deserialize) {
        Logger::fatalError("Data type {} does not implement deserializer",
                           meta.descriptor->name);
    }

    return meta.descriptor->deserialize(node, meta);
}

void Value::PushLuaValue(lua_State* state) const {
    if (!getTypeMeta(*this).descriptor->pushLuaValue) {
        Logger::fatalError("Data type {} does not implement pushLuaValue",
                           getTypeMeta(*this).descriptor->name);
    }

    getTypeMeta(*this).descriptor->pushLuaValue(*this, state);
}