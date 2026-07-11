#include "world.h"

#include "objects/part/basepart.h"

using namespace physics;
using namespace physics::jolt;

PhysicsWorldImpl::PhysicsWorldImpl() {
    system = new JPH::PhysicsSystem();
}

PhysicsWorldImpl::~PhysicsWorldImpl() {

}

void PhysicsWorldImpl::Step(float deltaTime) {

}

void PhysicsWorldImpl::MarkAssemblyDirty(std::shared_ptr<BasePart> part) {
    //part.GetConnectedParts();
}