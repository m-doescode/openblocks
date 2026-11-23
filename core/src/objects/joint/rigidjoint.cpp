
#include "objects/joint/rigidjoint.h"
#include "objects/part/basepart.h"     // IWYU pragma: keep
#include "objects/service/workspace.h" // IWYU pragma: keep
#include "physics/assembly.h"

void RigidJoint::onBecomeValid() {
    // physics::PhysicsAssembly::MergeAssemblies(part0(), part1());
}

void RigidJoint::onBecomeInvalid() {
    // physics::PhysicsAssembly::SplitAssembly(part0(), part1());
}