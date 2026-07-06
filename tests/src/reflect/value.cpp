#include <catch2/catch_test_macros.hpp>

#include "objects/base/instance.h"
#include "objects/model.h"

TEST_CASE("nn") {
    REQUIRE_THROWS(nn<std::shared_ptr<Instance>>(nullptr));
    REQUIRE_NOTHROW(nn<std::shared_ptr<Instance>>(Model::New()));
}