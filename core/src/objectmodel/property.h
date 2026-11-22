#pragma once

#include <functional>
#include <memory>
#include <optional>

#include "logger.h"
#include "objects/base/member.h"
#include "types/meta.h"
#include "types/value.h"

class Instance;

using PropertyGetter = std::function<Value(std::shared_ptr<Instance>)>;
using PropertySetter = std::function<void(std::shared_ptr<Instance>, Value)>;
using PropertyListener =
            std::function<void(std::shared_ptr<Instance>, std::string name,
                               Value oldValue, Value newValue)>;

template <typename C>
using MemberPropertyListener = void (C::*)(std::string name, Value oldValue,
                                           Value newValue);

template <typename T, typename C> using PropertySupplier = std::function<T(C*)>;
template <typename T, typename C>
using PropertyConsumer = std::function<void(C*, T)>;

struct InstanceProperty {
    std::string name;

    TypeMeta type;
    PropertyFlags flags;
    std::string category;

    PropertyGetter getter;
    PropertySetter setter;
    std::optional<PropertyListener> listener;
};

template <typename T, typename C>
InstanceProperty def_property(std::string name, T C::* ref,
                              PropertyFlags flags = 0,
                              std::optional<PropertyListener> listener = {}) {
    return { name,
             type_meta_of<T>(),
             flags,
             "",

             [ref](std::shared_ptr<Instance> instance) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 return Value::from(obj.get()->*ref);
             },
             [ref](std::shared_ptr<Instance> instance, Value value) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 obj.get()->*ref = value.to<T>();
             },
             listener };
}

// Separate C and C2 as the member function may be inherited
template <typename T, typename C, typename C2>
InstanceProperty def_property(std::string name, T C::* ref, PropertyFlags flags,
                              MemberPropertyListener<C2> listener) {
    return def_property(name, ref, flags,
                        [listener](std::shared_ptr<Instance> instance,
                                   std::string name, Value oldValue,
                                   Value newValue) {
                            auto obj = std::dynamic_pointer_cast<C>(instance);
                            (obj.get()->*listener)(name, oldValue, newValue);
                        });
}

// Define through getter/setter
template <typename T, typename C>
InstanceProperty def_property(std::string name, PropertySupplier<T, C> supplier,
                              PropertyFlags flags = 0,
                              PropertyListener listener = {}) {
    return { name,
             type_meta_of<T>(),
             flags | PROP_READONLY,
             "",

             [supplier](std::shared_ptr<Instance> instance) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 return Value::from(supplier(obj.get()));
             },
             [](std::shared_ptr<Instance> instance, Value value) {
                 Logger::fatalError("Property cannot be assigned");
                 panic();
             },
             listener };
}

// Define through getter/setter
template <typename T, typename C, typename C2>
InstanceProperty def_property(std::string name, T (C::*supplier)(),
                              void (C::*consumer)(T), PropertyFlags flags = 0,
                              MemberPropertyListener<C2> listener = {}) {
    return { name,
             type_meta_of<T>(),
             flags,
             "",

             [supplier](std::shared_ptr<Instance> instance) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 return Value::from(std::invoke(supplier, obj.get()));
             },
             [consumer](std::shared_ptr<Instance> instance, Value value) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 std::invoke(consumer, obj, value.to<T>());
             },
             [listener](std::shared_ptr<Instance> instance, std::string name,
                        Value oldValue, Value newValue) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 (obj.get()->*listener)(name, oldValue, newValue);
             } };
}

// Define through getter/setter
template <typename T, typename C>
InstanceProperty def_property(std::string name, T (C::*supplier)(),
                              void (C::*consumer)(T), PropertyFlags flags = 0) {
    return { name,
             type_meta_of<T>(),
             flags,
             "",

             [supplier](std::shared_ptr<Instance> instance) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 return Value::from(std::invoke(supplier, obj.get()));
             },
             [consumer](std::shared_ptr<Instance> instance, Value value) {
                 auto obj = std::dynamic_pointer_cast<C>(instance);
                 std::invoke(consumer, obj, value.to<T>());
             } };
}

struct set_property_category {
    std::string name;
};