#pragma once

#include <memory>

#include "base.h"
#include "error/data.h"
#include "util/nullable.h"

class Instance;

class InstanceRef {
    nullable std::shared_ptr<Instance> ref;

public:
    InstanceRef();
    explicit InstanceRef(std::weak_ptr<Instance>);
    virtual ~InstanceRef();

    static const TypeDesc TYPE;

    operator std::shared_ptr<Instance>();
    operator std::weak_ptr<Instance>();

    virtual const std::string ToString() const;
    virtual void Serialize(pugi::xml_node node) const;
    virtual void PushLuaValue(lua_State*) const;
    static result<InstanceRef, DataParseError> Deserialize(pugi::xml_node node);
    static result<Value, LuaCastError> FromLuaValue(lua_State*, int idx);

    bool operator==(InstanceRef) const;
};