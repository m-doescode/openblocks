#include <catch2/catch_test_macros.hpp>

#include "objects/base/instance.h"
#include "objects/part/part.h"
#include "types/enummeta.h"
#include "types/typeid.h"

namespace {
struct ExampleStruct {};
} // namespace

TEST_CASE("Reflection/TypeId") {
    SECTION("Primitives") {
        REQUIRE(TypeId::of<std::nullptr_t>().index() == 0);
        REQUIRE(TypeId::of<int>().index() == 1);
        REQUIRE(TypeId::of<float>().index() == 2);
        REQUIRE(TypeId::of<bool>().index() == 3);
        REQUIRE(TypeId::of<std::string>().index() == 4);
    }

    SECTION("Instance") {
        REQUIRE(
            std::get<InstancePtrType>(TypeId::of<std::shared_ptr<Instance>>())
                .type == &Instance::Type());
        REQUIRE(std::get<InstancePtrType>(TypeId::of<std::shared_ptr<Part>>())
                    .type == &Part::Type());
        REQUIRE(
            std::get<InstancePtrType>(TypeId::of<std::weak_ptr<Part>>()).type ==
            &Part::Type());
    }

    SECTION("Other") {
        REQUIRE(std::get<EnumItemType>(TypeId::of<PartType>()).type ==
                &enum_type_of_t<PartType>().value);
        REQUIRE(*std::get<ArrayType>(TypeId::of<std::vector<int>>()).type ==
                TypeId::of<int>());
        REQUIRE(
            *std::get<ArrayType>(TypeId::of<std::vector<std::vector<int>>>())
                 .type == TypeId::of<std::vector<int>>());
        REQUIRE(
            *std::get<ArrayType>(TypeId::of<std::vector<std::optional<int>>>())
                 .type == TypeId::of<std::optional<int>>());
    }

    SECTION("Invalid") {
        // Should fail:
        // TypeId::of<std::shared_ptr<int>>();
        // TypeId::of<ExampleStruct>();
        // TypeId::of<std::vector<ExampleStruct>>();
    }
}