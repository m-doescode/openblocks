#include <cstdio>
#include <memory>
#include <vector>

#include <pugixml.hpp>

#include "luaapis.h" // IWYU pragma: keep
#include "signal.h"
#include "temporary/tovariant.h"
#include "types/base.h"
#include "value.h"

int script_errhandler(lua_State*); // extern

SignalSource::SignalSource()
    : std::shared_ptr<Signal>(std::make_shared<Signal>()) {}
SignalSource::~SignalSource() = default;

Signal::Signal() {}
Signal::~Signal() = default;

SignalConnection::SignalConnection(std::weak_ptr<Signal> parent)
    : parentSignal(parent) {}
SignalConnection::~SignalConnection() = default;

// Only used for its address
LuaSignalConnection::LuaSignalConnection(lua_State* L,
                                         std::weak_ptr<Signal> parent)
    : SignalConnection(parent) {
    state = L;

    // https://stackoverflow.com/a/31952046/16255372

    // Save function and current thread so they don't get GC'd
    function = luaL_ref(L, LUA_REGISTRYINDEX);
    lua_pushthread(L);
    // For posterity, since I accidentally removed this once, the parent thread
    // must not be deleted because it may (likely) contain upvalues that the
    // handler references
    thread = luaL_ref(L, LUA_REGISTRYINDEX);

    // Get the ScriptContext to prevent crash. See ~LuaSignalConnection
}

LuaSignalConnection::~LuaSignalConnection() {
    // During destruction of the program, LuaSignalConnection may be destruct
    // after the lua_State, causing a crash. This hotfix just grabs a reference
    // to ScriptContext. If the weak_ptr has expired, then so too should state
    // be invalid, therefore we do nothing. This is really not ideal and we
    // should be grabbing state from ScriptContext every time, but this will do
    // for now
    if (context.expired()) return;

    // Remove LuaSignalConnectionthread so that it can get properly GC'd
    luaL_unref(state, LUA_REGISTRYINDEX, function);
    luaL_unref(state, LUA_REGISTRYINDEX, thread);
}

void LuaSignalConnection::Call(std::vector<Value> args) {
    lua_State* thread = lua_newthread(state);

    // Push wrapepr as thread function
    lua_getfield(thread, LUA_REGISTRYINDEX, "LuaPCallWrapper");

    // Push function as upvalue for wrapper
    lua_rawgeti(thread, LUA_REGISTRYINDEX, function);

    // Also push our error handler and generate wrapped function
    lua_pushcfunction(thread, script_errhandler);
    lua_call(thread, 2, 1);

    for (Value arg : args) {
        arg.PushLuaValue(thread);
    }

    lua_resume(thread, args.size());

    lua_pop(state, 1); // Pop thread
}

//

CSignalConnection::CSignalConnection(
            std::function<void(std::vector<Value>)> func,
            std::weak_ptr<Signal> parent)
    : SignalConnection(parent) {
    this->function = func;
}

void CSignalConnection::Call(std::vector<Value> args) { function(args); }

//

SignalConnectionHolder::SignalConnectionHolder() : heldConnection() {}
SignalConnectionHolder::SignalConnectionHolder(
            std::shared_ptr<SignalConnection> connection)
    : heldConnection(connection) {}
SignalConnectionHolder::SignalConnectionHolder(SignalConnectionRef other)
    : heldConnection(other) {}

SignalConnectionHolder::~SignalConnectionHolder() {
    // printf("Prediscon!\n");
    // if (!heldConnection.expired()) printf("Disconnected!\n");
    if (!heldConnection.expired()) heldConnection.lock()->Disconnect();
}

//

SignalConnectionRef
Signal::Connect(std::function<void(std::vector<Value>)> callback) {
    auto conn = std::dynamic_pointer_cast<SignalConnection>(
                std::make_shared<CSignalConnection>(callback,
                                                    weak_from_this()));
    connections.push_back(conn);
    return SignalConnectionRef(conn);
}

SignalConnectionRef Signal::Connect(lua_State* state) {
    auto conn = std::dynamic_pointer_cast<SignalConnection>(
                std::make_shared<LuaSignalConnection>(state, weak_from_this()));
    connections.push_back(conn);
    return SignalConnectionRef(conn);
}

SignalConnectionRef
Signal::Once(std::function<void(std::vector<Value>)> callback) {
    auto conn = std::dynamic_pointer_cast<SignalConnection>(
                std::make_shared<CSignalConnection>(callback,
                                                    weak_from_this()));
    onceConnections.push_back(conn);
    return SignalConnectionRef(conn);
}

SignalConnectionRef Signal::Once(lua_State* state) {
    auto conn = std::dynamic_pointer_cast<SignalConnection>(
                std::make_shared<LuaSignalConnection>(state, weak_from_this()));
    onceConnections.push_back(conn);
    return SignalConnectionRef(conn);
}

//

