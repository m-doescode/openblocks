#include <pugixml.hpp>

#include "meta.h"
#include "value.h"
#include "objects/base/instance.h"

// TODO: (tgr) Replace these with overloaded visits

static TypeMeta getTypeMeta(const Value& val) {
    return std::visit(
        [](auto&& inVal) { return type_meta_of<decltype(inVal)>(); }, val);
}

std::string Value::ToString() const {
    if (!getTypeMeta(*this).descriptor->toString) {
        Logger::fatalErrorf("Data type %s does not implement toString",
                            getTypeMeta(*this).descriptor->name.c_str());
    }

    return getTypeMeta(*this).descriptor->toString(*this);
}

void Value::Serialize(pugi::xml_node node) const {
    if (!getTypeMeta(*this).descriptor->serialize) {
        Logger::fatalErrorf("Data type %s does not implement serializer",
                            getTypeMeta(*this).descriptor->name.c_str());
    }

    getTypeMeta(*this).descriptor->serialize(*this, node);
}

result<Value, DataParseError> Value::Deserialize(pugi::xml_node node,
                                                 const TypeMeta meta) {
    if (!meta.descriptor->deserialize) {
        Logger::fatalErrorf("Data type %s does not implement deserializer",
                            meta.descriptor->name.c_str());
    }

    return meta.descriptor->deserialize(node, meta);
}

void Value::PushLuaValue(lua_State* state) const {
    auto panama = getTypeMeta(*this).descriptor;
    if (!getTypeMeta(*this).descriptor->pushLuaValue) {
        Logger::fatalErrorf("Data type %s does not implement pushLuaValue",
                            getTypeMeta(*this).descriptor->name.c_str());
    }

    getTypeMeta(*this).descriptor->pushLuaValue(*this, state);
}