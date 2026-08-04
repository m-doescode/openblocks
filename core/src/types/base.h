#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "error/data.h"
#include "error/result.h"

#define AUTOGEN_PREAMBLE_DATA                                                  \
public:                                                                        \
    static const TypeDesc TYPE;                                                \
    virtual void PushLuaValue(lua_State*) const;                               \
    static result<Value, LuaCastError> FromLuaValue(lua_State*, int idx);      \
                                                                               \
private:

extern "C" {
typedef struct lua_State lua_State;
}

namespace pugi {
class xml_node;
};

class Value;
struct TypeMeta;

typedef std::function<void(Value, pugi::xml_node)> Serialize;
typedef std::function<result<Value, DataParseError>(pugi::xml_node,
                                                    const TypeMeta)>
            Deserialize;
typedef std::function<std::string(Value)> ToString;
typedef std::function<result<Value, DataParseError>(std::string,
                                                    const TypeMeta)>
            FromString;
typedef std::function<result<Value, LuaCastError>(lua_State*, int idx)>
            FromLuaValue;
typedef std::function<void(Value self, lua_State*)> PushLuaValue;

// Describes a concrete type
struct TypeDesc {
    std::string name;
    Serialize serialize;
    Deserialize deserialize;
    ToString toString;
    FromString fromString;
    PushLuaValue pushLuaValue;
    FromLuaValue fromLuaValue;
};

class Enum;
struct InstanceType;

// Describes a meta-type, which consists of a concrete type, and some generic
// argument.
struct TypeMeta {
    const TypeDesc* descriptor;
    union {
        const Enum* enum_;            // Applicable for EnumItem
        const InstanceType* instType; // Applicable for InstanceRef
    };
    const std::shared_ptr<const TypeMeta> nestedType; // Applicable for arrays

    inline TypeMeta(const TypeDesc* descriptor) : descriptor(descriptor) {}
    TypeMeta(const Enum*);
    TypeMeta(const InstanceType*);
    TypeMeta(const std::shared_ptr<const TypeMeta>);

    // Temporary until this gets replaced
    TypeMeta();
    TypeMeta(const TypeMeta&);
    TypeMeta& operator=(const TypeMeta& src);
};