int Signal::Wait(lua_State* thread) {
    lua_pushthread(thread);
    int threadId = luaL_ref(thread, LUA_REGISTRYINDEX);
    waitingThreads.push_back(std::make_pair(threadId, thread));

    // Yield and return results
    return lua_yield(thread, 0);
}

void Signal::Fire(std::vector<Value> args) {
    for (std::shared_ptr<SignalConnection> connection : connections) {
        connection->Call(args);
    }

    // Call once connections
    auto prevOnceConns = std::move(onceConnections);
    onceConnections = std::vector<std::shared_ptr<SignalConnection>>();
    for (std::shared_ptr<SignalConnection> connection : prevOnceConns) {
        connection->Call(args);
    }

    // Call waiting threads
    auto prevThreads = std::move(waitingThreads);
    waitingThreads = std::vector<std::pair<int, lua_State*>>();
    for (auto& [threadId, thread] : prevThreads) {
        for (Value arg : args) {
            arg.PushLuaValue(thread);
        }

        lua_resume(thread, args.size());

        // Remove thread from registry
        luaL_unref(thread, LUA_REGISTRYINDEX, threadId);
    }
}

void Signal::Fire() { return Fire(std::vector<Value>{}); }

void Signal::DisconnectAll() {
    for (std::shared_ptr<SignalConnection> connection : connections) {
        connection->parentSignal = {};
    }
    connections.clear();

    for (std::shared_ptr<SignalConnection> connection : onceConnections) {
        connection->parentSignal = {};
    }
    onceConnections.clear();

    for (auto& [threadId, thread] : waitingThreads) {
        luaL_unref(thread, -1, LUA_REGISTRYINDEX);
    }
    waitingThreads.clear();
}

void SignalConnection::Disconnect() {
    if (!Connected()) return;
    auto signal = parentSignal.lock();

    for (auto it = signal->connections.begin();
         it != signal->connections.end();) {
        if (*it == shared_from_this())
            it = signal->connections.erase(it);
        else
            it++;
    }

    for (auto it = signal->onceConnections.begin();
         it != signal->onceConnections.end();) {
        if (*it == shared_from_this())
            it = signal->onceConnections.erase(it);
        else
            it++;
    }

    parentSignal = {};
}

//

static int signal_Connect(lua_State*);
static int signal_Once(lua_State*);
static int signal_Wait(lua_State*);

static int signal_gc(lua_State*);
static int signal_index(lua_State*);
static int signal_tostring(lua_State*);
static const struct luaL_Reg signal_metatable[] = {
    { "__gc", signal_gc },
    { "__index", signal_index },
    { "__tostring", signal_tostring },
    { NULL, NULL } /* end of array */
};

SignalRef::SignalRef(std::weak_ptr<Signal> ref) : signal(ref) {}
SignalRef::~SignalRef() = default;

const TypeDesc SignalRef::TYPE = {
    .name = "Signal",
    .serialize = nullptr,
    .deserialize = nullptr,
    .toString = toVariantFunction(&SignalRef::ToString),
    .fromString = nullptr,
    .pushLuaValue = toVariantFunction(&SignalRef::PushLuaValue),
    .fromLuaValue = &SignalRef::FromLuaValue,
};

const std::string SignalRef::ToString() const { return "Signal"; }

SignalRef::operator std::weak_ptr<Signal>() { return signal; }

void SignalRef::Serialize(pugi::xml_node node) const {
    // Not serializable
}

void SignalRef::PushLuaValue(lua_State* L) const {
    int n = lua_gettop(L);

    auto userdata = (std::weak_ptr<Signal>**)lua_newuserdata(
                L, sizeof(std::weak_ptr<Signal>));
    *userdata = new std::weak_ptr<Signal>(signal);

    // Create the instance's metatable
    luaL_newmetatable(L, "__mt_signal");
    luaL_register(L, NULL, signal_metatable);

    lua_setmetatable(L, n + 1);
}

result<Value, LuaCastError> SignalRef::FromLuaValue(lua_State* L, int idx) {
    auto userdata =
                (std::weak_ptr<Signal>**)luaL_checkudata(L, 1, "__mt_signal");
    lua_pop(L, 1);
    return Value(SignalRef(**userdata));
}

static int signal_gc(lua_State* L) {
    // Destroy the contained shared_ptr
    auto userdata =
                (std::weak_ptr<Signal>**)luaL_checkudata(L, 1, "__mt_signal");
    delete *userdata;
    lua_pop(L, 1);

    return 0;
}

// __index(t,k)
static int signal_index(lua_State* L) {
    auto userdata =
                (std::weak_ptr<Signal>**)luaL_checkudata(L, 1, "__mt_signal");
    std::weak_ptr<Signal> signal = **userdata;
    std::string key(lua_tostring(L, 2));
    lua_pop(L, 2);

    if (key == "Connect") {
        lua_pushcfunction(L, signal_Connect);
        return 1;
    } else if (key == "Once") {
        lua_pushcfunction(L, signal_Once);
        return 1;
    } else if (key == "Wait") {
        lua_pushcfunction(L, signal_Wait);
        return 1;
    }

    return luaL_error(L, "'%s' is not a valid member of %s", key.c_str(),
                      "Signal");
}

