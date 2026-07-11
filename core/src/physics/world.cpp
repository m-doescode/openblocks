#include <memory>

#include "physics/impl/jolt/world.h"
#include "world.h"

using namespace physics;

std::shared_ptr<PhysicsWorld> PhysicsWorld::create() {
    return std::make_shared<jolt::PhysicsWorldImpl>();
}