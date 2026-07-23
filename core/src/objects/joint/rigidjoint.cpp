
#include "objects/joint/rigidjoint.h"
#include "objects/service/workspace.h"
#include "objects/part/basepart.h"

void RigidJoint::OnBecomeValid() {
    auto p0 = part0.lock();
    auto p1 = part1.lock();

    if (p0->physicsAssembly() != p1->physicsAssembly()) {
        jointWorkspace.lock()->physicsWorld()->MergeAssemblies({ p0->physicsAssembly(), p1->physicsAssembly() });
    }
}

void RigidJoint::OnBecomeInvalid() {
    auto p0 = part0.lock();
    auto p1 = part1.lock();

    // Assemblies may still be different if this joint was inactive
    if (p0->physicsAssembly() == p1->physicsAssembly()) {
        jointWorkspace.lock()->physicsWorld()->SplitAssembly(p0->physicsAssembly());
    }
}