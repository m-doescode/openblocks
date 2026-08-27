#include <objects/base/instance.h>

#include "xml.h"

void xml::serialize(pugi::xml_node node, Value value) {
    return value.Serialize(node);
}

result<Value, DataParseError> xml::deserialize(pugi::xml_node node,
                                               const TypeMeta type) {
    return Value::Deserialize(node, type);
}

void xml::serializeInstance(pugi::xml_node node, std::shared_ptr<Instance> instance) {
    return instance->Serialize(node);
}

result<std::shared_ptr<Instance>, NoSuchInstance>
xml::deserializeInstance(pugi::xml_node node) {
    return Instance::Deserialize(node);
}