static int signal_tostring(lua_State* L) {
    lua_pop(L, 1);
    lua_pushstring(L, "Signal");
    return 1;
}

static int signal_Connect(lua_State* L) {
    auto userdata =
                (std::weak_ptr<Signal>**)luaL_checkudata(L, 1, "__mt_signal");
    std::shared_ptr<Signal> signal = (**userdata).lock();
    luaL_checktype(L, 2, LUA_TFUNCTION);

    SignalConnectionRef ref = signal->Connect(L);
    ref.PushLuaValue(L);

    return 1;
}

static int signal_Once(lua_State* L) {
    auto userdata =
                (std::weak_ptr<Signal>**)luaL_checkudata(L, 1, "__mt_signal");
    std::shared_ptr<Signal> signal = (**userdata).lock();
    luaL_checktype(L, 2, LUA_TFUNCTION);

    SignalConnectionRef ref = signal->Once(L);
    ref.PushLuaValue(L);

    return 1;
}

static int signal_Wait(lua_State* L) {
    auto userdata =
                (std::weak_ptr<Signal>**)luaL_checkudata(L, 1, "__mt_signal");
    // TODO: Add expiry check here and everywhere else
    std::shared_ptr<Signal> signal = (**userdata).lock();

    return signal->Wait(L);
}

//

static int signalconnection_Disconnect(lua_State*);

static int signalconnection_gc(lua_State*);
static int signalconnection_index(lua_State*);
static int signalconnection_tostring(lua_State*);
static const struct luaL_Reg signalconnection_metatable[] = {
    { "__gc", signalconnection_gc },
    { "__index", signalconnection_index },
    { "__tostring", signalconnection_tostring },
    { NULL, NULL } /* end of array */
};

SignalConnectionRef::SignalConnectionRef(std::weak_ptr<SignalConnection> ref)
    : signalConnection(ref) {}
SignalConnectionRef::~SignalConnectionRef() = default;

const TypeDesc SignalConnectionRef::TYPE = {
    .name = "Signal",
    .serialize = nullptr,
    .deserialize = nullptr,
    .toString = toVariantFunction(&SignalConnectionRef::ToString),
    .fromString = nullptr,
    .pushLuaValue = toVariantFunction(&SignalConnectionRef::PushLuaValue),
    .fromLuaValue = &SignalConnectionRef::FromLuaValue,
};

const std::string SignalConnectionRef::ToString() const { return "Connection"; }

SignalConnectionRef::operator std::weak_ptr<SignalConnection>() {
    return signalConnection;
}

void SignalConnectionRef::Serialize(pugi::xml_node node) const {
    // Not serializable
}

void SignalConnectionRef::PushLuaValue(lua_State* L) const {
    int n = lua_gettop(L);

    auto userdata = (std::weak_ptr<SignalConnection>**)lua_newuserdata(
                L, sizeof(std::weak_ptr<SignalConnection>));
    *userdata = new std::weak_ptr<SignalConnection>(signalConnection);

    // Create the instance's metatable
    luaL_newmetatable(L, "__mt_signalconnection");
    luaL_register(L, NULL, signalconnection_metatable);

    lua_setmetatable(L, n + 1);
}

result<Value, LuaCastError> SignalConnectionRef::FromLuaValue(lua_State* L,
                                                              int idx) {
    auto userdata = (std::weak_ptr<SignalConnection>**)luaL_checkudata(
                L, 1, "__mt_signalconnection");
    lua_pop(L, 1);
    return Value(SignalConnectionRef(**userdata));
}

static int signalconnection_tostring(lua_State* L) {
    lua_pop(L, 1);
    lua_pushstring(L, "SignalConnection");
    return 1;
}

static int signalconnection_gc(lua_State* L) {
    // Destroy the contained shared_ptr
    auto userdata = (std::weak_ptr<SignalConnection>**)luaL_checkudata(
                L, 1, "__mt_signalconnection");
    delete *userdata;
    lua_pop(L, 1);

    return 0;
}

// __index(t,k)
static int signalconnection_index(lua_State* L) {
    auto userdata = (std::weak_ptr<SignalConnection>**)luaL_checkudata(
                L, 1, "__mt_signalconnection");
    std::weak_ptr<SignalConnection> signalConnection = **userdata;
    std::string key(lua_tostring(L, 2));
    lua_pop(L, 2);

    if (key == "Disconnect") {
        lua_pushcfunction(L, signalconnection_Disconnect);
        return 1;
    }

    return luaL_error(L, "'%s' is not a valid member of %s", key.c_str(),
                      "SignalConnection");
}

static int signalconnection_Disconnect(lua_State* L) {
    auto userdata = (std::weak_ptr<SignalConnection>**)luaL_checkudata(
                L, 1, "__mt_signalconnection");
    std::shared_ptr<SignalConnection> signal = (**userdata).lock();

    signal->Disconnect();

    return 0;
}