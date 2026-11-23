#include <memory>

#include "physics/impl/jolt/world.h"
#include "world.h"

using namespace physics;

std::shared_ptr<PhysicsWorld> PhysicsWorld::create() {
    return std::make_shared<jolt::PhysicsWorldImpl>();
}

std::shared_ptr<PhysicsAssembly>
PhysicsWorld::createAssembly(const std::shared_ptr<BasePart>& root) {
    return createAssembly(PhysicsAssembly::MemberTree(root));
}