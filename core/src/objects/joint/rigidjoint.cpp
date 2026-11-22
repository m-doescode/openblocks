
#include "objects/joint/rigidjoint.h"
#include "objects/part/basepart.h"     // IWYU pragma: keep
#include "objects/service/workspace.h" // IWYU pragma: keep

void RigidJoint::OnBecomeValid() {
    auto p0 = _part0.lock();
    auto p1 = _part1.lock();

    if (p0->physicsAssembly() == nullptr || p1->physicsAssembly() == nullptr)
        return;

    if (p0->physicsAssembly() != p1->physicsAssembly()) {
        // jointWorkspace2()->physicsWorld()->MergeAssemblies(
        //             { p0->physicsAssembly(), p1->physicsAssembly() });
        jointWorkspace = jointWorkspace2();
    }
}

void RigidJoint::OnBecomeInvalid() {
    auto p0 = _part0.lock();
    auto p1 = _part1.lock();

    if (p0 == nullptr || p1 == nullptr || p0->physicsAssembly() == nullptr ||
        p1->physicsAssembly() == nullptr)
        return;

    // Assemblies may still be different if this joint was inactive
    if (p0->physicsAssembly() == p1->physicsAssembly()) {
        // jointWorkspace.lock()->physicsWorld()->SplitAssembly(
        //             p0->physicsAssembly());
    }
}