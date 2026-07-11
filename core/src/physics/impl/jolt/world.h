#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "physics/world.h"

namespace physics::jolt {
class PhysicsWorldImpl : public PhysicsWorld {
    JPH::PhysicsSystem* system;
    
public:
    PhysicsWorldImpl();
    ~PhysicsWorldImpl() override;

    void Step(float deltaTime) override;
    void MarkAssemblyDirty(std::shared_ptr<BasePart>) override;
};
} // namespace physics::jolt