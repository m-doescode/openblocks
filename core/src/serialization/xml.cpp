#include <objects/base/instance.h>

#include "xml.h"

static TypeMeta getTypeMeta(const Value& val) {
    return std::visit(
                [](auto&& inVal) { return type_meta_of<decltype(inVal)>(); },
                val);
}

void xml::serialize(pugi::xml_node node, Value value) {
    if (!getTypeMeta(value).descriptor->serialize) {
        Logger::fatalError("Data type {} does not implement serializer",
                           getTypeMeta(value).descriptor->name);
    }

    getTypeMeta(value).descriptor->serialize(value, node);
}

result<Value, DataParseError> xml::deserialize(pugi::xml_node node,
                                               const TypeMeta type) {
    if (!type.descriptor->deserialize) {
        Logger::fatalError("Data type {} does not implement deserializer",
                           type.descriptor->name);
    }

    return type.descriptor->deserialize(node, type);
}

void xml::serializeInstance(pugi::xml_node node, std::shared_ptr<Instance> instance) {
    return instance->Serialize(node);
}

result<std::shared_ptr<Instance>, NoSuchInstance>
xml::deserializeInstance(pugi::xml_node node) {
    return Instance::Deserialize(node);
}