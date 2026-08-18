#include <memory>
#include <optional>
#include <vector>

#include <pugixml.hpp>

#include "error/data.h"
#include "luaapis.h"
#include "objects/base/instance.h"
#include "objects/base/member.h"
#include "temporary/tovariant.h"
#include "types/base.h"
#include "types/ref.h"
#include "value.h" // IWYU pragma: keep

TypeMeta::TypeMeta(const InstanceType* instType)
    : descriptor(&InstanceRef::TYPE), instType(instType) {}

InstanceRef::InstanceRef() : ref(nullptr) {};
InstanceRef::InstanceRef(std::weak_ptr<Instance> instance)
    : ref(instance.expired() ? nullptr : instance.lock()) {};
InstanceRef::~InstanceRef() = default;

const TypeDesc InstanceRef::TYPE = {
    .name = "Ref",
    .serialize = toVariantFunction(&InstanceRef::Serialize),
    .deserialize = toVariantGeneratorNoMeta(&InstanceRef::Deserialize),
    .toString = toVariantFunction(&InstanceRef::ToString),
    .fromString = nullptr,
    .pushLuaValue = toVariantFunction(&InstanceRef::PushLuaValue),
    .fromLuaValue = &InstanceRef::FromLuaValue,
};

InstanceRef::operator std::shared_ptr<Instance>() { return ref; }

InstanceRef::operator std::weak_ptr<Instance>() { return ref; }

const std::string InstanceRef::ToString() const {
    return ref == nullptr ? "NULL" : ref->name;
}

bool InstanceRef::operator==(InstanceRef other) const {
    return this->ref == other.ref;
}

// Serialization

void InstanceRef::Serialize(pugi::xml_node node) const {
    // Handled by Instance
    panic();
}

result<InstanceRef, DataParseError>
InstanceRef::Deserialize(pugi::xml_node node) {
    // Handled by Instance
    panic();
}

static int inst_gc(lua_State*);
static int inst_index(lua_State*);
static int inst_newindex(lua_State*);
static int inst_tostring(lua_State*);
static int inst_eq(lua_State*);
static int inst_methodcall(lua_State*);
static const struct luaL_Reg metatable[] = {
    { "__gc", inst_gc },
    { "__index", inst_index },
    { "__newindex", inst_newindex },
    { "__tostring", inst_tostring },
    { "__eq", inst_eq },
    { NULL, NULL } /* end of array */
};

void InstanceRef::PushLuaValue(lua_State* L) const {
    if (ref == nullptr) return lua_pushnil(L);

    // Get or create InstanceRef table
    lua_getfield(L, LUA_REGISTRYINDEX, "__instances");
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        lua_newtable(L);

        // Set metatable
        lua_newtable(L);
        lua_pushstring(L, "kv");
        lua_setfield(L, -2, "__mode");
        lua_setmetatable(L, -2);

        lua_pushvalue(L, -1);
        lua_setfield(L, LUA_REGISTRYINDEX, "__instances");
    }

    // Check if value already exists, and if so, return that instead
    lua_pushlightuserdata(L, ref.get());
    lua_rawget(L, -2);
    if (!lua_isnil(L, -1)) {
        lua_remove(L, -2); // Remove __instances
        return;
    }
    lua_pop(L, 1);

    int n = lua_gettop(L);

    std::shared_ptr<Instance>* userdata;

    // Special case: for game/DataModel, use a custom value to avoid creating a
    // shared_ptr which will cause a cyclic dependency and cause DataModel to
    // fail to properly clean itself up
    if (ref->IsA("DataModel")) {
        userdata = (std::shared_ptr<Instance>*)lua_newuserdata(L, 0);
    } else {
        // Create new pointer, and assign userdata a pointer to it
        userdata = (std::shared_ptr<Instance>*)lua_newuserdata(
                    L, sizeof(std::shared_ptr<Instance>));
        new (userdata)
                    std::shared_ptr<Instance>(ref); // Contruct at the address
    }

    // Create the instance's metatable
    luaL_newmetatable(L, "__mt_instance");
    luaL_register(L, NULL, metatable);
    lua_setmetatable(L, n + 1);

    // Add instance to __instances
    lua_pushlightuserdata(L, ref.get());
    lua_pushvalue(L, -2); // Push userdata
    lua_rawset(L, -4);    // Put into __instance
    lua_remove(L, -2);    // Remove __instance
}

result<Value, LuaCastError> InstanceRef::FromLuaValue(lua_State* L, int idx) {
    if (lua_isnil(L, idx)) return Value(nullptr);
    if (!lua_isuserdata(L, idx))
        return LuaCastError(lua_typename(L, idx), "Instance");
    // TODO: overhaul this to support other types

    // Special case for DataModel
    if (lua_objlen(L, idx) == 0) {
        // Get the DataModel from the state registry
        lua_getfield(L, LUA_REGISTRYINDEX, "dataModel");
        Instance* inst = (Instance*)lua_touserdata(L, -1);
        lua_pop(L, 1);
        return Value::from(inst->shared_from_this());
    }

    // Extract shared pointer from within
    auto data = (std::shared_ptr<Instance>*)lua_touserdata(L, idx);
    return Value::from(*data);
}

static int inst_gc(lua_State* L) {
    // Special case: Don't delete DataModel
    if (lua_objlen(L, -1) == 0) {
        return 0;
    }

    // Destruct the contained shared_ptr
    std::shared_ptr<Instance>* userdata =
                (std::shared_ptr<Instance>*)lua_touserdata(L, -1);
    userdata->~shared_ptr(); // Destruct without freeing memory
    lua_pop(L, 1);

    return 0;
}

