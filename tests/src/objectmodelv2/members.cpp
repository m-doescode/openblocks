#include <iostream>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include "objectmodel/macro.h"
#include "objectmodel/property.h"
#include "objectmodel/type.h"
#include "objects/base/instance.h"
#include "objects/base/member.h"
#include "types/primitives.h"

class TestInstance : public Instance {
public:
    int x;
    std::string y;
    int z;
    bool updated = false;

    TestInstance() {}

private:
    void onUpdate(std::string name, Value, Value) { updated = true; }

    static const InstanceType __buildType() {
        return make_instance_type<TestInstance>(
            "TestInstance",

            def_property("x", &TestInstance::x),
            def_property("y", &TestInstance::y, PROP_NOSAVE),
            def_property("z", &TestInstance::z, 0, &TestInstance::onUpdate));
    }

    INSTANCE_HEADER_SOURCE
};

TEST_CASE("Introspection") {
    SECTION("Name") {
        REQUIRE(TestInstance::Type().className == "TestInstance");
    }

    SECTION("Property access") {
        auto testInstance = new_instance<TestInstance>();
        testInstance->x = 123;
        testInstance->y = "Hello, world!";

        auto type = testInstance->GetType();
        REQUIRE(type.properties.size() == 3 + 3);

        auto xProp = type.properties["x"];
        REQUIRE(xProp.name == "x");
        REQUIRE(xProp.getter(testInstance).is<int>());
        REQUIRE(xProp.getter(testInstance).get<int>() == 123);

        auto yProp = type.properties["y"];
        REQUIRE(yProp.name == "y");
        REQUIRE(yProp.getter(testInstance).is<std::string>());
        REQUIRE(yProp.getter(testInstance).get<std::string>() ==
                "Hello, world!");

        auto zProp = type.properties["z"];
        REQUIRE(zProp.name == "z");

        xProp.setter(testInstance, Value::from(456));
        yProp.setter(testInstance, Value::from("Foo, bar!"));

        REQUIRE(testInstance->x == 456);
        REQUIRE(testInstance->y == "Foo, bar!");

        REQUIRE(xProp.listener == std::nullopt);
        REQUIRE(yProp.listener == std::nullopt);
        REQUIRE(zProp.listener != std::nullopt);

        REQUIRE(testInstance->updated == false);
        zProp.listener.value()(testInstance, "z", Value::from(123),
                               Value::from(456));
        REQUIRE(testInstance->updated == true);
    }

    SECTION("Property info") {
        auto type = TestInstance::Type();
        auto xProp = type.properties["x"];
        auto yProp = type.properties["y"];

        REQUIRE(xProp.type.descriptor == &INT_TYPE);
        REQUIRE(yProp.type.descriptor == &STRING_TYPE);

        REQUIRE(xProp.flags == 0);
        REQUIRE(yProp.flags == PROP_NOSAVE);
    }
}