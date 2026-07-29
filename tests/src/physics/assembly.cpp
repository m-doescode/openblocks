#include <memory>

#include <catch2/catch_test_macros.hpp>

#include "logger.h"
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
        auto p = Part::New();

        REQUIRE(p->physicsAssembly() == nullptr);
        p->SetParent(w);
        REQUIRE(p->physicsAssembly() != nullptr);
        p->SetParent(nullptr);
        REQUIRE(p->physicsAssembly() == nullptr);
    }

    SECTION("Join two parts") {
        auto p0 = Part::New();
        auto p1 = Part::New();
        auto j = Weld::New();

        SECTION("Add both parts last") {
            j->_part0 = p0;
            j->_part1 = p1;
            j->Update("Part0", Value(nullptr), Value::from(p0));
            j->Update("Part1", Value(nullptr), Value::from(p1));
            j->SetParent(w);
            REQUIRE((p0->physicsAssembly() == nullptr &&
                     p1->physicsAssembly() == nullptr));
            p0->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p1->physicsAssembly() == nullptr));
            p1->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p0->physicsAssembly() == p1->physicsAssembly()));
        }

        SECTION("Add parts, connect parts, then add joint") {
            REQUIRE((p0->physicsAssembly() == nullptr &&
                     p1->physicsAssembly() == nullptr));
            p0->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p1->physicsAssembly() == nullptr));
            p1->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p1->physicsAssembly() != nullptr &&
                     p0->physicsAssembly() != p1->physicsAssembly()));

            j->_part0 = p0;
            j->_part1 = p1;
            j->Update("Part0", Value(nullptr), Value::from(p0));
            j->Update("Part1", Value(nullptr), Value::from(p1));
            j->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p0->physicsAssembly() == p1->physicsAssembly()));
        }

        SECTION("Add parts, add joint, then connect parts") {
            REQUIRE((p0->physicsAssembly() == nullptr &&
                     p1->physicsAssembly() == nullptr));
            p0->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p1->physicsAssembly() == nullptr));
            p1->SetParent(w);
            j->SetParent(w);
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p1->physicsAssembly() != nullptr &&
                     p0->physicsAssembly() != p1->physicsAssembly()));

            j->_part0 = p0;
            j->_part1 = p1;
            j->Update("Part0", Value(nullptr), Value::from(p0));
            j->Update("Part1", Value(nullptr), Value::from(p1));
            REQUIRE((p0->physicsAssembly() != nullptr &&
                     p0->physicsAssembly() == p1->physicsAssembly()));
        }
    }

    // SECTION("Join three") {
    //     auto pA = Part::New();
    //     auto pB = Part::New();
    //     auto pC = Part::New();
    //     auto j1 = Weld::New();
    //     auto j2 = Weld::New();

    //     j1->part0 = pA;
    //     j1->part1 = pB;
    //     j2->part0 = pB;
    //     j2->part1 = pC;

    //     for (auto& inst :
    //          std::vector<std::shared_ptr<Instance>>{pA, pB, pC, j1, j2})
    //         inst->SetParent(w);

    //     REQUIRE(pA->physicsAssembly() == pB->physicsAssembly());
    //     REQUIRE(pA->physicsAssembly() == pC->physicsAssembly());
    //     REQUIRE(pA->physicsAssembly() != nullptr);
    // }

    // // A-1-B-2-C-3-D
    // SECTION("Disconnect assembly") {
    //     auto pA = Part::New();
    //     auto pB = Part::New();
    //     auto pC = Part::New();
    //     auto pD = Part::New();
    //     auto j1 = Weld::New();
    //     auto j2 = Weld::New();
    //     auto j3 = Weld::New();

    //     j1->part0 = pA;
    //     j1->part1 = pB;
    //     j2->part0 = pB;
    //     j2->part1 = pC;
    //     j3->part0 = pC;
    //     j3->part1 = pD;

    //     for (auto& inst :
    //          std::vector<std::shared_ptr<Instance>>{pA, pB, pC, pD, j1, j2, j3})
    //         inst->SetParent(w);

    //     REQUIRE(pA->physicsAssembly() == pB->physicsAssembly());
    //     REQUIRE(pA->physicsAssembly() == pC->physicsAssembly());
    //     REQUIRE(pA->physicsAssembly() == pD->physicsAssembly());
    //     REQUIRE(pA->physicsAssembly() != nullptr);

    //     SECTION("Break into two") {
    //         j2->Destroy();

    //         // Ensure that A and B, C and D are part of the same assembly, but
    //         // A, B and C, D are not Also ensure that none are null
    //         REQUIRE((pA->physicsAssembly() == pB->physicsAssembly() &&
    //                  pC->physicsAssembly() == pD->physicsAssembly() &&
    //                  pB->physicsAssembly() != pC->physicsAssembly() &&
    //                  pA->physicsAssembly() != nullptr &&
    //                  pC->physicsAssembly() != nullptr));
    //     }

    //     // A-B-D-C
    //     SECTION("Re-attach differently") {
    //         j2->SetParent(nullptr);
    //         j2->part1 = pD;
    //         j2->SetParent(w);

    //         // Ensure all are of the same assembly and not null
    //         REQUIRE(pA->physicsAssembly() == pB->physicsAssembly());
    //         REQUIRE(pA->physicsAssembly() == pC->physicsAssembly());
    //         REQUIRE(pA->physicsAssembly() == pD->physicsAssembly());
    //         REQUIRE(pA->physicsAssembly() != nullptr);
    //     }
    // }
}