#include <memory>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyType.h>

#include "body.h"
#include "objects/part/basepart.h"
#include "physics.h"
#include "physics/impl/jolt/assembly.h"
#include "world.h"

using namespace physics;
using namespace physics::jolt;

constexpr int maxBodies = 4096;
constexpr int maxBodyPairs = 4096;
constexpr int maxContactContraints = 4096;

PhysicsWorldImpl::PhysicsWorldImpl() {
    _system = new JPH::PhysicsSystem();
    _system->Init(maxBodies, 0, maxBodyPairs, maxContactContraints, broadLayers,
                 objectBroadFilter, objectLayerFilter);
    _system->SetGravity(JPH::Vec3(0, -196, 0));

    // JPH::PhysicsSettings settings = system->GetPhysicsSettings();
    // system->SetPhysicsSettings(settings);
}

PhysicsWorldImpl::~PhysicsWorldImpl() { delete _system; }

void PhysicsWorldImpl::Step(float deltaTime) {
    // Depending on the load, it may be necessary to call this with a differing
    // collision step count 5 seems to be a good number supporting the high
    // gravity
    _system->Update(deltaTime, 5, allocator, jobSystem);

    JPH::BodyInterface& bodyIntf = _system->GetBodyInterface();

    // Only update active parts
    JPH::BodyIDVector bodies;
    _system->GetActiveBodies(JPH::EBodyType::RigidBody, bodies);
    for (JPH::BodyID bodyId : bodies) {
        PhysicsAssemblyImpl& body =
            *reinterpret_cast<PhysicsAssemblyImpl*>(bodyIntf.GetUserData(bodyId));

        body.syncPartProperties();
    }
}

// void PhysicsWorldImpl::MarkAssemblyDirty(std::shared_ptr<BasePart> part) {
//     // part.GetConnectedParts();
// }

void PhysicsWorldImpl::JoinToAssembly(std::shared_ptr<BasePart> part) {
    auto parts = part->GetConnectedParts();
    auto assembly = std::make_shared<PhysicsAssemblyImpl>(this);
    assembly->build(parts);
}