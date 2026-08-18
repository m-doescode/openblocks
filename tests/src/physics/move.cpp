#include <memory>

#include <catch2/catch_test_macros.hpp>

#include "objects/humanoid.h"
#include "objects/model.h"
#include "objects/part/part.h"
#include "objects/service/workspace.h"
#include "testcommon.h"

using namespace physics;

static auto& m = gTestModel;

TEST_CASE("Physics/Moving models") {
    auto w = m->GetService<Workspace>();

    auto p1 = Part::New();
    auto p2 = Part::New();
    auto m = Model::New();

    p1->SetParent(m);
    p2->SetParent(m);
    p1->name = "Torso"; // Temporary: So that it becomes the primary part

    // SECTION("Unparanted model") {
    //     p1->cframe = Vector3(2, 5, 4);
    //     p2->cframe = Vector3(6, 5, 4);

    //     m->MoveTo(Vector3(4, 0, 1));
    //     REQUIRE(p1->position() == Vector3(4, 0, 1));
    //     REQUIRE(p2->position() == Vector3(8, 0, 1));
    // }

    SECTION("Parented model") {
        m->SetParent(w);
        p1->cframe = Vector3(2, 5, 4);
        p1->UpdateProperty("CFrame");
        p2->cframe = Vector3(6, 5, 4);
        p2->UpdateProperty("CFrame");

        m->MoveTo(Vector3(4, 0, 1));
        REQUIRE(p1->position() == Vector3(4, 0, 1));
        REQUIRE(p2->position() == Vector3(8, 0, 1));
    }

    SECTION("Character model") {
        auto h = Humanoid::New();
        h->SetParent(m);
        m->SetParent(w);
        p1->cframe = Vector3(2, 5, 4);
        p1->UpdateProperty("CFrame");
        p2->cframe = Vector3(6, 5, 4);
        p2->UpdateProperty("CFrame");

        m->MoveTo(Vector3(4, 0, 1));
        REQUIRE(p1->position() == Vector3(4, 0, 1));
        REQUIRE(p2->position() == Vector3(8, 0, 1));
    }
}