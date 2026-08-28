#include <variant>

#include <objects/base/instance.h>

#include "xml.h"

static TypeMeta getTypeMeta(const Value& val) {
    // clang-format off
    return std::visit([](auto&& inVal) {
        return type_meta_of<decltype(inVal)>();
    }, val);
    // clang-format on
}

void xml::serialize(pugi::xml_node node, Value value) {
    // clang-format off
    std::visit(util::match {
        // Blanket exclusions are a bad idea, instead explicitly
        // mark ones that are not serializable
        [](auto&) { /* Not serializable */ },

        [&](std::nullptr_t& x) { node.text().set("null"); },
        [&](int& x) { node.text().set(x); },
        [&](float& x) { node.text().set(x); },
        [&](bool& x) { node.text().set(x ? "true" : "false"); },
        [&](std::string& x) { node.text().set(x); },
        [&](Vector3& x) { x.Serialize(node); },
        [&](CFrame& x) { x.Serialize(node); },
        [&](Color3& x) { x.Serialize(node); },
        [&](EnumItem& x) { x.Serialize(node); },
    },
    value);
    // clang-format on
}

result<Value, DataParseError> xml::deserialize(pugi::xml_node node,
                                               const TypeMeta type) {
    if (!type.descriptor->deserialize) {
        Logger::fatalError("Data type {} does not implement deserializer",
                           type.descriptor->name);
    }

    return type.descriptor->deserialize(node, type);
}

void xml::serializeInstance(pugi::xml_node node,
                            std::shared_ptr<Instance> instance) {
    return instance->Serialize(node);
}

result<std::shared_ptr<Instance>, NoSuchInstance>
xml::deserializeInstance(pugi::xml_node node) {
    return Instance::Deserialize(node);
}