static std::shared_ptr<Instance> fromLua(lua_State* L, int idx) {
    auto result = InstanceRef::FromLuaValue(L, idx);
    if (result.isError()) {
        luaL_error(L, "%s", result.errorMessage().value().c_str());
    }
    return result.expect().to<std::shared_ptr<Instance>>();
}

static std::shared_ptr<Instance> fromLuaFallible(lua_State* L, int idx) {
    auto result = InstanceRef::FromLuaValue(L, idx);
    if (result.isError()) {
        return nullptr;
    }
    return result.expect().to<std::shared_ptr<Instance>>();
}

// __index(t,k)
static int inst_index(lua_State* L) {
    std::shared_ptr<Instance> inst = fromLua(L, 1);
    std::string key(lua_tostring(L, 2));
    lua_pop(L, 2);

    auto& type = inst->GetType();

    // Read property
    std::optional<PropertyMeta> meta = inst->GetPropertyMeta(key);
    if (meta) {
        Value value = inst->GetProperty(key).expect();
        value.PushLuaValue(L);
        return 1;
    }

    // Read signal
    if (type.signalSources.count(key)) {
        Value value(SignalRef(type.signalSources.at(key).getter(inst)));
        value.PushLuaValue(L);
        return 1;
    }

    // Get method
    if (type.methods.count(key)) {
        // TODO: Save the closure (for compatibility) rather than making a new
        // one each time
        lua_pushstring(L, key.c_str());
        lua_pushcclosure(L, inst_methodcall, 1);
        return 1;
    }

    // Look for child
    nullable std::shared_ptr<Instance> child = inst->FindFirstChild(key);
    if (child) {
        InstanceRef(child).PushLuaValue(L);
        return 1;
    }

    return luaL_error(L, "'%s' is not a valid member of %s", key.c_str(),
                      inst->GetType().className.c_str());
}

// __newindex(t,k,v)
static int inst_newindex(lua_State* L) {
    std::shared_ptr<Instance> inst = fromLua(L, 1);
    std::string key(lua_tostring(L, 2));

    // Validate property
#if 1
    // NOTE: Potential incompatibility. Disable this if compatibility is
    // necessary
    auto& type = inst->GetType();
    if (type.signalSources.count(key) != 0)
        return luaL_error(L, "Attempt to assign value to signal '%s' of %s",
                          key.c_str(), type.className.c_str());
    if (type.methods.count(key) != 0)
        return luaL_error(L, "Attempt to assign value to method '%s' of %s",
                          key.c_str(), type.className.c_str());
#endif
    std::optional<PropertyMeta> meta = inst->GetPropertyMeta(key);
    if (!meta)
        return luaL_error(L, "'%s' is not a valid member of %s", key.c_str(),
                          type.className.c_str());
    if (meta->flags & PROP_READONLY)
        return luaL_error(L, "'%s' of %s is read-only", key.c_str(),
                          type.className.c_str());
    if (key == "Parent" && inst->IsParentLocked())
        return luaL_error(
                    L,
                    "Cannot set property Parent (%s) of %s, parent is locked",
                    inst->GetParent() ? inst->GetParent()->name.c_str()
                                      : "NULL",
                    type.className.c_str());

    // TODO: Make this work for enums, this is not a solution!!
    result<Value, LuaCastError> value =
                meta->type.descriptor->fromLuaValue(L, -1);
    lua_pop(L, 3);

    if (value.isError())
        return luaL_error(L, "%s", value.errorMessage().value().c_str());
    inst->SetProperty(key, value.expect()).expect();
    return 0;
}

static int inst_tostring(lua_State* L) {
    std::shared_ptr<Instance> inst = fromLua(L, 1);
    lua_pushstring(L, inst->name.c_str());

    return 1;
}

static int inst_eq(lua_State* L) {
    std::shared_ptr<Instance> inst = fromLua(L, 1);
    std::shared_ptr<Instance> inst2 = fromLuaFallible(L, 2);

    lua_pushboolean(L, inst == inst2);
    return 1;
}

static const char* lua_type_to_str(lua_State* L, int type) {
    return lua_typename(L, type == LUA_TNONE ? LUA_TNIL : type);
}

static int inst_methodcall(lua_State* L) {
    std::string key = lua_tostring(L, lua_upvalueindex(1));
    std::shared_ptr<Instance> obj = fromLuaFallible(L, 1);

    if (obj == nullptr) {
        return luaL_error(L, "Missing self argument to method %s\n",
                          key.c_str());
    }

    auto type = obj->GetType();
    InstanceMethod& method =
                type.methods[key]; // We assume that the method is valid,
                                   // because this comes from (safe C code)

    // Collect args
    std::vector<Value> args;
    for (int i = 0;
         i <= (lua_gettop(L) - 2) || i < (int)method.paramTypes.size(); i++) {
        int idx = i + 2;
        TypeMeta& meta = method.paramTypes[i];
        auto result = meta.descriptor->fromLuaValue(L, idx);
        if (result.isError())
            // TODO: Use a common "type of" function for this
            return luaL_error(L,
                              "Could not convert %s to %s for argument #%d of "
                              "%s:%s\n",
                              lua_type_to_str(L, lua_type(L, idx)),
                              meta.descriptor->name.c_str(), i + 1,
                              type.className.c_str(), key.c_str());
        args.push_back(result.expect());
    }

    GenericResult result = method.method(obj, args);
    if (result.index() == 1) {
        // Catch error
        return luaL_error(L, "%s",
                          std::get<std::shared_ptr<Error>>(result)
                                      ->message()
                                      .c_str());
    }

    // Return value
    Value out = std::get<Value>(result);
    out.PushLuaValue(L);
    return 1;
}