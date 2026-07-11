#include <memory>

#include <catch2/catch_test_macros.hpp>

#include "objects/joint/weld.h"
#include "objects/part/part.h"
#include "objects/service/workspace.h"
#include "physicscommon.h"
#include "testcommon.h"

using namespace physics;

static auto& m = gTestModel;

TEST_CASE("Physics/Assemblies") {
    auto w = m->GetService<Workspace>();

    SECTION("Single part") {
        auto part = Part::New();
        auto pw = w.physicsWorld();
        
        // No change, not in workspace
        REQUIRE(PhysicsTest::handleOfPart(part) == nullptr);
        pw.Step(1);
        REQUIRE(PhysicsTest::handleOfPart(part) == nullptr);
        
        // In workspace, should get body
        part->SetParent(w);
        pw.Step(1);
        REQUIRE(PhysicsTest::handleOfPart(part) != nullptr);

        // Join two parts
        auto jpart0 = Part::New();
        auto jpart1 = Part::New();
        auto joint = Weld::New();
        joint->part0 = jpart0;
        joint->part1 = jpart1;

        joint->SetParent(w);
        jpart0->SetParent(w);
        jpart1->SetParent(w);
        
        pw.Step(1);
        REQUIRE(PhysicsTest::handleOfPart(jpart0) != nullptr);
        REQUIRE(PhysicsTest::handleOfPart(jpart0) == PhysicsTest::handleOfPart(jpart1));
    }
}