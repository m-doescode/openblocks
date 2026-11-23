
#include "assembly.h"
#include "objects/part/basepart.h"

using namespace physics;

PhysicsAssembly::PhysicsAssembly(
    MemberTree members)
    : members(members) {}

void PhysicsAssembly::setAssembly(
    std::shared_ptr<BasePart> part,
    std::shared_ptr<physics::PhysicsAssembly> assembly) {
    part->_physicsAssembly = assembly;
}