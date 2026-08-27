#include <memory>

#include <catch2/catch_test_macros.hpp>
#include <pugixml.hpp>

#include "enum/part.h"
#include "objectmodel/property.h"
#include "objects/base/instance.h"
#include "serialization/xml.h"
#include "types/value.h"

namespace {
struct Object : public Instance {
    static inline const InstanceType Type_ =
                make_instance_type<Object, Instance>("TestObject");

    static const InstanceType& Type() { return Type_; }
    const InstanceType& GetType() override { return Type_; }

    static std::shared_ptr<Object> New() { return new_instance<Object>(); };
};

struct Link : public Instance {
    std::weak_ptr<Instance> target0;
    std::weak_ptr<Instance> target1;

    static inline const InstanceType Type_ = make_instance_type<Link, Instance>(
                "TestLink", def_property("Target0", &Link::target0),
                def_property("Target1", &Link::target1));

    static const InstanceType& Type() { return Type_; }
    const InstanceType& GetType() override { return Type_; }

    static std::shared_ptr<Link> New() { return new_instance<Link>(); };
};
} // namespace

static std::string serialize_to_str(Value val) {
    pugi::xml_document doc;
    xml::serialize(doc, val);
    std::stringstream stream;
    doc.save(stream, "", pugi::format_no_declaration);
    return stream.str();
}

static std::string serialize_inst_to_str(std::shared_ptr<Instance> inst) {
    pugi::xml_document doc;
    xml::serializeInstance(doc, inst);
    std::stringstream stream;
    doc.save(stream, "", pugi::format_no_declaration);
    return stream.str();
}

TEST_CASE("Serialization/XML") {
    SECTION("Primitives") {
        REQUIRE(serialize_to_str(Value(nullptr)) == "null");
        REQUIRE(serialize_to_str(Value::from(123)) == "123");
        REQUIRE(serialize_to_str(Value::from(123.f)) == "123");
        REQUIRE(serialize_to_str(Value::from(true)) == "true");
        REQUIRE(serialize_to_str(Value::from("Foo")) == "Foo");
        REQUIRE(serialize_to_str(Value::from(Vector3(1, 2, 3))) ==
                "<X>1.000000</X>\n<Y>2.000000</Y>\n<Z>3.000000</Z>\n");
        // TODO: Color3
        // Instance - Serialized separately
        // Signal/SignalConnection - Unserializable
        // Enum - Unserializable
        REQUIRE(serialize_to_str(Value::from(PartType::Block)) == "1");
        // TODO: vector<>
    }

    SECTION("Instance") {
        auto top = Object::New();
        auto inside = Object::New();
        auto outside = Object::New();
        auto link = Link::New();

        inside->SetParent(top);
        link->SetParent(top);
        link->target0 = inside;
        link->target1 = outside;

        REQUIRE(serialize_inst_to_str(top) ==
                "<Item class=\"TestObject\" "
                "referent=\"OB0\">\n<Properties>\n<string "
                "name=\"Name\">TestObject</string>\n</Properties>\n<Item "
                "class=\"TestObject\" referent=\"OB1\">\n<Properties>\n<string "
                "name=\"Name\">TestObject</string>\n</Properties>\n</"
                "Item>\n<Item class=\"TestLink\" "
                "referent=\"OB2\">\n<Properties>\n<string "
                "name=\"Name\">TestLink</string>\n<Ref "
                "name=\"Target0\">OB1</Ref>\n<Ref name=\"Target1\" "
                "/>\n</Properties>\n</Item>\n</Item>\n");
    }
}