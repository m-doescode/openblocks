#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "physics/impl/jolt/filter.h"
#include "physics/world.h"

namespace physics::jolt {
class PhysicsWorldImpl : public PhysicsWorld {
    JPH::PhysicsSystem* _system;

    // Filters
    BroadPhaseLayerInterface broadLayers;
    ObjectLayerPairFilter objectLayerFilter;
    ObjectBroadPhaseFilter objectBroadFilter;
    
public:
    PhysicsWorldImpl();
    ~PhysicsWorldImpl() override;

    inline auto system() { return _system; }

    void Step(float deltaTime) override;
    // void MarkAssemblyDirty(std::shared_ptr<BasePart>) override;

    void JoinToAssembly(std::shared_ptr<BasePart>) override;
};
} // namespace physics::jolt