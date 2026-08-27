#pragma once

#include <memory>

#include <pugixml.hpp>

#include "types/value.h"

class NoSuchInstance;

namespace xml {
void serialize(pugi::xml_node node, Value value);
result<Value, DataParseError> deserialize(pugi::xml_node node,
                                          const TypeMeta type);

void serializeInstance(pugi::xml_node node, std::shared_ptr<Instance> instance);
result<std::shared_ptr<Instance>, NoSuchInstance>
deserializeInstance(pugi::xml_node node);
} // namespace xml